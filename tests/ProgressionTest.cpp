#include "Game.hpp"
#include "progression/Progression.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <unordered_set>
#include <cstdlib>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

namespace
{
    Core::CatalogData definitions()
    {
        return {{}, {{"a", "A", std::nullopt}, {"b", "B", std::nullopt},
                      {"ab", "AB", std::nullopt}}, {{"a_b", {"a", "b"}, "ab"}}};
    }

    class ProgressionTest : public testing::Test
    {
        protected:
            Core::SpellCatalog catalog{definitions()};
            std::filesystem::path directory;
            std::filesystem::path file;
            void SetUp() override
            {
                char pattern[] = "/tmp/mageterm-progress-XXXXXX";
                const auto* path = mkdtemp(pattern);
                ASSERT_NE(path, nullptr);
                directory = path;
                file = directory / "progression.save";
            }
            void TearDown() override
            {
                std::error_code ignored;
                if (!directory.empty()) std::filesystem::remove_all(directory, ignored);
            }
            void write(const std::string& text)
            {
                std::ofstream output(file, std::ios::binary);
                output << text;
            }
            std::string read() const
            {
                std::ifstream input(file, std::ios::binary);
                return {std::istreambuf_iterator<char>(input), {}};
            }
            Core::SpellDiscoveries knownA() const
            {
                Core::SpellDiscoveries result;
                result.discoverSpell(catalog, "a");
                return result;
            }
    };
}

TEST_F(ProgressionTest, MissingSaveStartsEmptyWithoutCreatingFiles)
{
    const auto nested = directory / "not-created" / "progression.save";
    Core::ProgressionStore store(nested, catalog);
    const auto loaded = store.load();
    EXPECT_EQ(loaded.status, Core::StoreStatus::Missing);
    EXPECT_TRUE(loaded.discoveries.spells().empty());
    EXPECT_FALSE(std::filesystem::exists(nested.parent_path()));
}

TEST_F(ProgressionTest, RoundTripKeepsSpellAndRecipeKnowledgeInStableOrder)
{
    Core::SpellDiscoveries known;
    known.discoverSpell(catalog, "b");
    known.discoverSpell(catalog, "a");
    known.discoverRecipe(catalog, "a_b");
    Core::ProgressionStore store(file, catalog);
    ASSERT_EQ(store.load().status, Core::StoreStatus::Missing);
    ASSERT_EQ(store.save(known).status, Core::StoreStatus::Saved);
    const auto text = read();
    EXPECT_LT(text.find("\"a\""), text.find("\"b\""));
    Core::ProgressionStore second(file, catalog);
    auto loaded = second.load();
    ASSERT_EQ(loaded.status, Core::StoreStatus::Loaded);
    EXPECT_TRUE(loaded.discoveries.knowsSpell("a"));
    EXPECT_TRUE(loaded.discoveries.knowsSpell("b"));
    EXPECT_TRUE(loaded.discoveries.knowsRecipe("a_b"));
    EXPECT_EQ(store.save(known).status, Core::StoreStatus::Saved);
    EXPECT_EQ(read(), text);
}

TEST_F(ProgressionTest, InvalidOrTruncatedFilesAreNeverOverwritten)
{
    for (const std::string text : {"", "broken", "MAGETERM_PROGRESS 1\nSPELLS 2\n\"a\"\n",
         "MAGETERM_PROGRESS 1\nSPELLS 2\n\"a\"\n\"a\"\nRECIPES 0\nEND\n",
         "MAGETERM_PROGRESS 1\nSPELLS 0\nRECIPES 0\nEND\nEXTRA",
         "MAGETERM_PROGRESS 1\nSPELLS 999999999\n"})
    {
        write(text);
        Core::ProgressionStore store(file, catalog);
        EXPECT_EQ(store.load().status, Core::StoreStatus::Invalid);
        EXPECT_EQ(store.save(knownA()).status, Core::StoreStatus::Protected);
        EXPECT_EQ(read(), text);
    }
}

