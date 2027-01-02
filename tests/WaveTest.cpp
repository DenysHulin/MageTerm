#include "Game.hpp"
#include "../src/input/TriangleArea.hpp"
#include "../src/terminal/GameView.hpp"

#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <vector>

namespace
{
    void clearWave(Core::Game& game)
    {
        for (const auto& monster : game.getMonsters())
        {
            while (monster->isAlive())
            {
                game.selectMonster(monster.get());
                ASSERT_TRUE(game.castBasicSpell());
            }
        }
    }

    void traceGesture(Terminal::GameView& view, Input::LeftGestureInput::TimePoint& now,
                      std::initializer_list<Position> points)
    {
        using namespace std::chrono_literals;
        ftxui::Mouse mouse;
        mouse.button = ftxui::Mouse::Left;
        mouse.motion = ftxui::Mouse::Pressed;
        for (Position p : points)
        {
            const auto point = view.toScreen(p);
            mouse.x = point.x;
            mouse.y = point.y;
            view.onMouse(mouse, now);
            now += 20ms;
        }
        mouse.motion = ftxui::Mouse::Released;
        view.onMouse(mouse, now);
        now += 500ms;
        view.onUpdate(0.f, now);
    }

    float distance(Position a, Position b)
    {
        return std::hypot(float(a.x - b.x), float(a.y - b.y));
    }
}

TEST(Waves, MonolithIsCenteredAndFirstWaveSpawnsFarAwayOnAllSides)
{
    Core::Game game;
    const auto center = game.getMonolithe().getPosition();
    EXPECT_EQ(center.x, Core::Arena::size.width / 2);
    EXPECT_EQ(center.y, Core::Arena::size.height / 2);
    EXPECT_EQ(game.getWaveNumber(), 1u);
    EXPECT_EQ(game.getAliveMonsterCount(), 4u);
    bool north = false, south = false, east = false, west = false;
    for (const auto& monster : game.getMonsters())
    {
        const auto p = monster->getPosition();
        EXPECT_NEAR(distance(p, center), Core::Arena::spawnRadius, 0.75f);
        EXPECT_GT(p.x, 0);
        EXPECT_LT(p.x, Core::Arena::size.width);
        EXPECT_GT(p.y, 0);
        EXPECT_LT(p.y, Core::Arena::size.height);
        north |= p.y < center.y;
        south |= p.y > center.y;
        east |= p.x > center.x;
        west |= p.x < center.x;
    }
    EXPECT_TRUE(north && south && east && west);
    game.onUpdate(5);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100); // Real approach time.
    for (const auto& monster : game.getMonsters())
        EXPECT_NEAR(distance(monster->getPosition(), center), 36.5f, 0.75f);
}

TEST(Waves, OrdinaryEnemiesTravelThreeUnitsLessInTenSeconds)
{
    Core::Game game;
    const auto& enemy = *game.getMonsters().front();
    const auto start = enemy.getPosition();
    Core::Monster reference{game.getMonolithe(), start, 60.f, 3.f};
    reference.onUpdate(10.f);
    game.onUpdate(10.f);
    EXPECT_FLOAT_EQ(distance(start, reference.getPosition()), 30.f);
    EXPECT_FLOAT_EQ(distance(start, enemy.getPosition()), 27.f);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
}

TEST(Waves, WaitsForEveryEnemyThenCountsDownAndSpawnsLargerWave)
{
    Core::Game game;
    auto& first = *game.getMonsters().front();
    game.selectMonster(&first);
    ASSERT_TRUE(game.castBasicSpell());
    game.onUpdate(1);
    EXPECT_EQ(game.getWaveNumber(), 1u);
    EXPECT_EQ(game.getAliveMonsterCount(), 3u);
    EXPECT_FALSE(game.isWaveCleared());
    clearWave(game);
    ASSERT_TRUE(game.isWaveCleared());
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    EXPECT_FLOAT_EQ(game.getNextWaveIn(), Core::Game::waveDelay);
    game.onUpdate(Core::Game::waveDelay - 0.5f);
    EXPECT_EQ(game.getWaveNumber(), 1u);
    EXPECT_EQ(game.getAliveMonsterCount(), 0u);
    EXPECT_FLOAT_EQ(game.getNextWaveIn(), 0.5f);
    game.onUpdate(0.5f);
    EXPECT_EQ(game.getWaveNumber(), 2u);
    EXPECT_EQ(game.getAliveMonsterCount(), 5u);
    EXPECT_FALSE(game.isWaveCleared());
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    for (const auto& monster : game.getMonsters())
        EXPECT_NEAR(distance(monster->getPosition(), Core::Arena::center),
                    Core::Arena::spawnRadius, 0.75f);
}

