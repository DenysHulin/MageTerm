#include "Game.hpp"
#include "../src/input/CircleArea.hpp"
#include "../src/terminal/GameView.hpp"

#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <gtest/gtest.h>
#include <cmath>
#include <numbers>
#include <array>
#include <stdexcept>

using namespace std::chrono_literals;
namespace
{
    const Input::LeftGestureInput::TimePoint start{};
    auto screen()
    {
        return ftxui::Screen::Create(ftxui::Dimension::Fixed(80), ftxui::Dimension::Fixed(24));
    }

    void drawCircle(Terminal::GameView& view, Position center, float radius,
                    int baseTime = 0, bool twoStrokes = false)
    {
        for (int i = 0; i <= 64; ++i)
        {
            const float angle = 2.f * std::numbers::pi_v<float> * i / 64.f;
            ftxui::Mouse event;
            event.button = ftxui::Mouse::Left;
            event.motion = ftxui::Mouse::Pressed;
            event.x = center.x + int(std::lround(radius * std::cos(angle)));
            event.y = center.y + int(std::lround(radius * std::sin(angle) / 2.f));
            view.onMouse(event, start + std::chrono::milliseconds{baseTime + i});
            if (i == 64 || (twoStrokes && i == 32))
            {
                event.motion = ftxui::Mouse::Released;
                view.onMouse(event, start + std::chrono::milliseconds{baseTime + i});
            }
        }
    }
}

TEST(CircleArea, KeepsDrawnPositionSizeAndIncludesBoundary)
{
    const auto area = Input::CircleArea::fromDrawing({{{5, 10}, {10, 5}, {15, 10}, {10, 15}, {5, 10}}});
    ASSERT_TRUE(area);
    EXPECT_FLOAT_EQ(area->center().x, 10);
    EXPECT_FLOAT_EQ(area->radiusX(), 5);
    EXPECT_TRUE(area->contains({10, 10}));
    EXPECT_TRUE(area->contains({15, 10}));
    EXPECT_FALSE(area->contains({15.1f, 10}));
    EXPECT_FALSE(area->contains({5, 5}));
}

TEST(CircleArea, IgnoresIsolatedTapsAndRejectsDegenerateInk)
{
    const auto area = Input::CircleArea::fromDrawing({
        {{5, 10}, {10, 5}, {15, 10}, {10, 15}}, {{1000, 1000}}});
    ASSERT_TRUE(area);
    EXPECT_FLOAT_EQ(area->radiusX(), 5);
    EXPECT_FLOAT_EQ(area->radiusY(), 5);
    EXPECT_FALSE(area->contains({1000, 1000}));
    EXPECT_FALSE(Input::CircleArea::fromDrawing({}));
    EXPECT_FALSE(Input::CircleArea::fromDrawing({{{0, 0}, {10, 0}}}));
}

TEST(FireCircle, HitsAllEnemiesInsideAndLeavesSelectedEnemyOutsideUntouched)
{
    Core::Game game;
    auto& nearby = game.spawnMonster({70, 14});
    nearby.setResistance(Core::Damage::Fire, 50);
    auto* outside = game.getMonsters()[1].get();
    game.selectMonster(outside);
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    const auto center = view.monsterToScreen(game.getMonsters().front()->getPosition());
    drawCircle(view, center, 4.f);
    view.onUpdate(0.1f, start + 563ms);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 60);
    view.onUpdate(0.1f, start + 564ms);
    ASSERT_TRUE(view.getLastRecognition());
    ASSERT_TRUE(view.getLastRecognition()->match);
    EXPECT_EQ(view.getLastRecognition()->match->name, "cercle");
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 40);
    EXPECT_FLOAT_EQ(nearby.getLife(), 50);
    EXPECT_FLOAT_EQ(outside->getLife(), 60);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
    EXPECT_EQ(game.getSelectedMonster(), outside);
    output.Clear();
    view.render(output);
    EXPECT_NE(output.ToString().find("Cercle de feu : 2 cible(s)"), std::string::npos);
    view.onUpdate(0.1f, start + 2s);
    EXPECT_FLOAT_EQ(nearby.getLife(), 50); // No per-frame or duplicate damage.
}

TEST(FireCircle, LargeTwoStrokeCircleDamagesWholeWaveWithoutSelection)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    drawCircle(view, view.toScreen(Core::Arena::center), 12.f, 0, true);
    view.onUpdate(0.1f, start + 564ms);
    ASSERT_TRUE(view.getLastRecognition());
    ASSERT_TRUE(view.getLastRecognition()->match);
    EXPECT_EQ(view.getLastRecognition()->match->name, "cercle");
    EXPECT_EQ(view.getLastRecognition()->drawing.size(), 2u);
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    for (const auto& monster : game.getMonsters())
        EXPECT_FLOAT_EQ(monster->getLife(), 40);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 80);
}

TEST(FireCircle, CancelledCircleIsHarmlessAndCentralCircleHitsOnlyMonolithe)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    drawCircle(view, view.toScreen(Core::Arena::center), 12.f);
    EXPECT_TRUE(view.cancelGesture());
    view.onUpdate(0.1f, start + 1s);
    EXPECT_FALSE(view.getLastRecognition());
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
    drawCircle(view, view.toScreen(Core::Arena::center), 4.f, 1100);
    view.onUpdate(0.1f, start + 1664ms);
    ASSERT_TRUE(view.getLastRecognition());
    ASSERT_TRUE(view.getLastRecognition()->match);
    EXPECT_EQ(view.getLastRecognition()->match->name, "cercle");
    for (const auto& monster : game.getMonsters())
        EXPECT_FLOAT_EQ(monster->getLife(), 60);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 80);
}

