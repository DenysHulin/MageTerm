#include "Game.hpp"
#include "../src/input/CircleArea.hpp"
#include "../src/terminal/GameView.hpp"
#include "TemporaryDirectory.hpp"

#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <gtest/gtest.h>
#include <cmath>
#include <cstdlib>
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
                    int baseTime = 0, bool twoStrokes = false, int durationMs = 64)
    {
        // Rounding repeats the closing point for radius 4 (last change at
        // sample 62). Radius 12 reaches its last distinct point at sample 64.
        for (int i = 0; i <= 64; ++i)
        {
            const float angle = 2.f * std::numbers::pi_v<float> * i / 64.f;
            ftxui::Mouse event;
            event.button = ftxui::Mouse::Left;
            event.motion = ftxui::Mouse::Pressed;
            event.x = center.x + int(std::lround(radius * std::cos(angle)));
            event.y = center.y + int(std::lround(radius * std::sin(angle) / 2.f));
            view.onMouse(event, start + std::chrono::milliseconds{baseTime + durationMs * i / 64});
            if (i == 64 || (twoStrokes && i == 32))
            {
                event.motion = ftxui::Mouse::Released;
                view.onMouse(event, start + std::chrono::milliseconds{baseTime + durationMs * i / 64});
            }
        }
    }
}

TEST(CircleDamageEffect, DurationBonusIsIndependentOfBaseAndPreservesFractions)
{
    const Core::CircleDamageEffect effect{{30.f, Core::Damage::Fire}};
    EXPECT_FLOAT_EQ(effect.impact(500ms).amount, 32.5f);
    EXPECT_FLOAT_EQ(effect.impact(2s).amount, 40.f);
    EXPECT_FLOAT_EQ(effect.impact(1250us).amount, 30.00625f);
    EXPECT_EQ(effect.impact(2s).type, Core::Damage::Fire);
}

TEST(FireCircle, DurationScalesImpactOnceBeforeResistanceRegardlessOfStrokeCount)
{
    for (const auto& [milliseconds, damage] : std::array<std::pair<int, float>, 5>{{
             {0, 30.f}, {500, 32.5f}, {1000, 35.f}, {2000, 40.f}, {10000, 80.f}}})
    {
        for (bool split : {false, true})
        {
            SCOPED_TRACE(milliseconds);
            SCOPED_TRACE(split);
            Core::Game game;
            auto& resistant = game.spawnMonster({60, 35});
            resistant.setResistance(Core::Damage::Fire, 50);
            Terminal::GameView view{game};
            auto output = screen();
            view.render(output);
            drawCircle(view, view.toScreen(Core::Arena::center), 12, 3000, split, milliseconds);
            const auto deadline = start + 3500ms + std::chrono::milliseconds{milliseconds};
            view.onUpdate(.1f, deadline - 1ms);
            EXPECT_EQ(game.getCastAttempts(), 0u);
            view.onUpdate(.1f, deadline);
            ASSERT_TRUE(view.getLastRecognition());
            EXPECT_EQ(view.getLastRecognition()->drawingDuration, std::chrono::milliseconds{milliseconds});
            EXPECT_EQ(game.getCastAttempts(), 1u);
            EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100.f - damage);
            EXPECT_FLOAT_EQ(resistant.getLife(), 60.f - damage / 2.f);
        }
    }
}