TEST(Waves, IntermissionEndsAtFourSecondsAcrossFloatFrameSizes)
{
    for (int frames : {1, 41, 240, 400})
    {
        SCOPED_TRACE(frames);
        Core::Game game;
        clearWave(game);
        ASSERT_FLOAT_EQ(game.getNextWaveIn(), Core::Game::waveDelay);
        for (int frame = 0; frame < frames; ++frame)
        {
            EXPECT_EQ(game.getWaveNumber(), 1u);
            game.onUpdate(Core::Game::waveDelay / float(frames));
        }
        EXPECT_EQ(game.getWaveNumber(), 2u);
        EXPECT_EQ(game.getAliveMonsterCount(), 5u);
    }

    Core::Game game;
    clearWave(game);
    game.onUpdate(Core::Game::waveDelay - .000001f);
    EXPECT_EQ(game.getWaveNumber(), 1u);
    EXPECT_EQ(game.getAliveMonsterCount(), 0u);
    EXPECT_GT(game.getNextWaveIn(), 0.f);
    game.onUpdate(.000001f);
    EXPECT_EQ(game.getWaveNumber(), 2u);
    EXPECT_EQ(game.getAliveMonsterCount(), 5u);
}

TEST(Waves, RepeatedWavesRemoveCorpsesAndCapConcurrentEnemyCount)
{
    Core::Game game;
    for (int wave = 1; wave <= 15; ++wave)
    {
        SCOPED_TRACE(wave);
        ASSERT_EQ(game.getWaveNumber(), std::size_t(wave));
        EXPECT_EQ(game.getMonsters().size(), std::size_t(std::min(3 + wave, 12)));
        EXPECT_EQ(game.getMonsters().size(), game.getAliveMonsterCount());
        for (const auto& monster : game.getMonsters())
        {
            EXPECT_FLOAT_EQ(monster->getLife(), 20 + 5 * (wave - 1));
            const auto start = monster->getPosition();
            monster->onUpdate(10.f);
            EXPECT_NEAR(distance(start, monster->getPosition()), 27.f, 0.75f);
            game.selectMonster(monster.get());
            ASSERT_TRUE(game.castBasicSpell());
            EXPECT_FLOAT_EQ(monster->getLife(), 5 * (wave - 1));
        }
        clearWave(game);
        game.onUpdate(Core::Game::waveDelay);
    }
    EXPECT_FALSE(game.isLost());
}

TEST(Waves, ResetRestartsAtFirstWaveAndCancelsPendingCountdown)
{
    Core::Game game;
    clearWave(game);
    game.onUpdate(Core::Game::waveDelay);
    ASSERT_EQ(game.getWaveNumber(), 2u);
    clearWave(game);
    game.onUpdate(1);
    ASSERT_TRUE(game.isWaveCleared());
    game.reset();
    EXPECT_EQ(game.getWaveNumber(), 1u);
    EXPECT_EQ(game.getAliveMonsterCount(), 4u);
    for (const auto& monster : game.getMonsters())
        EXPECT_FLOAT_EQ(monster->getLife(), 20);
    EXPECT_FLOAT_EQ(game.getNextWaveIn(), 0);
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    game.onUpdate(Core::Game::waveDelay);
    EXPECT_EQ(game.getWaveNumber(), 1u);
}

TEST(Waves, LossStopsWavesAndInvalidTimeDoesNotAdvanceIntermission)
{
    Core::Game game;
    clearWave(game);
    game.onUpdate(-1);
    game.onUpdate(std::numeric_limits<float>::quiet_NaN());
    game.onUpdate(std::numeric_limits<float>::infinity());
    EXPECT_FLOAT_EQ(game.getNextWaveIn(), Core::Game::waveDelay);
    game.reset();
    game.onUpdate(60);
    ASSERT_TRUE(game.isLost());
    game.onUpdate(60);
    EXPECT_EQ(game.getWaveNumber(), 1u);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 0);
    EXPECT_FALSE(game.isWaveCleared());
}

TEST(Waves, ExternalEnemyDeathAlsoStartsIntermission)
{
    Core::Game game;
    for (const auto& monster : game.getMonsters())
        monster->onTakingDamage({1000, Core::Damage::Normal});
    game.onUpdate(0.1f);
    EXPECT_FLOAT_EQ(game.getNextWaveIn(), Core::Game::waveDelay);
    game.onUpdate(Core::Game::waveDelay);
    EXPECT_EQ(game.getWaveNumber(), 2u);
}

TEST(WaveView, ArenaCenterAndMouseSelectionFollowTerminalSize)
{
    for (const auto size : {Size{64, 22}, Size{80, 24}, Size{120, 40}})
    {
        Core::Game game;
        Terminal::GameView view{game};
        auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(size.width),
                                          ftxui::Dimension::Fixed(size.height));
        view.render(screen);
        ASSERT_TRUE(view.isReady());
        const auto center = view.toScreen(Core::Arena::center);
        EXPECT_NEAR(center.x, size.width / 2, 1);
        EXPECT_NEAR(center.y, size.height / 2, 1);
        for (const auto& monster : game.getMonsters())
        {
            const auto p = view.monsterToScreen(monster->getPosition());
            EXPECT_GT(p.x, 2);
            EXPECT_LT(p.x, size.width - 3);
            EXPECT_GT(p.y, 5);
            EXPECT_LT(p.y, size.height - 4);
            ftxui::Mouse event;
            event.button = ftxui::Mouse::Left;
            event.motion = ftxui::Mouse::Pressed;
            event.x = p.x;
            event.y = p.y;
            ASSERT_TRUE(view.onMouse(event));
            event.motion = ftxui::Mouse::Released;
            view.onMouse(event);
            EXPECT_EQ(game.getSelectedMonster(), nullptr);
            EXPECT_FLOAT_EQ(monster->getLife(), 0);
        }
        EXPECT_NE(screen.ToString().find("Vague : 1 | Ennemis : 4"), std::string::npos);
    }
}