TEST_F(ProgressionTest, FutureVersionIsProtected)
{
    const std::string text = "MAGETERM_PROGRESS 99\nNEW_DATA\n";
    write(text);
    Core::ProgressionStore store(file, catalog);
    EXPECT_EQ(store.load().status, Core::StoreStatus::UnsupportedVersion);
    EXPECT_EQ(store.save(knownA()).status, Core::StoreStatus::Protected);
    EXPECT_EQ(read(), text);
}

TEST_F(ProgressionTest, UnknownCatalogEntriesAreProtectedWithoutPartialLoad)
{
    for (const std::string text : {
        "MAGETERM_PROGRESS 1\nSPELLS 2\n\"a\"\n\"unknown\"\nRECIPES 0\nEND\n",
        "MAGETERM_PROGRESS 1\nSPELLS 1\n\"a\"\nRECIPES 1\n\"unknown\"\nEND\n"})
    {
        write(text);
        Core::ProgressionStore store(file, catalog);
        const auto loaded = store.load();
        EXPECT_EQ(loaded.status, Core::StoreStatus::CatalogMismatch);
        EXPECT_TRUE(loaded.discoveries.spells().empty());
        EXPECT_EQ(store.save(knownA()).status, Core::StoreStatus::Protected);
        EXPECT_EQ(read(), text);
    }
}

TEST_F(ProgressionTest, StoreRequiresLoadBeforeSave)
{
    Core::ProgressionStore store(file, catalog);
    EXPECT_EQ(store.save(knownA()).status, Core::StoreStatus::Protected);
    EXPECT_FALSE(std::filesystem::exists(file));
}

TEST_F(ProgressionTest, TwoWritersCannotSilentlyOverwriteEachOther)
{
    Core::ProgressionStore first(file, catalog), second(file, catalog);
    ASSERT_EQ(first.load().status, Core::StoreStatus::Missing);
    ASSERT_EQ(first.save(knownA()).status, Core::StoreStatus::Saved);
    ASSERT_EQ(second.load().status, Core::StoreStatus::Loaded);
    auto more = knownA();
    more.discoverSpell(catalog, "b");
    ASSERT_EQ(first.save(more).status, Core::StoreStatus::Saved);
    const auto latest = read();
    EXPECT_EQ(second.save(knownA()).status, Core::StoreStatus::Conflict);
    EXPECT_EQ(read(), latest);
}

TEST_F(ProgressionTest, FileCreatedAfterMissingLoadIsNotOverwritten)
{
    Core::ProgressionStore store(file, catalog);
    ASSERT_EQ(store.load().status, Core::StoreStatus::Missing);
    write("MAGETERM_PROGRESS 50\n");
    EXPECT_EQ(store.save(knownA()).status, Core::StoreStatus::Conflict);
    EXPECT_EQ(read(), "MAGETERM_PROGRESS 50\n");
}

TEST_F(ProgressionTest, IncompleteTemporaryFileDoesNotReplaceValidSave)
{
    Core::ProgressionStore store(file, catalog);
    ASSERT_EQ(store.load().status, Core::StoreStatus::Missing);
    ASSERT_EQ(store.save(knownA()).status, Core::StoreStatus::Saved);
    const auto orphan = file.string() + ".tmp.abandoned";
    { std::ofstream output(orphan); output << "partial"; }
    Core::ProgressionStore reloaded(file, catalog);
    EXPECT_TRUE(reloaded.load().discoveries.knowsSpell("a"));
    EXPECT_EQ(reloaded.save(knownA()).status, Core::StoreStatus::Saved);
    EXPECT_TRUE(std::filesystem::exists(orphan));
}