TEST(FireCircle, PendingDurationCannotCrossInputOrRunBoundaries)
{
    enum class Reset { Cancel, Focus, Resize, Restart, Defeat };
    for (auto reset : {Reset::Cancel, Reset::Focus, Reset::Resize, Reset::Restart, Reset::Defeat})
    {
        SCOPED_TRACE(int(reset));
        Core::Game game;
        Terminal::GameView view{game};
        auto output = screen();
        view.render(output);
        drawCircle(view, view.toScreen(Core::Arena::center), 12, 0, false, 2000);
        switch (reset)
        {
            case Reset::Cancel: EXPECT_TRUE(view.cancelGesture()); break;
            case Reset::Focus: view.setFocused(false); view.setFocused(true); break;
            case Reset::Resize:
            {
                auto small = ftxui::Screen::Create(ftxui::Dimension::Fixed(64), ftxui::Dimension::Fixed(22));
                view.render(small);
                break;
            }
            case Reset::Defeat:
                game.onUpdate(60);
                ASSERT_TRUE(game.isLost());
                view.render(output);
                [[fallthrough]];
            case Reset::Restart: view.restart(); break;
        }
        view.render(output);
        drawCircle(view, view.toScreen(Core::Arena::center), 12, 2100, false, 500);
        view.onUpdate(.1f, start + 3100ms);
        ASSERT_TRUE(view.getLastRecognition());
        EXPECT_EQ(view.getLastRecognition()->drawingDuration, 500ms);
        EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 67.5f);
        EXPECT_EQ(game.getCastAttempts(), 1u);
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
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 20);
    view.onUpdate(0.1f, start + 564ms);
    ASSERT_TRUE(view.getLastRecognition());
    ASSERT_TRUE(view.getLastRecognition()->match);
    EXPECT_EQ(view.getLastRecognition()->match->name, "cercle");
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 0);
    EXPECT_FLOAT_EQ(nearby.getLife(), 44.845f);
    EXPECT_FLOAT_EQ(outside->getLife(), 20);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
    EXPECT_EQ(game.getSelectedMonster(), outside);
    output.Clear();
    view.render(output);
    EXPECT_NE(output.ToString().find("Cercle de feu : 2 cibles."), std::string::npos);
    view.onUpdate(0.1f, start + 2s);
    EXPECT_FLOAT_EQ(nearby.getLife(), 44.845f); // No per-frame or duplicate damage.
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
        EXPECT_FLOAT_EQ(monster->getLife(), 0);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 69.68f);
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
        EXPECT_FLOAT_EQ(monster->getLife(), 20);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 69.69f);
}

TEST(AreaSpell, DeduplicatesTargetsAndRejectsForeignNullAndDeadEnemies)
{
    Core::Game game;
    Core::Monolithe elsewhere;
    Core::Monster foreign{elsewhere};
    auto* first = &game.spawnMonster({20, 9});
    auto* dead = game.getMonsters()[1].get();
    dead->onTakingDamage({1000, Core::Damage::Normal});
    const std::array<Core::Destructible*, 5> targets{first, first, &foreign, dead, nullptr};
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{20, Core::Damage::Fire}}, targets).touched, 1u);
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
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{100, Core::Damage::Fire}}, targets).touched, 4u);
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
    const auto refused = game.castAreaSpell(Core::Spell{{20, Core::Damage::Fire}, 1}, {&target, 1});
    EXPECT_EQ(refused.touched, 0u);
    EXPECT_TRUE(refused.insufficientMana);
    EXPECT_FLOAT_EQ(target->getLife(), 20);
    EXPECT_FLOAT_EQ(game.getPlayer().getMana(), 0);
    game.onUpdate(60);
    ASSERT_TRUE(game.isLost());
    const auto lost = game.castAreaSpell(Core::Spell{{20, Core::Damage::Fire}}, {&target, 1});
    EXPECT_EQ(lost.touched, 0u);
    EXPECT_FALSE(lost.insufficientMana);
    EXPECT_FLOAT_EQ(target->getLife(), 20);
}

TEST(AreaSpell, EmptyAreaReportsNoTargetWhateverTheBalance)
{
    // Without a living owned target, the lack of mana is not the reason (#9 vs #19).
    for (const float mana : {0.f, 5.f})
    {
        Core::Game game{mana};
        auto* dead = game.getMonsters().front().get();
        dead->onTakingDamage({1000, Core::Damage::Normal});
        Core::Monolithe elsewhere;
        Core::Monster foreign{elsewhere};
        const std::array<Core::Destructible*, 3> targets{dead, &foreign, nullptr};
        for (const auto area : {std::span<Core::Destructible* const>{}, std::span<Core::Destructible* const>{targets}})
        {
            const auto result = game.castAreaSpell(Core::Spell{{20, Core::Damage::Fire}, 1}, area);
            EXPECT_EQ(result.touched, 0u);
            EXPECT_FALSE(result.insufficientMana);
            EXPECT_FLOAT_EQ(game.getPlayer().getMana(), mana);
        }
        EXPECT_FLOAT_EQ(foreign.getLife(), 60);
    }
}