TEST(WaveView, IntermissionDisplaysCountdownInsteadOfFinalVictory)
{
    Core::Game game;
    Terminal::GameView view{game};
    clearWave(game);
    auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(80), ftxui::Dimension::Fixed(24));
    view.render(screen);
    EXPECT_NE(screen.ToString().find("Prochaine dans 4 s."), std::string::npos);
    game.onUpdate(1);
    screen.Clear();
    view.render(screen);
    EXPECT_NE(screen.ToString().find("Prochaine dans 3 s."), std::string::npos);
}

TEST(Water, ExpiryInsideStepAndRefreshOnlyAffectWalking)
{
    for (bool refresh : {false, true})
    for (int steps : {1, 30})
    {
        Core::Game game;
        auto& target = game.spawnMonster({60, 20});
        auto& other = game.spawnMonster({20, 60});
        target.applyWaterSlow();
        game.onUpdate(1.f);
        EXPECT_EQ(target.getPosition().y, 22);
        EXPECT_EQ(other.getPosition().x, 23);
        if (refresh)
            target.applyWaterSlow();
        for (int i = 0; i < steps; ++i)
            game.onUpdate(3.f / steps);
        EXPECT_FALSE(target.isSlowed());
        EXPECT_EQ(target.getPosition().y, refresh ? 28 : 29);
        EXPECT_EQ(other.getPosition().x, 32);
        EXPECT_FLOAT_EQ(target.getLife(), 60);
        EXPECT_FLOAT_EQ(other.getLife(), 60);
        EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
    }
}

TEST(Water, ContactUsesSlowedArrivalThenNormalAttackInterval)
{
    Core::Game game;
    auto& target = game.spawnMonster({60, 50});
    target.applyWaterSlow();
    // Six units at half speed for two seconds, then full speed: contact at 3 s.
    game.onUpdate(2.f);
    EXPECT_FALSE(target.isSlowed());
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
    game.onUpdate(1.f);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 90);
    target.applyWaterSlow();
    game.onUpdate(.99f);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 90);
    game.onUpdate(.01f);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 80);
}

TEST(Water, SlowExpiresAtTwoSecondsAcrossFloatFrameSizes)
{
    for (int frames : {1, 20, 200})
    {
        SCOPED_TRACE(frames);
        Core::Game game;
        auto& target = game.spawnMonster({60, 20});
        target.applyWaterSlow();
        for (int frame = 0; frame < frames; ++frame)
        {
            EXPECT_TRUE(target.isSlowed());
            game.onUpdate(2.f / frames);
        }
        EXPECT_FALSE(target.isSlowed());
        EXPECT_EQ(target.getPosition().y, 23);
    }

    Core::Game game;
    auto& target = game.spawnMonster({60, 20});
    target.applyWaterSlow();
    game.onUpdate(1.999999f);
    EXPECT_TRUE(target.isSlowed());
    game.onUpdate(.000001f);
    EXPECT_FALSE(target.isSlowed());
}

TEST(Water, ClosureUsesLongestSideBeforeJoiningEndpoints)
{
    Input::SymbolInputHelper helper;
    helper.addSymbol("triangle", {{{50, 0}, {100, 80}, {0, 80}, {50, 0}}});
    for (float gap : {0.f, 10.f, 10.1f})
    {
        const Input::Drawing ink{{{0, 80}, {50, 0}, {100, 80}, {gap, 80}}};
        EXPECT_EQ(helper.recognize(ink).has_value(), gap <= 10);
        EXPECT_EQ(Input::TriangleArea::fromDrawing(ink).has_value(), gap <= 10);
        const Input::Drawing overshoot{{{0, 80}, {50, 0}, {100, 80}, {-gap, 80}}};
        EXPECT_EQ(helper.recognize(overshoot).has_value(), gap <= 10);
    }
    EXPECT_FALSE(helper.recognize({{{0, 0}, {10, 0}, {20, 0}, {0, 0}}}));
    EXPECT_FALSE(helper.recognize({{{0, 0}, {0, 0}, {0, 0}, {0, 0}}}));
}