TEST(AreaSpell, DeduplicatesTargetsAndRejectsForeignNullAndDeadEnemies)
{
    Core::Game game;
    Core::Monolithe elsewhere;
    Core::Monster foreign{elsewhere};
    auto* first = game.getMonsters().front().get();
    auto* dead = game.getMonsters()[1].get();
    dead->onTakingDamage({1000, Core::Damage::Normal});
    const std::array<Core::Destructible*, 5> targets{first, first, &foreign, dead, nullptr};
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{20, Core::Damage::Fire}}, targets), 1u);
    EXPECT_FLOAT_EQ(first->getLife(), 40);
    EXPECT_FLOAT_EQ(foreign.getLife(), 60);
    EXPECT_FLOAT_EQ(dead->getLife(), 0);
}

TEST(AreaSpell, LethalCircleClearsSelectionAndStartsNextWaveCountdown)
{
    Core::Game game;
    game.selectMonster(game.getMonsters().front().get());
    std::vector<Core::Destructible*> targets;
    for (const auto& monster : game.getMonsters())
        targets.push_back(monster.get());
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{100, Core::Damage::Fire}}, targets), 4u);
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    EXPECT_TRUE(game.isWaveCleared());
    EXPECT_FLOAT_EQ(game.getNextWaveIn(), Core::Game::waveDelay);
    game.onUpdate(Core::Game::waveDelay);
    EXPECT_EQ(game.getWaveNumber(), 2u);
}

TEST(AreaSpell, InsufficientManaAndGameOverPreventDamage)
{
    Core::Game game;
    Core::Destructible* target = game.getMonsters().front().get();
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{20, Core::Damage::Fire}, 1}, {&target, 1}), 0u);
    EXPECT_FLOAT_EQ(target->getLife(), 60);
    game.onUpdate(60);
    ASSERT_TRUE(game.isLost());
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{20, Core::Damage::Fire}}, {&target, 1}), 0u);
    EXPECT_FLOAT_EQ(target->getLife(), 60);
}

TEST(SpellCatalog, FireCircleHasValidDamageAndUnambiguousSymbol)
{
    const auto* fire = Core::prototypeCatalog().findSpell("fire.circle");
    ASSERT_NE(fire, nullptr);
    ASSERT_TRUE(fire->circleDamage);
    EXPECT_EQ(fire->circleDamage->damage.type, Core::Damage::Fire);
    EXPECT_FLOAT_EQ(fire->circleDamage->damage.amount, 20);
    Core::CatalogData data;
    data.symbols.assign(Core::prototypeCatalog().symbols().begin(), Core::prototypeCatalog().symbols().end());
    data.spells.push_back(*fire);
    data.spells.front().circleDamage->damage.amount = -1;
    EXPECT_THROW(Core::SpellCatalog{data}, std::invalid_argument);
    data.spells.front() = *fire;
    data.spells.push_back(*fire);
    data.spells.back().id = "different.id";
    EXPECT_THROW(Core::SpellCatalog{data}, std::invalid_argument);
}

TEST(AreaSpell, MonolitheUsesTypedResistanceAndIsHitOnlyOnce)
{
    Core::Game game;
    auto& monolithe = game.getMonolithe();
    monolithe.setResistance(Core::Damage::Fire, 50);
    const std::array<Core::Destructible*, 2> targets{&monolithe, &monolithe};
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{20, Core::Damage::Fire}}, targets), 1u);
    EXPECT_FLOAT_EQ(monolithe.getLife(), 90);
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{20, Core::Damage::Normal}}, targets), 1u);
    EXPECT_FLOAT_EQ(monolithe.getLife(), 70);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 60);
}

TEST(AreaSpell, DestroyingMonolitheAndLastEnemiesEndsGameWithoutNextWave)
{
    Core::Game game;
    std::vector<Core::Destructible*> targets{&game.getMonolithe()};
    for (const auto& monster : game.getMonsters())
        targets.push_back(monster.get());
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{100, Core::Damage::Fire}}, targets), 5u);
    EXPECT_TRUE(game.isLost());
    EXPECT_FALSE(game.isWaveCleared());
    EXPECT_FLOAT_EQ(game.getNextWaveIn(), 0);
    game.onUpdate(20);
    EXPECT_EQ(game.getWaveNumber(), 1u);
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{20, Core::Damage::Fire}}, targets), 0u);
}

TEST(PlayerSpell, MonolitheCanReceiveBasicSpellDamageThroughDestructibleInterface)
{
    Core::Monolithe monolithe;
    Core::Player player;
    ASSERT_TRUE(player.castBasicSpell(monolithe));
    EXPECT_FLOAT_EQ(monolithe.getLife(), 80);
}

TEST(FireCircle, MonolitheOnCircleBorderReceivesFireDamage)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    const auto position = view.toScreen(Core::Arena::center);
    drawCircle(view, {position.x + 4, position.y}, 4.f);
    view.onUpdate(0.1f, start + 564ms);
    ASSERT_TRUE(view.getLastRecognition());
    ASSERT_TRUE(view.getLastRecognition()->match);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 80);
}

TEST(FireCircle, UsesSeparatedContactCentersAtBoundary)
{
    Core::Game game;
    const auto c = Core::Arena::center;
    auto& first = game.spawnMonster({c.x - 3, c.y + 2});
    auto& second = game.spawnMonster({c.x - 4, c.y + 1});
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    const auto p = view.monsterToScreen(first.getPosition());
    const auto q = view.monsterToScreen(second.getPosition());
    drawCircle(view, {p.x + (q.x > p.x ? -4 : 4), p.y}, 4.f);
    view.onUpdate(0.1f, start + 564ms);
    EXPECT_EQ(first.getLife(), 40);
    EXPECT_EQ(second.getLife(), 60);
}