TEST(AreaSpell, ExactBalanceResolvesEveryTargetForASingleDebit)
{
    Core::Game game{2.f};
    std::array<Core::Destructible*, 2> targets{game.getMonsters()[0].get(), game.getMonsters()[1].get()};
    const auto result = game.castAreaSpell(Core::Spell{{5, Core::Damage::Fire}, 2}, targets);
    EXPECT_EQ(result.touched, 2u);
    EXPECT_FALSE(result.insufficientMana);
    EXPECT_FLOAT_EQ(game.getPlayer().getMana(), 0);
    for (const auto* target : targets)
        EXPECT_FLOAT_EQ(target->getLife(), 15);
}

TEST(SpellCatalog, FireCircleHasValidDamageAndUnambiguousSymbol)
{
    const auto* fire = Core::prototypeCatalog().findSpell("fire.circle");
    ASSERT_NE(fire, nullptr);
    ASSERT_TRUE(fire->circleDamage);
    EXPECT_EQ(fire->circleDamage->damage.type, Core::Damage::Fire);
    EXPECT_FLOAT_EQ(fire->circleDamage->damage.amount, 30);
    EXPECT_TRUE(fire->circleDamage->ignites);
    Core::CatalogData data;
    data.symbols.assign(Core::prototypeCatalog().symbols().begin(), Core::prototypeCatalog().symbols().end());
    data.spells.push_back(*fire);
    data.spells.front().circleDamage->damage.type = Core::Damage::Normal;
    EXPECT_THROW(Core::SpellCatalog{data}, std::invalid_argument);
    data.spells.front() = *fire;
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
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{20, Core::Damage::Fire}}, targets).touched, 1u);
    EXPECT_FLOAT_EQ(monolithe.getLife(), 90);
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{20, Core::Damage::Normal}}, targets).touched, 1u);
    EXPECT_FLOAT_EQ(monolithe.getLife(), 70);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 20);
}

TEST(AreaSpell, DestroyingMonolitheAndLastEnemiesEndsGameWithoutNextWave)
{
    Core::Game game;
    std::vector<Core::Destructible*> targets{&game.getMonolithe()};
    for (const auto& monster : game.getMonsters())
        targets.push_back(monster.get());
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{100, Core::Damage::Fire}}, targets).touched, 5u);
    EXPECT_TRUE(game.isLost());
    EXPECT_FALSE(game.isWaveCleared());
    EXPECT_FLOAT_EQ(game.getNextWaveIn(), 0);
    game.onUpdate(20);
    EXPECT_EQ(game.getWaveNumber(), 1u);
    EXPECT_EQ(game.castAreaSpell(Core::Spell{{20, Core::Damage::Fire}}, targets).touched, 0u);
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
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 69.69f);
}

TEST(FireCircle, UsesSeparatedContactCentersAtBoundary)
{
    Core::Game game;
    const auto c = Core::Arena::center;
    game.getMonolithe().setResistance(Core::Damage::Normal, 100); // Let the transmitted burn finish.
    auto& first = game.spawnMonster({c.x - 3, c.y + 2});
    auto& second = game.spawnMonster({c.x - 4, c.y + 1});
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    const auto p = view.monsterToScreen(first.getPosition());
    const auto q = view.monsterToScreen(second.getPosition());
    drawCircle(view, {p.x + (q.x > p.x ? -4 : 4), p.y}, 4.f);
    view.onUpdate(0.1f, start + 564ms);
    EXPECT_FLOAT_EQ(first.getLife(), 29.69f);
    EXPECT_EQ(second.getLife(), 60);
    EXPECT_FALSE(second.isBurning());
    game.onUpdate(1);
    EXPECT_TRUE(second.isBurning());
    EXPECT_FLOAT_EQ(second.getLife(), 60);
    game.onUpdate(3);
    EXPECT_FLOAT_EQ(second.getLife(), 54);
}