TEST(Water, CombatRespectsTriangleHeightBeforeAndAfterAcquisition)
{
    for (bool acquired : {false, true})
    {
        for (int height : {1, 9, 10, 20})
        {
            SCOPED_TRACE(testing::Message() << "acquired=" << acquired << ", height=" << height);
            Core::Game game;
            const auto& catalog = Core::prototypeCatalog();
            Core::Progression progress{catalog, std::nullopt, {"water.triangle", {}}};
            Terminal::GameView view{game, catalog, &progress};
            view.setCellAspect(1.f);
            auto now = Input::LeftGestureInput::TimePoint{};
            if (acquired)
            {
                clearWave(game);
                view.onUpdate(0.f, now);
                game.onUpdate(Core::Game::waveDelay);
            }
            ASSERT_EQ(progress.runSpells().contains("water.triangle"), acquired);
            auto& target = game.spawnMonster({60, 20 + height / 2});
            auto* selected = game.getMonsters().front().get();
            ASSERT_NE(selected, &target);
            game.selectMonster(selected);
            auto output = ftxui::Screen::Create(ftxui::Dimension::Fixed(140), ftxui::Dimension::Fixed(134));
            view.render(output);
            const auto known = progress.discoveries().spells();
            const auto attempts = game.getCastAttempts();
            const auto selectedLife = selected->getLife();
            const int endX = height == 1 ? 11 : 10;
            traceGesture(view, now, {{10, 20}, {110, 20}, {60, 20 + height}, {endX, 20}});

            ASSERT_TRUE(view.getLastRecognition());
            ASSERT_TRUE(view.getLastRecognition()->match);
            const bool triangle = height >= 10;
            EXPECT_EQ(view.getLastRecognition()->match->name, triangle ? "triangle" : "trait");
            EXPECT_EQ(target.isSlowed(), acquired && triangle);
            // Ten water damage on the first touch, nothing before acquisition or on a line.
            EXPECT_FLOAT_EQ(target.getLife(), acquired && triangle ? 50.f : 60.f);
            EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100.f);
            if (!acquired && triangle)
            {
                output.Clear();
                view.render(output);
                EXPECT_NE(output.ToString().find("Sort indisponible."), std::string::npos);
                EXPECT_EQ(game.getSelectedMonster(), selected);
                EXPECT_EQ(game.getCastAttempts(), attempts);
                EXPECT_EQ(progress.discoveries().spells(), known);
                EXPECT_FALSE(progress.runSpells().contains("water.triangle"));
                EXPECT_FLOAT_EQ(target.getLife(), 60.f);
                EXPECT_FLOAT_EQ(selected->getLife(), selectedLife);
                EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100.f);
            }
        }
    }
}

TEST(Water, DrawnTriangleSamplesCentersOnceAndRefreshesOnlyCurrentHits)
{
    using namespace std::chrono_literals;
    Core::Game game;
    const auto& catalog = Core::prototypeCatalog();
    Core::Progression progress{catalog, std::nullopt, {"water.triangle", {}}};
    Terminal::GameView view{game, catalog, &progress};
    view.setCellAspect(1.f);
    auto output = ftxui::Screen::Create(ftxui::Dimension::Fixed(140), ftxui::Dimension::Fixed(134));
    view.render(output);
    auto now = Input::LeftGestureInput::TimePoint{};
    const auto trace = [&](std::initializer_list<Position> points) {
        traceGesture(view, now, points);
    };
    const auto draw = [&](int gap) {
        trace({{40, 40}, {60, 10}, {80, 40}, {40 + gap, 40}});
    };
    const auto noisyReturn = [&](int y) {
        trace({{10, y}, {110, y}, {60, y + 1}, {11, y}});
        ASSERT_TRUE(view.getLastRecognition());
        ASSERT_TRUE(view.getLastRecognition()->match);
        EXPECT_EQ(view.getLastRecognition()->match->name, "trait");
    };
    const auto shallow = [&] {
        trace({{10, 20}, {110, 20}, {60, 40}, {10, 20}});
        ASSERT_TRUE(view.getLastRecognition());
        ASSERT_TRUE(view.getLastRecognition()->match);
        EXPECT_EQ(view.getLastRecognition()->match->name, "triangle");
    };
    auto& locked = game.spawnMonster({60, 30});
    const auto* selected = game.getMonsters().front().get();
    game.selectMonster(game.getMonsters().front().get());
    const auto knownBefore = progress.discoveries().spells();
    noisyReturn(29);
    EXPECT_FALSE(locked.isSlowed());
    shallow();
    output.Clear();
    view.render(output);
    EXPECT_NE(output.ToString().find("Sort indisponible."), std::string::npos);
    EXPECT_FALSE(locked.isSlowed());
    EXPECT_EQ(game.getSelectedMonster(), selected);
    EXPECT_EQ(game.getCastAttempts(), 0u);
    EXPECT_FLOAT_EQ(locked.getLife(), 60);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
    EXPECT_EQ(progress.discoveries().spells(), knownBefore);
    EXPECT_FALSE(progress.discoveries().knowsSpell("water.triangle"));
    EXPECT_FALSE(progress.runSpells().contains("water.triangle"));
    EXPECT_FALSE(view.hasHeldInput());
    const auto corner = view.toScreen({10, 20});
    // A refused triangle shows the failure x, never a success stroke.
    EXPECT_EQ(output.PixelAt(corner.x, corner.y).character, "x");
    EXPECT_EQ(output.PixelAt(corner.x, corner.y).foreground_color, ftxui::Color::RedLight);
    EXPECT_EQ(output.ToString().find("Soutien Eau"), std::string::npos);
    clearWave(game);
    view.onUpdate(0.f, now);
    game.onUpdate(Core::Game::waveDelay);
    auto& fractional = game.spawnMonster({60, 40});
    game.onUpdate(.1f);
    ASSERT_EQ(fractional.getPosition().y, 40);
    ASSERT_GT(fractional.centerY(), 40.);
    auto& inside = game.spawnMonster({60, 39});
    auto& edge = game.spawnMonster({55, 40});
    auto& vertex = game.spawnMonster({60, 10});
    auto& outside = game.spawnMonster({60, 9});
    auto& middle = game.spawnMonster({60, 25});
    view.render(output);
    noisyReturn(24);
    EXPECT_FALSE(middle.isSlowed());
    draw(5);
    EXPECT_FALSE(middle.isSlowed());
    draw(4);
    ASSERT_TRUE(middle.isSlowed());
    EXPECT_TRUE(inside.isSlowed());
    EXPECT_TRUE(edge.isSlowed());
    EXPECT_FALSE(fractional.isSlowed());
    EXPECT_TRUE(vertex.isSlowed());
    EXPECT_FALSE(outside.isSlowed());
    // Ten water damage for each first touch, nothing for a miss.
    EXPECT_FLOAT_EQ(middle.getLife(), 50);
    EXPECT_FLOAT_EQ(inside.getLife(), 50);
    EXPECT_FLOAT_EQ(edge.getLife(), 50);
    EXPECT_FLOAT_EQ(vertex.getLife(), 50);
    EXPECT_FLOAT_EQ(fractional.getLife(), 60);
    EXPECT_FLOAT_EQ(outside.getLife(), 60);
    game.onUpdate(1.f);
    EXPECT_NEAR(inside.centerY(), 40.5, 1e-6);
    EXPECT_TRUE(inside.isSlowed());
    EXPECT_DOUBLE_EQ(outside.centerY(), 12.);
    EXPECT_FALSE(outside.isSlowed());
    draw(0);
    EXPECT_TRUE(outside.isSlowed());
    // First touch for the newcomer, renewed freeze without damage for the middle one.
    EXPECT_FLOAT_EQ(outside.getLife(), 50);
    EXPECT_FLOAT_EQ(middle.getLife(), 50);
    game.onUpdate(1.f);
    EXPECT_FALSE(inside.isSlowed());
    EXPECT_TRUE(middle.isSlowed());
    game.onUpdate(1.f);
    EXPECT_FALSE(middle.isSlowed());
    EXPECT_NEAR(middle.centerY(), 29.5, 1e-6);
    EXPECT_FLOAT_EQ(middle.getLife(), 50);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
    trace({{10, 26}, {110, 26}, {60, 36}, {10, 26}});
    ASSERT_TRUE(view.getLastRecognition());
    ASSERT_TRUE(view.getLastRecognition()->match);
    EXPECT_EQ(view.getLastRecognition()->match->name, "triangle");
    EXPECT_TRUE(middle.isSlowed());
    // The freeze had expired: this first touch hurts again.
    EXPECT_FLOAT_EQ(middle.getLife(), 40);
    game.onUpdate(3.f);
    EXPECT_FALSE(middle.isSlowed());
    shallow();
    EXPECT_TRUE(middle.isSlowed());
    EXPECT_FLOAT_EQ(middle.getLife(), 30);
    view.restart();
    view.render(output);
    auto& known = game.spawnMonster({60, 30});
    draw(0);
    EXPECT_FALSE(known.isSlowed());
    EXPECT_FLOAT_EQ(known.getLife(), 60);
}