TEST_F(ProgressionTest, LockedSaveReportsBusyAndCanBeRetried)
{
    Core::ProgressionStore store(file, catalog);
    ASSERT_EQ(store.load().status, Core::StoreStatus::Missing);
    const int fd = open((file.string() + ".lock").c_str(), O_CREAT | O_RDWR, 0600);
    ASSERT_GE(fd, 0);
    ASSERT_EQ(flock(fd, LOCK_EX | LOCK_NB), 0);
    EXPECT_EQ(store.save(knownA()).status, Core::StoreStatus::Busy);
    EXPECT_FALSE(std::filesystem::exists(file));
    close(fd);
    EXPECT_EQ(store.save(knownA()).status, Core::StoreStatus::Saved);
}

TEST_F(ProgressionTest, InvalidParentAndSymlinkAreNotModified)
{
    write("parent-is-a-file");
    Core::ProgressionStore blocked(file / "child.save", catalog);
    EXPECT_EQ(blocked.load().status, Core::StoreStatus::IoError);
    EXPECT_EQ(blocked.save(knownA()).status, Core::StoreStatus::Protected);
    EXPECT_EQ(read(), "parent-is-a-file");
    const auto link = directory / "link.save";
    std::filesystem::create_symlink(file, link);
    Core::ProgressionStore linked(link, catalog);
    EXPECT_EQ(linked.load().status, Core::StoreStatus::IoError);
    EXPECT_EQ(linked.save(knownA()).status, Core::StoreStatus::Protected);
    EXPECT_EQ(read(), "parent-is-a-file");
}

TEST_F(ProgressionTest, NewRunsResetAvailabilityButKeepDiscoveriesAcrossProcesses)
{
    const std::vector<Core::SpellId> initial{"a"};
    {
        Core::Progression progression(catalog, file);
        progression.beginRun(initial);
        EXPECT_TRUE(progression.discoveries().knowsSpell("a"));
        EXPECT_TRUE(progression.grantSpell("b"));
        EXPECT_FALSE(progression.grantSpell("b"));
        EXPECT_FALSE(progression.hasUnsavedChanges());
    }
    Core::Progression second(catalog, file);
    EXPECT_TRUE(second.discoveries().knowsSpell("b"));
    EXPECT_TRUE(second.runSpells().spells().empty());
    second.beginRun(initial);
    EXPECT_TRUE(second.discoveries().knowsSpell("b"));
    EXPECT_FALSE(second.runSpells().contains("b"));
    EXPECT_TRUE(second.runSpells().contains("a"));
}

TEST_F(ProgressionTest, RecipeKnowledgePersistsWithoutGrantingResultSpell)
{
    Core::Progression progression(catalog, file);
    EXPECT_TRUE(progression.discoverRecipe("a_b"));
    EXPECT_FALSE(progression.discoverRecipe("a_b"));
    EXPECT_FALSE(progression.runSpells().contains("ab"));
    Core::Progression loaded(catalog, file);
    EXPECT_TRUE(loaded.discoveries().knowsRecipe("a_b"));
    EXPECT_FALSE(loaded.discoveries().knowsSpell("ab"));
}

TEST_F(ProgressionTest, InvalidSaveAllowsSessionKnowledgeButRemainsProtected)
{
    write("MAGETERM_PROGRESS 90\nFUTURE\n");
    const auto original = read();
    Core::Progression progression(catalog, file);
    progression.beginRun(std::vector<Core::SpellId>{"a"});
    EXPECT_TRUE(progression.runSpells().contains("a"));
    EXPECT_TRUE(progression.discoveries().knowsSpell("a"));
    EXPECT_TRUE(progression.hasUnsavedChanges());
    EXPECT_EQ(progression.loadStatus(), Core::StoreStatus::UnsupportedVersion);
    EXPECT_EQ(progression.lastSaveStatus(), Core::StoreStatus::Protected);
    EXPECT_EQ(read(), original);
}