namespace
{
    using View = Terminal::GameView;

    void tap(View& view, Position p)
    {
        ftxui::Mouse mouse;
        mouse.button = ftxui::Mouse::Left;
        mouse.x = p.x;
        mouse.y = p.y;
        mouse.motion = ftxui::Mouse::Pressed;
        view.onMouse(mouse, start);
        mouse.motion = ftxui::Mouse::Released;
        view.onMouse(mouse, start + 10ms);
    }

    Core::SpellCatalog rewardCatalog()
    {
        const auto& prototype = Core::prototypeCatalog();
        Core::CatalogData data;
        data.symbols.assign(prototype.symbols().begin(), prototype.symbols().end());
        data.spells.assign(prototype.spells().begin(), prototype.spells().end());
        data.symbols.push_back({"diagonal", "Diagonal", {{{{0, 0}, {8, 8}}}}});
        data.spells.push_back({"extra", "Extra", "diagonal", Core::CircleDamageEffect{{13, Core::Damage::Fire}}});
        data.spells.push_back({"one", "One", std::nullopt});
        data.spells.push_back({"two", "Two", std::nullopt});
        return Core::SpellCatalog{data};
    }

    void drawExtra(View& view, Position p, std::chrono::seconds offset = 0s)
    {
        ftxui::Mouse mouse;
        mouse.button = ftxui::Mouse::Left;
        mouse.motion = ftxui::Mouse::Pressed;
        mouse.x = p.x - 4;
        mouse.y = p.y - 2;
        view.onMouse(mouse, start + offset + 4s);
        mouse.motion = ftxui::Mouse::Released;
        mouse.x += 8;
        mouse.y += 4;
        view.onMouse(mouse, start + offset + 4100ms);
        view.onUpdate(.1f, start + offset + 5s);
        ASSERT_TRUE(view.getLastRecognition());
        ASSERT_TRUE(view.getLastRecognition()->match);
        ASSERT_EQ(view.getLastRecognition()->match->name, "diagonal");
    }
}

TEST(SpellInput, MissingBasicKeepsEmptyOrExistingSelectionUntilGranted)
{
    Core::Game game;
    const auto& catalog = Core::prototypeCatalog();
    Core::Progression progress(catalog);
    View view(game, catalog, &progress);
    progress.beginRun(std::array<Core::SpellId, 1>{"fire.circle"});
    auto output = screen();
    view.render(output);
    auto* target = &game.spawnMonster({60, 35});
    auto* previous = game.getMonsters()[1].get();
    const auto p = view.monsterToScreen(target->getPosition());
    const auto known = progress.discoveries().spells();
    tap(view, p);
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    game.selectMonster(previous);
    tap(view, p);
    EXPECT_EQ(game.getSelectedMonster(), previous);
    EXPECT_EQ(progress.discoveries().spells(), known);
    EXPECT_EQ(game.getPlayer().getMana(), 0);
    EXPECT_EQ(target->getLife(), 60);
    EXPECT_EQ(previous->getLife(), 20);
    EXPECT_TRUE(progress.grantSpell("basic"));
    EXPECT_FALSE(progress.grantSpell("basic"));
    EXPECT_EQ(game.getCastAttempts(), 0u);
    tap(view, p);
    EXPECT_EQ(game.getCastAttempts(), 1u);
    EXPECT_EQ(game.getSelectedMonster(), target);
    EXPECT_EQ(target->getLife(), 40);
}