TEST(Water, FirstTouchDealsWaterDamageOncePerFreeze)
{
    Core::Game game;
    const auto& catalog = Core::prototypeCatalog();
    Core::Progression progress{catalog, std::nullopt, {"water.triangle", {}}};
    Terminal::GameView view{game, catalog, &progress};
    view.setCellAspect(1.f);
    auto output = ftxui::Screen::Create(ftxui::Dimension::Fixed(140), ftxui::Dimension::Fixed(134));
    view.render(output);
    auto now = Input::LeftGestureInput::TimePoint{};
    clearWave(game);
    view.onUpdate(0.f, now);
    game.onUpdate(Core::Game::waveDelay);
    ASSERT_TRUE(progress.runSpells().contains("water.triangle"));
    auto& target = game.spawnMonster({60, 25});
    auto& resistant = game.spawnMonster({60, 35});
    resistant.setResistance(Core::Damage::Water, 50.f);
    const auto draw = [&] {
        traceGesture(view, now, {{10, 20}, {110, 20}, {60, 40}, {10, 20}});
    };
    draw();
    ASSERT_TRUE(target.isSlowed());
    ASSERT_TRUE(resistant.isSlowed());
    EXPECT_FLOAT_EQ(target.getLife(), 50);
    EXPECT_FLOAT_EQ(resistant.getLife(), 55);
    draw();
    EXPECT_TRUE(target.isSlowed());
    EXPECT_TRUE(resistant.isSlowed());
    EXPECT_FLOAT_EQ(target.getLife(), 50);
    EXPECT_FLOAT_EQ(resistant.getLife(), 55);
    game.onUpdate(2.f);
    EXPECT_FALSE(target.isSlowed());
    EXPECT_FALSE(resistant.isSlowed());
    draw();
    EXPECT_TRUE(target.isSlowed());
    EXPECT_TRUE(resistant.isSlowed());
    EXPECT_FLOAT_EQ(target.getLife(), 40);
    EXPECT_FLOAT_EQ(resistant.getLife(), 50);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100.f);
}