TEST_F(ProgressionTest, UnknownGrantsCannotModifyRunOrFile)
{
    Core::Progression progression(catalog, file);
    progression.beginRun(std::vector<Core::SpellId>{"a"});
    const auto original = read();
    EXPECT_THROW(progression.grantSpell("missing"), std::invalid_argument);
    EXPECT_THROW(progression.beginRun(std::vector<Core::SpellId>{"b", "missing"}), std::invalid_argument);
    EXPECT_TRUE(progression.runSpells().contains("a"));
    EXPECT_FALSE(progression.runSpells().contains("b"));
    EXPECT_EQ(read(), original);
}

static void clearFirstWave(Core::Game& game)
{
    for (const auto& monster : game.getMonsters())
    {
        game.selectMonster(monster.get());
        ASSERT_TRUE(game.castBasicSpell());
    }
    ASSERT_TRUE(game.isWaveCleared());
}

TEST_F(ProgressionTest, UnknownRewardsLeaveRunAndSaveUntouched)
{
    Core::Game game;
    ASSERT_NO_FATAL_FAILURE(clearFirstWave(game));
    for (bool wave : {true, false})
    {
        Core::SpellRewards rewards;
        if (wave)
            rewards.firstWave = "missing";
        else
            rewards.bosses.emplace("boss", "missing");
        std::filesystem::remove(file);
        Core::Progression progress(catalog, file, rewards);
        EXPECT_TRUE(progress.rejectedRewards().contains("missing"));
        EXPECT_FALSE(std::filesystem::exists(file));
        progress.beginRun({});
        const auto before = read();
        auto claim = [&] {
            return wave ? progress.onWaveCleared(game) : progress.onBossDefeated(game, "boss");
        };
        EXPECT_FALSE(claim());
        EXPECT_FALSE(std::filesystem::exists(file));
        EXPECT_TRUE(progress.runSpells().spells().empty());
        EXPECT_TRUE(progress.discoveries().spells().empty());
        EXPECT_FALSE(progress.hasUnsavedChanges());
        EXPECT_EQ(read(), before);
        progress.configureRewards({"a", {{"boss", "a"}}});
        EXPECT_TRUE(progress.rejectedRewards().empty());
        EXPECT_TRUE(claim());
        EXPECT_TRUE(progress.runSpells().contains("a"));
        const auto saved = read();
        EXPECT_FALSE(claim());
        progress.configureRewards({"b", {{"boss", "b"}}});
        EXPECT_FALSE(claim());
        EXPECT_FALSE(progress.discoveries().knowsSpell("b"));
        EXPECT_EQ(read(), saved);
    }
}

TEST_F(ProgressionTest, MixedRewardsKeepClaimsIndependentInEitherOrder)
{
    Core::Game game;
    ASSERT_NO_FATAL_FAILURE(clearFirstWave(game));
    using Spells = std::unordered_set<Core::SpellId>;
    struct Pair { std::string valid, other; };
    // An empty encounter denotes the first wave.
    for (const auto& pair : {Pair{"boss", ""}, Pair{"", "boss"}, Pair{"first", "boss"}})
    for (bool invalidFirst : {true, false})
    {
        SCOPED_TRACE(testing::Message() << "valid=" << pair.valid << ", other=" << pair.other
                                        << ", invalidFirst=" << invalidFirst);
        std::filesystem::remove(file);
        Core::Progression progress(catalog, file);
        auto configure = [&](const char* valid, const char* other) {
            Core::SpellRewards rewards;
            auto set = [&](const std::string& encounter, const char* spell) {
                if (encounter.empty())
                    rewards.firstWave = spell;
                else
                    rewards.bosses.emplace(encounter, spell);
            };
            set(pair.valid, valid);
            set(pair.other, other);
            progress.configureRewards(rewards);
        };
        ASSERT_NO_THROW(configure("a", "missing"));
        EXPECT_EQ(progress.rejectedRewards(), Spells{"missing"});
        progress.beginRun({});
        auto claim = [&](const std::string& encounter) {
            return encounter.empty() ? progress.onWaveCleared(game)
                                     : progress.onBossDefeated(game, encounter);
        };
        auto check = [&](const Spells& expected) {
            EXPECT_EQ(progress.runSpells().spells(), expected);
            EXPECT_EQ(progress.discoveries().spells(), expected);
            EXPECT_TRUE(progress.discoveries().recipes().empty());
            EXPECT_FALSE(progress.hasUnsavedChanges());
            EXPECT_EQ(std::filesystem::exists(file), !expected.empty());
            Core::Progression reloaded(catalog, file);
            EXPECT_EQ(reloaded.discoveries().spells(), expected);
            EXPECT_TRUE(reloaded.discoveries().recipes().empty());
        };
        auto reject = [&] {
            const auto before = read();
            EXPECT_FALSE(claim(pair.other));
            EXPECT_EQ(read(), before);
        };
        if (invalidFirst)
        {
            ASSERT_NO_THROW(reject());
            check({});
        }
        EXPECT_TRUE(claim(pair.valid));
        check({"a"});
        ASSERT_NO_THROW(reject());
        check({"a"});

        // A different spell exposes a rearmed milestone even if grants deduplicate.
        configure("ab", "b");
        EXPECT_TRUE(progress.rejectedRewards().empty());
        EXPECT_FALSE(claim(pair.valid));
        EXPECT_TRUE(claim(pair.other));
        check({"a", "b"});
        const auto saved = read();
        EXPECT_FALSE(claim(pair.other));
        configure("ab", "ab");
        EXPECT_FALSE(claim(pair.other));
        EXPECT_FALSE(claim(pair.valid));
        check({"a", "b"});
        EXPECT_EQ(read(), saved);
    }
}

