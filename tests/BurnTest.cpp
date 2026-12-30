#include "Game.hpp"
#include "progression/Progression.hpp"

#include <gtest/gtest.h>
#include <chrono>
#include <cmath>

using namespace std::chrono_literals;

namespace
{
    void ignite(Core::Game& game, std::initializer_list<Core::Destructible*> targets,
                std::chrono::milliseconds duration = 0ms)
    {
        const auto& effect = *Core::prototypeCatalog().findSpell("fire.circle")->circleDamage;
        ASSERT_EQ(game.castAreaSpell(effect.makeSpell(duration), targets).touched, targets.size());
    }

    void removeWave(Core::Game& game)
    {
        for (const auto& monster : game.getMonsters())
            monster->onTakingDamage({100, Core::Damage::Normal});
    }
}

TEST(Burn, DirectAndPeriodicDamageUseCurrentResistanceAndRespectImmunity)
{
    Core::Game game;
    auto& resistant = game.spawnMonster({60, 30});
    auto& immune = game.spawnMonster({60, 31});
    resistant.setResistance(Core::Damage::Fire, 50);
    immune.setResistance(Core::Damage::Fire, 100);
    ignite(game, {&resistant, &immune}, 2s);
    EXPECT_FLOAT_EQ(resistant.getLife(), 40);
    EXPECT_FALSE(immune.isBurning());
    game.onUpdate(.75f);
    EXPECT_FLOAT_EQ(resistant.getLife(), 40);
    game.onUpdate(.25f);
    EXPECT_FLOAT_EQ(resistant.getLife(), 39);
    EXPECT_FALSE(immune.isBurning());
    resistant.setResistance(Core::Damage::Fire, 25);
    game.onUpdate(1);
    EXPECT_FLOAT_EQ(resistant.getLife(), 37.5f);
    game.onUpdate(1);
    EXPECT_FLOAT_EQ(resistant.getLife(), 36);
    EXPECT_FALSE(resistant.isBurning());
    game.onUpdate(1);
    EXPECT_FLOAT_EQ(resistant.getLife(), 36);
    EXPECT_FLOAT_EQ(immune.getLife(), 60);
}

TEST(Burn, SharedNeighborAtTwoUnitsReceivesOneDelayedBurnEvenFromLethalPulses)
{
    Core::Game game;
    auto& north = game.spawnMonster({60, 30});
    auto& south = game.spawnMonster({60, 34});
    auto& shared = game.spawnMonster({60, 32});
    auto& beyond = game.spawnMonster({62, 29}); // sqrt(5) initially, still > 2 at t=1.
    for (auto* source : {&north, &south})
        source->onTakingDamage({28, Core::Damage::Normal});
    ignite(game, {&north, &south});
    game.onUpdate(1);
    EXPECT_FALSE(north.isAlive());
    EXPECT_FALSE(south.isAlive());
    EXPECT_FALSE(north.isBurning());
    EXPECT_TRUE(shared.isBurning());
    EXPECT_FLOAT_EQ(shared.getLife(), 60);
    EXPECT_FALSE(beyond.isBurning());
    game.onUpdate(1);
    EXPECT_FLOAT_EQ(shared.getLife(), 58);
    game.onUpdate(2);
    EXPECT_FLOAT_EQ(shared.getLife(), 54);
    EXPECT_FALSE(shared.isBurning());
    EXPECT_FLOAT_EQ(beyond.getLife(), 60);
}

TEST(Burn, SpreadUsesContinuousPositionsAtPulseAndNeverChains)
{
    Core::Game game;
    auto& source = game.spawnMonster({60, 46});
    auto& neighbor = game.spawnMonster({62, 47});
    auto& next = game.spawnMonster({64, 47});
    ignite(game, {&source});
    EXPECT_FALSE(neighbor.isBurning());
    game.onUpdate(1);
    // Initial distance sqrt(5) shrinks to ~1.9. Rounded centers still give sqrt(5).
    EXPECT_TRUE(neighbor.isBurning());
    EXPECT_FALSE(next.isBurning());
    game.onUpdate(3);
    EXPECT_FLOAT_EQ(neighbor.getLife(), 54);
    EXPECT_FLOAT_EQ(next.getLife(), 60);
    EXPECT_FALSE(next.isBurning());
}