TEST(Water, FirstTouchCanClearTheWave)
{
    Core::Game game;
    const auto& catalog = Core::prototypeCatalog();
    Core::Progression progress{catalog, std::nullopt, {"water.triangle", {}}};
    Terminal::GameView view{game, catalog, &progress};
    view.setCellAspect(1.f);
    auto output = ftxui::Screen::Create(ftxui::Dimension::Fixed(140), ftxui::Dimension::Fixed(134));
    view.render(output);
    auto now = Input::LeftGestureInput::TimePoint{};
    clearWave(game);
    view.onUpdate(0.f, now);
    game.onUpdate(Core::Game::waveDelay);
    ASSERT_EQ(game.getWaveNumber(), 2u);
    ASSERT_TRUE(progress.runSpells().contains("water.triangle"));
    auto& last = game.spawnMonster({60, 25});
    for (const auto& monster : game.getMonsters())
    {
        if (monster.get() == &last)
            continue;
        while (monster->isAlive())
        {
            game.selectMonster(monster.get());
            ASSERT_TRUE(game.castBasicSpell());
        }
    }
    last.onTakingDamage({50.f, Core::Damage::Normal});
    ASSERT_FLOAT_EQ(last.getLife(), 10);
    game.selectMonster(&last);
    traceGesture(view, now, {{10, 20}, {110, 20}, {60, 40}, {10, 20}});
    EXPECT_FALSE(last.isAlive());
    EXPECT_FALSE(last.isSlowed());
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    EXPECT_EQ(game.getAliveMonsterCount(), 0u);
    EXPECT_EQ(game.getLastClearedWave(), 2u);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100.f);
}

TEST(Water, EachTriangleGestureIsOneAttemptAndALostGameIsRefused)
{
    Core::Game game;
    const auto& catalog = Core::prototypeCatalog();
    Core::Progression progress{catalog, std::nullopt, {"water.triangle", {}}};
    Terminal::GameView view{game, catalog, &progress};
    view.setCellAspect(1.f);
    auto output = ftxui::Screen::Create(ftxui::Dimension::Fixed(140), ftxui::Dimension::Fixed(134));
    view.render(output);
    auto now = Input::LeftGestureInput::TimePoint{};
    clearWave(game);
    view.onUpdate(0.f, now);
    game.onUpdate(Core::Game::waveDelay);
    ASSERT_TRUE(progress.runSpells().contains("water.triangle"));
    const auto draw = [&] {
        traceGesture(view, now, {{10, 20}, {110, 20}, {60, 40}, {10, 20}});
    };
    const auto status = [&] {
        output.Clear();
        view.render(output);
        return output.ToString();
    };
    auto attempts = game.getCastAttempts();
    // A gesture without any monster inside is still one attempt.
    draw();
    EXPECT_EQ(game.getCastAttempts(), ++attempts);
    EXPECT_NE(status().find("Soutien Eau : aucune cible."), std::string::npos);
    auto& target = game.spawnMonster({60, 25});
    auto& dying = game.spawnMonster({60, 35});
    dying.onTakingDamage({55.f, Core::Damage::Normal});
    view.render(output);
    // Two monsters in the area, one attempt; the one killed is no longer counted as frozen.
    draw();
    EXPECT_EQ(game.getCastAttempts(), ++attempts);
    EXPECT_FLOAT_EQ(target.getLife(), 50.f);
    EXPECT_FALSE(dying.isAlive());
    EXPECT_FALSE(dying.isSlowed());
    EXPECT_NE(status().find("Soutien Eau : 1 monstre(s) gele(s), 2 touche(s)."), std::string::npos);
    // A renewal without damage is one attempt too, and the dead monster stays untouched.
    draw();
    EXPECT_EQ(game.getCastAttempts(), ++attempts);
    EXPECT_FLOAT_EQ(target.getLife(), 50.f);
    EXPECT_FALSE(dying.isSlowed());
    EXPECT_NE(status().find("Soutien Eau : 1 monstre(s) gele(s), 0 touche(s)."), std::string::npos);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100.f);

    game.onUpdate(2.f);
    ASSERT_FALSE(target.isSlowed());
    Core::Destructible* monolithe = &game.getMonolithe();
    ASSERT_EQ(game.castAreaSpell(Core::Spell{{100, Core::Damage::Fire}}, {&monolithe, 1}), 1u);
    ASSERT_TRUE(game.isLost());
    attempts = game.getCastAttempts();
    const auto life = target.getLife();
    draw();
    EXPECT_EQ(game.getCastAttempts(), attempts);
    EXPECT_FALSE(target.isSlowed());
    EXPECT_FLOAT_EQ(target.getLife(), life);
}

