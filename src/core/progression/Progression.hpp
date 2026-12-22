#pragma once

#include "ProgressionStore.hpp"

namespace Core
{
    class Progression
    {
        public:
            explicit Progression(const SpellCatalog& catalog,
                                 std::optional<std::filesystem::path> path = std::nullopt);
            void beginRun(std::span<const SpellId> available);
            bool grantSpell(SpellId id);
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
            bool m_dirty = false;
            StoreStatus m_loadStatus = StoreStatus::Missing;
            StoreStatus m_saveStatus = StoreStatus::Missing;
    };
}