TEST(SpellInput, MissingFireDoesNotSubstituteAvailableCircle)
{
    Core::Game game;
    const auto catalog = rewardCatalog();
    Core::Progression progress(catalog);
    View view(game, catalog, &progress);
    progress.beginRun(std::array<Core::SpellId, 2>{"basic", "extra"});
    auto output = screen();
    view.render(output);
    const auto p = view.toScreen(Core::Arena::center);
    const auto known = progress.discoveries().spells();
    drawCircle(view, p, 4, 0, false, 500);
    view.onUpdate(.1f, start + 1s);
    ASSERT_TRUE(view.getLastRecognition()->match);
    EXPECT_EQ(view.getLastRecognition()->match->name, "cercle");
    EXPECT_EQ(progress.discoveries().spells(), known);
    EXPECT_EQ(game.getMonolithe().getLife(), 100);
    EXPECT_EQ(game.getPlayer().getMana(), 0);
    EXPECT_TRUE(progress.grantSpell("fire.circle"));
    EXPECT_FALSE(progress.grantSpell("fire.circle"));
    EXPECT_EQ(game.getCastAttempts(), 0u);
    drawCircle(view, p, 4, 1100);
    view.onUpdate(.1f, start + 2s);
    EXPECT_EQ(game.getCastAttempts(), 1u);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 69.69f);
}

TEST(SpellInput, FirstWaveUnlocksNextGestureAndOnlyKnowledgeSurvivesRestartAndReload)
{
    const TestSupport::TemporaryDirectory directory("mageterm-spells-");
    const auto file = directory.path() / "progression.save";
    const auto catalog = rewardCatalog();
    const Core::SpellRewards rewards{"extra", {{"a", "one"}, {"b", "two"}, {"duplicate", "extra"}}};
    for (int launch = 0; launch < 2; ++launch)
    {
        Core::Progression progress(catalog, file, rewards);
        if (launch)
            ASSERT_EQ(progress.loadStatus(), Core::StoreStatus::Loaded);
        Core::Game game;
        View view(game, catalog, &progress, View::StartScreen::MainMenu);
        auto output = screen();
        for (int run = 0; run < 2; ++run)
        {
            view.render(output);
            tap(view, view.getButtonBounds(View::MenuCommand::Restart).position);
            view.render(output);
            ASSERT_EQ(progress.runSpells().spells().size(), 2u);
            EXPECT_TRUE(progress.runSpells().contains("basic"));
            EXPECT_TRUE(progress.runSpells().contains("fire.circle"));
            const auto center = view.toScreen(Core::Arena::center);
            const auto known = progress.discoveries().spells();
            EXPECT_EQ(known.contains("extra"), launch || run);
            drawExtra(view, center);
            EXPECT_EQ(progress.discoveries().spells(), known);
            EXPECT_EQ(game.getCastAttempts(), 0u);
            EXPECT_EQ(game.getMonolithe().getLife(), 100);
            EXPECT_EQ(game.getPlayer().getMana(), 0);
            for (const auto& monster : game.getMonsters())
                monster->setResistance(Core::Damage::Fire, 75);
            game.getMonolithe().setResistance(Core::Damage::Fire, 50);
            for (int i = 0; i < 3; ++i)
            {
                EXPECT_FALSE(progress.runSpells().contains("extra"));
                drawCircle(view, center, 12, 6000 + i * 1000);
                view.onUpdate(.1f, start + 7s + i * 1s);
            }
            ASSERT_TRUE(game.isWaveCleared());
            EXPECT_TRUE(progress.runSpells().contains("extra"));
            EXPECT_TRUE(progress.discoveries().knowsSpell("extra"));
            EXPECT_FALSE(progress.onWaveCleared(game));
            EXPECT_EQ(game.getCastAttempts(), 3u);
            EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 54.52f);
            drawExtra(view, center, 6s);
            EXPECT_EQ(game.getCastAttempts(), 4u);
            EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 47.77f);
            EXPECT_FALSE(progress.onBossDefeated(game, "duplicate"));
            EXPECT_FALSE(progress.onBossDefeated(game, "duplicate"));
            EXPECT_TRUE(progress.onBossDefeated(game, "a"));
            EXPECT_FALSE(progress.onBossDefeated(game, "a"));
            EXPECT_TRUE(progress.onBossDefeated(game, "b"));
            EXPECT_EQ(progress.discoveries().spells().size(), 5u);
            EXPECT_EQ(progress.runSpells().spells().size(), 5u);
            EXPECT_EQ(game.getCastAttempts(), 4u);
            game.onUpdate(Core::Game::waveDelay);
            ASSERT_EQ(game.getWaveNumber(), 2u);
            for (const auto& monster : game.getMonsters())
                monster->onTakingDamage({100, Core::Damage::Normal});
            EXPECT_FALSE(progress.onWaveCleared(game));
        }
    }
}