TEST(Burn, RefreshAfterTransmissionRestartsOnlyTheThreePulses)
{
    Core::Game game;
    auto& source = game.spawnMonster({60, 30});
    source.setResistance(Core::Damage::Fire, 50);
    ignite(game, {&source});
    game.onUpdate(1.5f);
    EXPECT_FLOAT_EQ(source.getLife(), 44);
    auto& late = game.spawnMonster({60, 35});
    ignite(game, {&source});
    game.onUpdate(.5f);
    EXPECT_FLOAT_EQ(source.getLife(), 29);
    game.onUpdate(.5f);
    EXPECT_FLOAT_EQ(source.getLife(), 28);
    EXPECT_FALSE(late.isBurning());
    game.onUpdate(2);
    EXPECT_FLOAT_EQ(source.getLife(), 26);
    EXPECT_FALSE(source.isBurning());
    EXPECT_FLOAT_EQ(late.getLife(), 60);
}

TEST(Burn, MonolithIsNeverASpreadEndpointAndResetDropsAllTimers)
{
    Core::Game game;
    auto& enemy = game.spawnMonster({60, 59});
    ignite(game, {&game.getMonolithe()});
    game.onUpdate(1);
    EXPECT_FALSE(enemy.isBurning());
    game.reset();
    EXPECT_FALSE(game.getMonolithe().isBurning());
    auto& source = game.spawnMonster({60, 59});
    ignite(game, {&source});
    game.onUpdate(1);
    EXPECT_FALSE(game.getMonolithe().isBurning());
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 80);
    game.reset();
    game.onUpdate(3);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
    EXPECT_EQ(game.getAliveMonsterCount(), 4u);
}

TEST(Burn, ContactAtLethalPulseCountsButLaterContactDoesNot)
{
    for (int distance : {7, 8})
        for (int frames : {1, 24})
        {
            SCOPED_TRACE(distance);
            SCOPED_TRACE(frames);
            Core::Game game;
            removeWave(game);
            auto& last = game.spawnMonster({60, 60 - distance});
            last.onTakingDamage({28, Core::Damage::Normal});
            game.selectMonster(&last);
            ignite(game, {&last});
            for (int i = 0; i < frames; ++i)
                game.onUpdate(3.f / frames);
            EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), distance == 7 ? 90 : 100);
            EXPECT_TRUE(game.isWaveCleared());
            EXPECT_EQ(game.getSelectedMonster(), nullptr);
            EXPECT_FLOAT_EQ(game.getNextWaveIn(), 2);
            game.onUpdate(2);
            EXPECT_EQ(game.getWaveNumber(), 2u);
        }
}

TEST(Burn, SimultaneousDefeatSuppressesRewardsAndCancelsAllStatuses)
{
    for (int frames : {1, 30})
    {
        Core::Game game;
        removeWave(game);
        auto& last = game.spawnMonster({60, 53});
        last.onTakingDamage({28, Core::Damage::Normal});
        game.getMonolithe().onTakingDamage({90, Core::Damage::Normal});
        Core::Progression progress(Core::prototypeCatalog(), std::nullopt, {"basic", {}});
        progress.beginRun({});
        ignite(game, {&last});
        for (int i = 0; i < frames; ++i)
            game.onUpdate(3.f / frames);
        EXPECT_TRUE(game.isLost());
        EXPECT_FALSE(last.isAlive());
        EXPECT_FALSE(last.isBurning());
        EXPECT_FALSE(game.isWaveCleared());
        EXPECT_EQ(game.getNextWaveIn(), 0);
        EXPECT_FALSE(progress.onWaveCleared(game));
        EXPECT_FALSE(progress.runSpells().contains("basic"));
    }
}

TEST(Burn, LongFrameCarriesIntermissionAndWaveRewardAcrossSpawn)
{
    for (int frames : {1, 48})
    {
        Core::Game game;
        removeWave(game);
        auto& last = game.spawnMonster({60, 30});
        last.onTakingDamage({28, Core::Damage::Normal});
        ignite(game, {&last, &game.getMonolithe()});
        for (int i = 0; i < frames; ++i)
            game.onUpdate(6.f / frames);
        EXPECT_EQ(game.getWaveNumber(), 2u);
        EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 64);
        EXPECT_FALSE(game.getMonolithe().isBurning());
        EXPECT_EQ(game.getMonsters().front()->getPosition().y, 16);
        Core::Progression progress(Core::prototypeCatalog(), std::nullopt, {"basic", {}});
        progress.beginRun({});
        EXPECT_TRUE(progress.onWaveCleared(game));
        EXPECT_FALSE(progress.onWaveCleared(game));
    }
}

