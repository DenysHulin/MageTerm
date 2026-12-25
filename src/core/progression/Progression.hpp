#pragma once

#include "ProgressionStore.hpp"

#include <unordered_map>
#include <unordered_set>

namespace Core
{
    class Game;

    struct SpellRewards
    {
        std::optional<SpellId> firstWave;
        std::unordered_map<std::string, SpellId> bosses;
    };

    class Progression
    {
        public:
            explicit Progression(const SpellCatalog& catalog,
                                 std::optional<std::filesystem::path> path = std::nullopt,
                                 SpellRewards rewards = {});
            // Replacing reward definitions never resets already claimed milestones.
            void configureRewards(SpellRewards rewards);
            [[nodiscard]] const auto& rejectedRewards() const { return m_rejectedRewards; }
            void beginRun(std::span<const SpellId> available);
            bool grantSpell(SpellId id);
            bool onWaveCleared(const Game& game);
            // Report a unique encounter after resolving all simultaneous damage.
            bool onBossDefeated(const Game& game, const std::string& encounter);
            bool discoverRecipe(RecipeId id);
            [[nodiscard]] bool flush();
            [[nodiscard]] const SpellDiscoveries& discoveries() const { return m_discoveries; }
            [[nodiscard]] const RunSpellbook& runSpells() const { return m_run; }
            [[nodiscard]] bool hasUnsavedChanges() const { return m_dirty; }
            [[nodiscard]] bool isPersistent() const { return m_store.has_value(); }
            [[nodiscard]] StoreStatus loadStatus() const { return m_loadStatus; }
            [[nodiscard]] StoreStatus lastSaveStatus() const { return m_saveStatus; }

        private:
            const SpellCatalog& m_catalog;
            std::optional<ProgressionStore> m_store;
            SpellDiscoveries m_discoveries;
            RunSpellbook m_run;
            SpellRewards m_rewards;
            std::unordered_set<SpellId> m_rejectedRewards;
            bool m_firstWaveClaimed = false;
            std::unordered_set<std::string> m_claimedBosses;
            bool m_dirty = false;
            StoreStatus m_loadStatus = StoreStatus::Missing;
            StoreStatus m_saveStatus = StoreStatus::Missing;
    };
}