TEST(Water, PrototypeRecognizesShallowTrianglesWithoutLosingLineDiagnostics)
{
    Input::SymbolInputHelper helper;
    for (const auto& symbol : Core::prototypeCatalog().symbols())
        for (const auto& example : symbol.examples)
            helper.addSymbol(symbol.id, example);

    const Input::Drawing shallow{{{0, 0}, {100, 0}, {50, 20}, {0, 0}}};
    ASSERT_TRUE(Input::TriangleArea::fromDrawing(shallow));
    const auto check = [&](const Input::Drawing& drawing, const char* expected) {
        const auto match = helper.recognize(drawing);
        ASSERT_TRUE(match);
        EXPECT_EQ(match->name, expected);
    };
    check(shallow, "triangle");
    for (float height : {1.f, 9.f, 10.f, 16.f, 20.f})
    {
        SCOPED_TRACE(height);
        const Input::Drawing drawing{{{0, 0}, {100, 0}, {50, height}, {0, 0}}};
        EXPECT_EQ(Input::TriangleArea::fromDrawing(drawing).has_value(), height >= 10);
        check(drawing, height >= 10 ? "triangle" : "trait");
    }
    check({{{0, 0}, {100, 0}, {50, 1}, {1, 0}}}, "trait");
    check({{{0, 0}, {50, -20}, {100, 0}, {0, 0}}}, "triangle");
    check({{{0, 0}, {50, 0}, {100, 0}}}, "trait");
    check({{{0, 0}, {100, 0}, {50, 0}, {0, 0}}}, "trait");
    check({{{0, 0}, {100, 0}, {50, 20}, {11, 0}}}, "trait");
    for (const auto& symbol : Core::prototypeCatalog().symbols())
        for (const auto& example : symbol.examples)
            check(example, symbol.id.c_str());
}

namespace
{
    // Every cell a terminal reports while the left button is held, like a real drag.
    void dragCells(Terminal::GameView& view, Input::LeftGestureInput::TimePoint& now,
                   std::initializer_list<Position> corners)
    {
        using namespace std::chrono_literals;
        ftxui::Mouse mouse;
        mouse.button = ftxui::Mouse::Left;
        mouse.motion = ftxui::Mouse::Pressed;
        std::vector<Position> cells;
        for (auto corner = corners.begin(); corner + 1 != corners.end(); ++corner)
        {
            Position p = corner[0];
            const Position end = corner[1];
            const int dx = std::abs(end.x - p.x), dy = -std::abs(end.y - p.y);
            const int sx = p.x < end.x ? 1 : -1, sy = p.y < end.y ? 1 : -1;
            for (int error = dx + dy;;)
            {
                if (cells.empty() || cells.back().x != p.x || cells.back().y != p.y)
                    cells.push_back(p);
                if (p.x == end.x && p.y == end.y)
                    break;
                const int twice = 2 * error;
                if (twice >= dy) { error += dy; p.x += sx; }
                if (twice <= dx) { error += dx; p.y += sy; }
            }
        }
        for (const auto cell : cells)
        {
            mouse.x = cell.x;
            mouse.y = cell.y;
            view.onMouse(mouse, now);
            now += 10ms;
        }
        mouse.motion = ftxui::Mouse::Released;
        view.onMouse(mouse, now);
        now += 500ms;
        view.onUpdate(0.f, now);
    }
}

TEST(Water, TerminalTriangleClosedWithinOneCellIsRecognized)
{
    // 80x24, cell aspect 2: one row is two physical units, more than 10% of a
    // 12-cell triangle side. A hand-drawn triangle that ends in a neighbouring
    // cell still looks closed and must be accepted; two cells away stays open,
    // and a short fourth side is not absorbed as staircase noise.
    struct Case { const char* name; std::initializer_list<Position> corners; bool triangle; };
    const std::initializer_list<Case> cases{
        {"exact", {{48, 9}, {42, 15}, {54, 15}, {48, 9}}, true},
        {"ends one row below the start", {{48, 9}, {42, 15}, {54, 15}, {48, 10}}, true},
        {"ends one cell diagonally off", {{48, 9}, {42, 15}, {54, 15}, {49, 10}}, true},
        {"overshoots one cell past the start", {{48, 9}, {42, 15}, {54, 15}, {48, 9}, {47, 10}}, true},
        {"side wobbles by one cell", {{48, 9}, {45, 12}, {44, 12}, {42, 15}, {54, 15}, {48, 9}}, true},
        {"line out and back two rows apart closes nothing", {{40, 12}, {54, 12}, {40, 14}}, false},
        {"open by two rows", {{48, 9}, {42, 15}, {54, 15}, {49, 11}}, false},
        {"open by two columns", {{48, 9}, {42, 15}, {54, 15}, {50, 9}}, false},
        // Review of PR #12: neither may become a triangle.
        {"wide shape open by two columns", {{42, 10}, {54, 10}, {48, 15}, {44, 10}}, false},
        {"closed four-sided shape", {{42, 10}, {54, 10}, {47, 15}, {49, 15}, {42, 10}}, false},
        {"line out and back", {{40, 12}, {54, 12}, {40, 13}}, false},
    };
    for (const auto& test : cases)
    {
        SCOPED_TRACE(test.name);
        Core::Game game;
        const auto& catalog = Core::prototypeCatalog();
        Core::Progression progress{catalog, std::nullopt, {"water.triangle", {}}};
        Terminal::GameView view{game, catalog, &progress};
        view.setCellAspect(2.f);
        auto output = ftxui::Screen::Create(ftxui::Dimension::Fixed(80), ftxui::Dimension::Fixed(24));
        view.render(output);
        auto now = Input::LeftGestureInput::TimePoint{};
        clearWave(game);
        view.onUpdate(0.f, now);
        game.onUpdate(Core::Game::waveDelay);
        ASSERT_TRUE(progress.runSpells().contains("water.triangle"));
        output.Clear();
        view.render(output);
        dragCells(view, now, test.corners);
        ASSERT_TRUE(view.getLastRecognition());
        ASSERT_EQ(view.getLastRecognition()->drawing.size(), 1u);
        const auto& match = view.getLastRecognition()->match;
        EXPECT_EQ(match && match->name == "triangle", test.triangle);
        output.Clear();
        view.render(output);
        EXPECT_EQ(output.ToString().find("Soutien Eau") != std::string::npos, test.triangle);
    }
}

