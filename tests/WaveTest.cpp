#include "Game.hpp"
#include "../src/terminal/GameView.hpp"

#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <limits>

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
        EXPECT_EQ(target.getPosition().y, refresh ? 29 : 30);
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
    game.onUpdate(2.f);
    EXPECT_FALSE(target.isSlowed());
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
    game.onUpdate(.6f);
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
        EXPECT_EQ(target.getPosition().y, 24);
    }

    Core::Game game;
    auto& target = game.spawnMonster({60, 20});
    target.applyWaterSlow();
    game.onUpdate(1.999999f);
    EXPECT_TRUE(target.isSlowed());
    game.onUpdate(.000001f);
    EXPECT_FALSE(target.isSlowed());
}