TEST(SpellInput, SimultaneousDefeatSuppressesWaveAndBossRewards)
{
    Core::Game game;
    const auto catalog = rewardCatalog();
    Core::Progression progress(catalog, std::nullopt, {"extra", {{"boss", "one"}}});
    View view(game, catalog, &progress);
    auto output = screen();
    view.render(output);
    for (const auto& monster : game.getMonsters())
        monster->setResistance(Core::Damage::Fire, 75);
    game.getMonolithe().onTakingDamage({10, Core::Damage::Normal});
    for (int i = 0; i < 3; ++i)
    {
        drawCircle(view, view.toScreen(Core::Arena::center), 12, i * 1000);
        view.onUpdate(.1f, start + (i + 1) * 1s);
    }
    ASSERT_TRUE(game.isLost());
    ASSERT_EQ(game.getAliveMonsterCount(), 0u);
    EXPECT_FALSE(progress.onBossDefeated(game, "boss"));
    EXPECT_EQ(progress.discoveries().spells().size(), 2u);
    EXPECT_EQ(progress.runSpells().spells().size(), 2u);
}

TEST(SpellInput, LastClickRewardsIntactFirstWaveImmediately)
{
    Core::Game game;
    const auto catalog = rewardCatalog();
    Core::Progression progress(catalog, std::nullopt, {"extra", {}});
    View view(game, catalog, &progress);
    auto output = screen();
    view.render(output);
    for (const auto& monster : game.getMonsters())
    {
        const auto p = view.monsterToScreen(monster->getPosition());
        EXPECT_FALSE(progress.runSpells().contains("extra"));
        tap(view, p);
        EXPECT_FALSE(monster->isAlive());
    }
    ASSERT_TRUE(game.isWaveCleared());
    EXPECT_EQ(game.getMonolithe().getLife(), 100);
    EXPECT_EQ(game.getCastAttempts(), 4u);
    EXPECT_TRUE(progress.runSpells().contains("extra"));
    EXPECT_TRUE(progress.discoveries().knowsSpell("extra"));
}

TEST(FireCircle, OneSecondGestureClearsWaveFiveOnThirdPulseAndBurnsDuringIntermission)
{
    Core::Game game;
    for (int wave = 1; wave < 5; ++wave)
    {
        for (const auto& enemy : game.getMonsters())
            enemy->onTakingDamage({100, Core::Damage::Normal});
        game.onUpdate(.1f);
        game.onUpdate(Core::Game::waveDelay);
    }
    ASSERT_EQ(game.getWaveNumber(), 5u);
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    const auto center = view.toScreen(Core::Arena::center);
    drawCircle(view, center, 12, 0, true, 1000);
    view.onUpdate(.1f, start + 1500ms);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 65);
    game.onUpdate(2);
    ASSERT_EQ(game.getAliveMonsterCount(), 8u);
    for (const auto& enemy : game.getMonsters())
        EXPECT_FLOAT_EQ(enemy->getLife(), 1);
    game.onUpdate(1);
    EXPECT_TRUE(game.isWaveCleared());
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 59);
    view.render(output);
    drawCircle(view, center, 12, 4500, false, 1000);
    view.onUpdate(.1f, start + 6s);
    game.onUpdate(3);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 18);
    EXPECT_FALSE(game.getMonolithe().isBurning());
    EXPECT_FLOAT_EQ(game.getNextWaveIn(), 1);
}