namespace
{
    // Deterministic 80x24 mouse stroke (cell aspect 2): one event per cell
    // crossed along a closed polygon, reported at the cell's own coordinates.
    Input::Drawing quantizedStroke(const std::vector<Input::Point>& corners)
    {
        Input::Stroke stroke;
        for (std::size_t i = 0; i + 1 < corners.size(); ++i)
        {
            for (int step = 0; step <= 200; ++step)
            {
                const float t = step / 200.f;
                const float x = corners[i].x + t * (corners[i + 1].x - corners[i].x);
                const float y = corners[i].y + t * (corners[i + 1].y - corners[i].y);
                const Input::Point cell{std::floor(x), 2.f * std::floor(y / 2.f)};
                if (stroke.empty() || stroke.back().x != cell.x || stroke.back().y != cell.y)
                    stroke.push_back(cell);
            }
        }
        return {stroke};
    }

    // The full catalog, fed with cells twice as tall as wide.
    Input::SymbolInputHelper terminalHelper()
    {
        Input::SymbolInputHelper helper;
        for (const auto& symbol : Core::prototypeCatalog().symbols())
            for (const auto& example : symbol.examples)
                helper.addSymbol(symbol.id, example);
        helper.setInputCell({1.f, 2.f});
        return helper;
    }

    // Accepted drawings out of 144: 3 sizes, 12 orientations, 4 sub-cell offsets.
    int acceptedTriangles(const std::vector<Input::Point>& unit)
    {
        const auto helper = terminalHelper();
        int accepted = 0;
        for (float size : {14.f, 18.f, 24.f})
            for (int turn = 0; turn < 12; ++turn)
                for (float offset : {0.f, .25f, .5f, .75f})
                {
                    const float angle = turn * std::numbers::pi_v<float> / 6.f + .1f;
                    std::vector<Input::Point> corners;
                    for (auto p : unit)
                        corners.push_back(
                            {40.f + offset + size * (p.x * std::cos(angle) - p.y * std::sin(angle)),
                             30.f + 2.f * offset + size * (p.x * std::sin(angle) + p.y * std::cos(angle))});
                    const auto match = helper.recognize(quantizedStroke(corners));
                    accepted += match && match->name == "triangle";
                }
        return accepted;
    }

    std::vector<Input::Point> regularPolygon(int sides)
    {
        std::vector<Input::Point> corners;
        for (int i = 0; i <= sides; ++i)
        {
            const float angle = 2.f * std::numbers::pi_v<float> * (i % sides) / sides;
            corners.push_back({.55f * std::cos(angle), .55f * std::sin(angle)});
        }
        return corners;
    }
}

TEST(Water, CellQuantizedTrianglesAreRecognizedInAnyOrientation)
{
    // Owner report: exact hand-drawn triangles were refused once snapped to
    // cells, because the snapped corners tilt both adjacent sides.
    EXPECT_GE(acceptedTriangles(regularPolygon(3)), 100); // 62 with strict corners.
}

TEST(Water, CellQuantizedCirclesSquaresLinesAndScribblesStayRejected)
{
    for (int sides : {4, 5, 6, 48})
    {
        SCOPED_TRACE(sides);
        EXPECT_EQ(acceptedTriangles(regularPolygon(sides)), 0);
    }
    EXPECT_EQ(acceptedTriangles({{-.5f, -.25f}, {.5f, -.25f}, {.5f, .25f}, {-.5f, .25f}, {-.5f, -.25f}}), 0);
    EXPECT_EQ(acceptedTriangles({{-.5f, 0}, {.5f, 0}}), 0);
    EXPECT_EQ(acceptedTriangles({{-.5f, 0}, {.5f, 0}, {-.5f, 0}}), 0);
    EXPECT_EQ(acceptedTriangles({{-.5f, -.3f}, {.4f, -.1f}, {-.3f, .1f}, {.5f, .3f},
                                 {-.1f, -.4f}, {.1f, .5f}, {-.5f, -.3f}}), 0);
}

TEST(Water, CellQuantizedTruncatedTipsAreNotAbsorbedByTheCornerMove)
{
    // Review of PR #34: the short side is 20% of the base, two columns wide.
    const auto helper = terminalHelper();
    for (int i = 0; i < 22; ++i)
        for (int j = 0; j < 22; ++j)
        {
            const float x = i / 22.f, y = j / 11.f;
            const auto match = helper.recognize(quantizedStroke(
                {{40 + x, 16 + y}, {50 + x, 16 + y}, {46 + x, 24 + y}, {44 + x, 24 + y}, {40 + x, 16 + y}}));
            ASSERT_FALSE(match && match->name == "triangle") << i << ',' << j;
        }
    // Other sizes and orientations: no more than the strict corners accepted.
    EXPECT_LE(acceptedTriangles({{-.5f, -.35f}, {.5f, -.35f}, {.1f, .35f}, {-.1f, .35f}, {-.5f, -.35f}}), 2);
}