TEST_F(ProgressionTest, FirstWaveRewardDependsOnSurvivalAtClearEvenWhenDefeatEndsTheFrame)
{
    const auto& prototype = Core::prototypeCatalog();
    const auto& fire = *prototype.findSpell("fire.circle")->circleDamage;
    for (int frames : {1, 2, 20})
    for (int life : {34, 32})
    {
        SCOPED_TRACE(testing::Message() << "frames=" << frames << ", monolith=" << life);
        std::filesystem::remove(file);
        Core::Progression progress(prototype, file, {"basic", {}});
        progress.beginRun({});
        Core::Game game;
        for (const auto& enemy : game.getMonsters())
            enemy->onTakingDamage({100, Core::Damage::Normal});
        auto& last = game.spawnMonster({60, 30});
        last.onTakingDamage({28, Core::Damage::Normal});
        auto& monolith = game.getMonolithe();
        monolith.onTakingDamage({100.f - life, Core::Damage::Normal});
        Core::Destructible* targets[]{&last, &monolith};
        ASSERT_EQ(game.castAreaSpell(fire.makeSpell({}), targets), 2u);
        const bool earned = life == 34;
        for (int frame = 1; frame <= frames; ++frame)
        {
            game.onUpdate(2.f / frames);
            const bool cleared = 2 * frame >= frames;
            EXPECT_EQ(last.isAlive(), !cleared);
            EXPECT_EQ(game.isLost(), earned ? frame == frames : cleared);
            EXPECT_EQ(progress.onWaveCleared(game), earned && frame == (frames + 1) / 2);
            EXPECT_FALSE(progress.onWaveCleared(game));
            EXPECT_EQ(game.getLastClearedWave(), earned && cleared ? 1u : 0u);
            EXPECT_EQ(progress.runSpells().contains("basic"), earned && cleared);
            EXPECT_EQ(progress.discoveries().knowsSpell("basic"), earned && cleared);
        }
        EXPECT_TRUE(game.isLost());
        EXPECT_FALSE(game.isWaveCleared());
        EXPECT_EQ(progress.runSpells().contains("basic"), earned);
        Core::Progression reloaded(prototype, file);
        EXPECT_EQ(reloaded.discoveries().knowsSpell("basic"), earned);
        EXPECT_EQ(std::filesystem::exists(file), earned);

        game.reset();
        progress.beginRun({});
        EXPECT_FALSE(progress.onWaveCleared(game));
        EXPECT_FALSE(progress.runSpells().contains("basic"));
        EXPECT_EQ(progress.discoveries().knowsSpell("basic"), earned);
        ASSERT_NO_FATAL_FAILURE(clearFirstWave(game));
        EXPECT_TRUE(progress.onWaveCleared(game));
        EXPECT_FALSE(progress.onWaveCleared(game));
    }
}