TEST(FireCircle, OnlyDeadTargetsDisplayZeroHealth)
{
    const auto& effect = *Core::prototypeCatalog().findSpell("fire.circle")->circleDamage;
    for (bool monolith : {true, false})
    {
        Core::Game game;
        Terminal::GameView view{game};
        auto output = screen();
        auto& enemy = game.spawnMonster({60, 35});
        game.selectMonster(&enemy);
        view.render(output);
        EXPECT_NE(output.ToString().find("Monolithe : 100/100 PV"), std::string::npos);
        EXPECT_NE(output.ToString().find("Cible : monstre - 60/60 PV"), std::string::npos);
        if (!monolith)
            game.getMonolithe().setResistance(Core::Damage::Fire, 100);
        Core::Destructible& target = monolith ? static_cast<Core::Destructible&>(game.getMonolithe()) : enemy;
        const int duration = int((target.getLife() - .5f - effect.damage.amount) * 1000 / effect.damagePerSecond);
        drawCircle(view, view.toScreen(Core::Arena::center), 12, 0, false, duration);
        view.onUpdate(.1f, start + std::chrono::milliseconds{duration} + 500ms);
        output.Clear();
        view.render(output);
        EXPECT_FALSE(game.isLost());
        EXPECT_FLOAT_EQ(target.getLife(), .5f);
        EXPECT_NE(output.ToString().find(monolith ? "Monolithe : 1/100 PV" : "Cible : monstre - 1/60 PV"),
                  std::string::npos);

        ASSERT_TRUE(target.isBurning());
        game.onUpdate(1.f);
        output.Clear();
        view.render(output);
        EXPECT_FLOAT_EQ(target.getLife(), 0);
        EXPECT_EQ(game.isLost(), monolith);
        EXPECT_EQ(game.getSelectedMonster(), nullptr);
        EXPECT_NE(output.ToString().find(monolith ? "Monolithe : 0/100 PV" : "Cible : aucune"), std::string::npos);
    }
}

TEST(FireCircle, ProjectionChangeBeforeDeadlineCancelsPendingCircle)
{
    // Issue #15: the deadline or a new press can be processed before the
    // render that notices a resize. Neither may resolve the stale gesture.
    struct Change { Size terminal; float aspect; bool pressBeforeRender; };
    for (const auto change : {Change{{96, 24}, 2.f, false}, Change{{80, 24}, 2.2f, false},
                              Change{{96, 24}, 2.f, true}, Change{{80, 24}, 2.2f, true}})
    {
        SCOPED_TRACE(change.terminal.width);
        SCOPED_TRACE(change.aspect);
        SCOPED_TRACE(change.pressBeforeRender);
        Core::Game game;
        Terminal::GameView view{game};
        view.setCellAspect(2.f);
        auto output = screen();
        view.render(output);
        drawCircle(view, view.toScreen(Core::Arena::center), 12, 0, false, 500);
        view.syncProjection(change.terminal, change.aspect);
        if (!change.pressBeforeRender)
        {
            view.onUpdate(.1f, start + 2000ms);
            EXPECT_EQ(game.getCastAttempts(), 0u);
            EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100.f);
            for (const auto& monster : game.getMonsters())
                EXPECT_TRUE(monster->isAlive());
            auto resized = ftxui::Screen::Create(ftxui::Dimension::Fixed(change.terminal.width),
                                                 ftxui::Dimension::Fixed(change.terminal.height));
            view.setCellAspect(change.aspect);
            view.render(resized);
        }
        // The next drawing stands alone: it does not extend the stale one.
        drawCircle(view, view.toScreen(Core::Arena::center), 12, 3000, false, 1000);
        view.onUpdate(.1f, start + 5000ms);
        ASSERT_TRUE(view.getLastRecognition());
        EXPECT_EQ(view.getLastRecognition()->drawingDuration, 1000ms);
        EXPECT_EQ(game.getCastAttempts(), 1u);
        EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 65.f);
    }
}

TEST(FireCircle, UnchangedProjectionKeepsPendingCircle)
{
    Core::Game game;
    Terminal::GameView view{game};
    view.setCellAspect(2.f);
    auto output = screen();
    view.render(output);
    drawCircle(view, view.toScreen(Core::Arena::center), 12, 0, false, 500);
    view.syncProjection({80, 24}, 2.f);
    view.onUpdate(.1f, start + 2000ms);
    view.syncProjection({80, 24}, 2.f);
    view.onUpdate(.1f, start + 2100ms);
    EXPECT_EQ(game.getCastAttempts(), 1u);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 67.5f);
}
