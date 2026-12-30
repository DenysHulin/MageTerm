// Water Support rules in the core Game, without the FTXUI view.
#include "Game.hpp"

#include <gtest/gtest.h>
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

    // Leaves the first wave cleared but not yet replaced, so spawned monsters are alone.
    void emptyArena(Core::Game& game)
    {
        clearWave(game);
        ASSERT_EQ(game.getAliveMonsterCount(), 0u);
    }

    std::vector<const Core::Monster*> only(const Core::Monster& monster) { return {&monster}; }
}

TEST(WaterSupport, FirstTouchRenewalAndExpiry)
{
    Core::Game game{12.f};
    emptyArena(game);
    auto& target = game.spawnMonster({60, 25});
    ASSERT_FLOAT_EQ(target.getLife(), 60.f);
    auto attempts = game.getCastAttempts();

    auto result = game.castWaterSupport(only(target));
    EXPECT_EQ(game.getCastAttempts(), ++attempts);
    EXPECT_FLOAT_EQ(target.getLife(), 50.f);
    EXPECT_TRUE(target.isSlowed());
    EXPECT_EQ(result.frozen, only(target));
    EXPECT_EQ(result.firstTouches, only(target));
    EXPECT_EQ(result.touched, 1u);

    // Renewal before expiry: two fresh seconds, no damage.
    game.onUpdate(1.5f);
    ASSERT_TRUE(target.isSlowed());
    result = game.castWaterSupport(only(target));
    EXPECT_EQ(game.getCastAttempts(), ++attempts);
    EXPECT_FLOAT_EQ(target.getLife(), 50.f);
    EXPECT_EQ(result.frozen, only(target));
    EXPECT_TRUE(result.firstTouches.empty());
    EXPECT_EQ(result.touched, 0u);
    game.onUpdate(1.9f);
    EXPECT_TRUE(target.isSlowed());
    game.onUpdate(.1f);
    EXPECT_FALSE(target.isSlowed());

    // After expiry the next touch hurts again.
    result = game.castWaterSupport(only(target));
    EXPECT_FLOAT_EQ(target.getLife(), 40.f);
    EXPECT_TRUE(target.isSlowed());
    EXPECT_EQ(result.touched, 1u);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100.f);
    EXPECT_FLOAT_EQ(game.getPlayer().getMana(), 12.f);
}

TEST(WaterSupport, ResistanceReducesTheHit)
{
    Core::Game game;
    emptyArena(game);
    auto& resistant = game.spawnMonster({60, 25});
    resistant.setResistance(Core::Damage::Water, 50.f);
    const auto result = game.castWaterSupport(only(resistant));
    EXPECT_FLOAT_EQ(resistant.getLife(), 55.f);
    EXPECT_TRUE(resistant.isSlowed());
    EXPECT_EQ(result.touched, 1u);
}

TEST(WaterSupport, LethalHitOnTheLastEnemyClearsTheWave)
{
    Core::Game game;
    emptyArena(game);
    game.onUpdate(Core::Game::waveDelay);
    ASSERT_EQ(game.getWaveNumber(), 2u);
    const auto& monsters = game.getMonsters();
    ASSERT_GE(monsters.size(), 3u);
    for (std::size_t i = 2; i < monsters.size(); ++i)
        while (monsters[i]->isAlive())
        {
            game.selectMonster(monsters[i].get());
            ASSERT_TRUE(game.castBasicSpell());
        }
    auto& dying = *monsters[0];
    auto& survivor = *monsters[1];
    dying.onTakingDamage({20.f, Core::Damage::Normal});
    ASSERT_FLOAT_EQ(dying.getLife(), 5.f);
    ASSERT_FLOAT_EQ(survivor.getLife(), 25.f);
    game.selectMonster(&dying);
    const std::vector<const Core::Monster*> both{&dying, &survivor};

    auto result = game.castWaterSupport(both);
    EXPECT_FALSE(dying.isAlive());
    EXPECT_FALSE(dying.isSlowed());
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    EXPECT_EQ(result.frozen, both);
    EXPECT_EQ(result.touched, 2u);
    EXPECT_FLOAT_EQ(survivor.getLife(), 15.f);
    EXPECT_EQ(game.getLastClearedWave(), 1u);

    // Only the survivor is frozen again; the dead candidate is ignored.
    game.onUpdate(2.f);
    ASSERT_FALSE(survivor.isSlowed());
    survivor.onTakingDamage({10.f, Core::Damage::Normal});
    ASSERT_FLOAT_EQ(survivor.getLife(), 5.f);
    result = game.castWaterSupport(both);
    EXPECT_EQ(result.frozen, only(survivor));
    EXPECT_EQ(result.touched, 1u);
    EXPECT_FALSE(survivor.isAlive());
    EXPECT_EQ(game.getAliveMonsterCount(), 0u);
    EXPECT_EQ(game.getLastClearedWave(), 2u);
    EXPECT_FLOAT_EQ(game.getNextWaveIn(), Core::Game::waveDelay);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100.f);
}

TEST(WaterSupport, DuplicatesForeignDeadAndNullCandidatesAreNeverHitTwice)
{
    Core::Game game;
    emptyArena(game);
    auto& target = game.spawnMonster({60, 25});
    auto& dead = game.spawnMonster({60, 30});
    dead.onTakingDamage({60.f, Core::Damage::Normal});
    ASSERT_FALSE(dead.isAlive());
    Core::Game other;
    const auto* foreign = other.getMonsters().front().get();
    const std::vector<const Core::Monster*> candidates{&target, nullptr, &target, foreign, &dead, &target};
    const auto attempts = game.getCastAttempts();

    const auto result = game.castWaterSupport(candidates);
    EXPECT_EQ(game.getCastAttempts(), attempts + 1);
    EXPECT_FLOAT_EQ(target.getLife(), 50.f);
    EXPECT_EQ(result.frozen, only(target));
    EXPECT_EQ(result.firstTouches, only(target));
    EXPECT_EQ(result.touched, 1u);
    EXPECT_FLOAT_EQ(foreign->getLife(), 20.f);
    EXPECT_FALSE(foreign->isSlowed());
    EXPECT_FALSE(dead.isSlowed());
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100.f);
    EXPECT_FLOAT_EQ(other.getMonolithe().getLife(), 100.f);
}

TEST(WaterSupport, EmptyGestureIsOneAttemptWithoutEffect)
{
    Core::Game game;
    const auto attempts = game.getCastAttempts();
    const auto result = game.castWaterSupport({});
    EXPECT_EQ(game.getCastAttempts(), attempts + 1);
    EXPECT_TRUE(result.frozen.empty());
    EXPECT_TRUE(result.firstTouches.empty());
    EXPECT_EQ(result.touched, 0u);
    for (const auto& monster : game.getMonsters())
    {
        EXPECT_FLOAT_EQ(monster->getLife(), 20.f);
        EXPECT_FALSE(monster->isSlowed());
    }
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100.f);
}

TEST(WaterSupport, LostGameIsProtected)
{
    Core::Game game;
    auto& target = *game.getMonsters().front();
    Core::Destructible* monolithe = &game.getMonolithe();
    ASSERT_EQ(game.castAreaSpell(Core::Spell{{100, Core::Damage::Fire}}, {&monolithe, 1}).touched, 1u);
    ASSERT_TRUE(game.isLost());
    const auto result = game.castWaterSupport(only(target));
    EXPECT_TRUE(result.frozen.empty());
    EXPECT_EQ(result.touched, 0u);
    EXPECT_FLOAT_EQ(target.getLife(), 20.f);
    EXPECT_FALSE(target.isSlowed());
}