TEST(Burn, RefreshBeforeFirstPulseDelaysTransmissionAndNeverStacks)
{
    Core::Game game;
    auto& source = game.spawnMonster({60, 30});
    auto& neighbor = game.spawnMonster({60, 32});
    source.setResistance(Core::Damage::Fire, 50);
    ignite(game, {&source});
    game.onUpdate(.5f);
    ignite(game, {&source});
    game.onUpdate(.5f);
    EXPECT_FALSE(neighbor.isBurning());
    EXPECT_FLOAT_EQ(source.getLife(), 30);
    game.onUpdate(.5f);
    EXPECT_TRUE(neighbor.isBurning());
    EXPECT_FLOAT_EQ(source.getLife(), 29);
    game.onUpdate(3);
    EXPECT_FLOAT_EQ(source.getLife(), 27);
    EXPECT_FLOAT_EQ(neighbor.getLife(), 54);
}

TEST(Burn, DefeatClearsSurvivingEnemyAndIntermissionCannotResurrectMonolith)
{
    Core::Game game;
    auto& survivor = game.spawnMonster({60, 30});
    game.getMonolithe().onTakingDamage({68, Core::Damage::Normal});
    ignite(game, {&survivor, &game.getMonolithe()});
    game.onUpdate(4);
    ASSERT_TRUE(game.isLost());
    EXPECT_FLOAT_EQ(survivor.getLife(), 28);
    EXPECT_FALSE(survivor.isBurning());

    game.reset();
    removeWave(game);
    game.getMonolithe().onTakingDamage({68, Core::Damage::Normal});
    ignite(game, {&game.getMonolithe()});
    EXPECT_FLOAT_EQ(game.getNextWaveIn(), 4);
    game.onUpdate(5);
    EXPECT_TRUE(game.isLost());
    EXPECT_EQ(game.getWaveNumber(), 1u);
    EXPECT_FLOAT_EQ(game.getNextWaveIn(), 0);
}

TEST(Burn, LethalPulseAtWaveDeadlineDefeatsBeforeSpawnAcrossFrameSlicings)
{
    // The last second ends with the wave deadline and a lethal monolith pulse.
    // A split just under one float ulp of the delay must not spawn first.
    for (const bool split : {false, true})
    {
        SCOPED_TRACE(split);
        Core::Game game;
        for (const auto& monster : game.getMonsters())
            while (monster->isAlive())
            {
                game.selectMonster(monster.get());
                ASSERT_TRUE(game.castBasicSpell());
            }
        ASSERT_FLOAT_EQ(game.getNextWaveIn(), Core::Game::waveDelay);
        game.onUpdate(3.f);
        auto& monolithe = game.getMonolithe();
        ignite(game, {&monolithe});
        monolithe.onTakingDamage({monolithe.getLife() - 2.f, Core::Damage::Normal});
        ASSERT_FLOAT_EQ(monolithe.getLife(), 2.f);
        const float tail = std::ldexp(1.f, -22);
        if (split)
        {
            // Within one ulp of the deadline, this frame reaches it.
            game.onUpdate(1.f - tail);
            EXPECT_TRUE(game.isLost());
            game.onUpdate(tail);
        }
        else
            game.onUpdate(1.f);
        EXPECT_TRUE(game.isLost());
        EXPECT_EQ(game.getWaveNumber(), 1u);
        EXPECT_EQ(game.getAliveMonsterCount(), 0u);
    }
}

TEST(Burn, DecimalFramesResolveAtTheSameBoundaryAsAWholeSecond)
{
    Core::Game game;
    auto& source = game.spawnMonster({60, 53});
    source.onTakingDamage({28, Core::Damage::Normal});
    ignite(game, {&source});
    for (int i = 0; i < 100; ++i)
        game.onUpdate(.01f);
    EXPECT_FALSE(source.isAlive());
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 90);
}
