#pragma once

#include "SpellCatalog.hpp"
#include <unordered_set>

namespace Core
{
    // Knowledge data for a future grimoire. No persistence policy is imposed.
    class SpellDiscoveries
    {
        public:
            bool discoverSpell(const SpellCatalog& catalog, SpellId id);
            bool discoverRecipe(const SpellCatalog& catalog, RecipeId id);
            [[nodiscard]] bool knowsSpell(const SpellId& id) const { return m_spells.contains(id); }
            [[nodiscard]] bool knowsRecipe(const RecipeId& id) const { return m_recipes.contains(id); }
            [[nodiscard]] const auto& spells() const { return m_spells; }
            [[nodiscard]] const auto& recipes() const { return m_recipes; }

        private:
            std::unordered_set<SpellId> m_spells;
            std::unordered_set<RecipeId> m_recipes;
    };

    // Run state is deliberately independent of what has been discovered.
    // Acquisitions/rewards decide when to call grant; this type decides none.
    class RunSpellbook
    {
        public:
            bool grant(const SpellCatalog& catalog, SpellId id);
            bool revoke(const SpellId& id) { return m_available.erase(id) != 0; }
            void clear() { m_available.clear(); }
            [[nodiscard]] bool contains(const SpellId& id) const { return m_available.contains(id); }
            [[nodiscard]] const auto& spells() const { return m_available; }

        private:
            std::unordered_set<SpellId> m_available;
    };
}