TEST_F(ProgressionTest, BossRewardSurvivesLateDeliveryWithoutClearingWave)
{
    const auto& prototype = Core::prototypeCatalog();
    const auto& fire = *prototype.findSpell("fire.circle")->circleDamage;
    for (int frames : {1, 2, 20})
    for (int life : {34, 32})
    {
        SCOPED_TRACE(testing::Message() << "frames=" << frames << ", monolith=" << life);
        std::filesystem::remove(file);
        Core::Progression progress(prototype, file, {std::nullopt, {{"boss", "basic"}}});
        progress.beginRun({});
        Core::Game game;
        auto& boss = game.spawnMonster({60, 30}, "boss");
        EXPECT_FALSE(progress.onBossDefeated(game, "boss"));
        boss.onTakingDamage({28, Core::Damage::Normal});
        auto& monolith = game.getMonolithe();
        monolith.onTakingDamage({100.f - life, Core::Damage::Normal});
        Core::Destructible* targets[]{&boss, &monolith};
        ASSERT_EQ(game.castAreaSpell(fire.makeSpell({}), targets), 2u);
        for (int frame = 1; frame <= frames; ++frame)
        {
            game.onUpdate(2.f / frames);
            EXPECT_EQ(boss.isAlive(), 2 * frame < frames);
            EXPECT_EQ(game.hasDefeatedBoss("boss"), life == 34 && 2 * frame >= frames);
            EXPECT_EQ(game.isLost(), life == 34 ? frame == frames : 2 * frame >= frames);
        }
        ASSERT_TRUE(game.isLost());
        ASSERT_EQ(game.getLastClearedWave(), 0u);
        const bool earned = life == 34;
        EXPECT_EQ(progress.onBossDefeated(game, "boss"), earned);
        EXPECT_FALSE(progress.onBossDefeated(game, "boss"));
        EXPECT_EQ(progress.runSpells().contains("basic"), earned);
        EXPECT_EQ(progress.discoveries().knowsSpell("basic"), earned);
        Core::Progression reloaded(prototype, file);
        EXPECT_EQ(reloaded.discoveries().knowsSpell("basic"), earned);
        EXPECT_EQ(std::filesystem::exists(file), earned);
        game.reset();
        EXPECT_FALSE(game.tracksBoss("boss"));
    }
}

TEST_F(ProgressionTest, WaterIsRediscoveredOnlyOnceButMustBeEarnedEachRun)
{
    const auto& prototype = Core::prototypeCatalog();
    for (bool known : {false, true})
    {
        Core::Game game;
        Core::Progression progress(prototype, file, {"water.triangle", {}});
        progress.beginRun(std::vector<Core::SpellId>{"basic", "fire.circle"});
        EXPECT_EQ(progress.discoveries().knowsSpell("water.triangle"), known);
        EXPECT_FALSE(progress.onWaveCleared(game));
        EXPECT_FALSE(progress.runSpells().contains("water.triangle"));
        ASSERT_NO_FATAL_FAILURE(clearFirstWave(game));
        EXPECT_TRUE(progress.onWaveCleared(game));
        EXPECT_FALSE(progress.onWaveCleared(game));
        EXPECT_TRUE(progress.runSpells().contains("water.triangle"));
        EXPECT_EQ(progress.discoveries().spells().size(), 3u);
        game.reset();
        progress.beginRun({});
        EXPECT_FALSE(progress.runSpells().contains("water.triangle"));
        EXPECT_TRUE(progress.discoveries().knowsSpell("water.triangle"));
    }
}
