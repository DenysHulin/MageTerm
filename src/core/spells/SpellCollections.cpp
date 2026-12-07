#include "SpellCollections.hpp"

#include <stdexcept>
#include <utility>

namespace Core
{
    bool SpellDiscoveries::discoverSpell(const SpellCatalog& catalog, SpellId id)
    {
        if (!catalog.findSpell(id))
            throw std::invalid_argument("Cannot discover unknown spell '" + id + "'");
        return m_spells.insert(std::move(id)).second;
    }

    bool SpellDiscoveries::discoverRecipe(const SpellCatalog& catalog, RecipeId id)
    {
        if (!catalog.findRecipe(id))
            throw std::invalid_argument("Cannot discover unknown recipe '" + id + "'");
        return m_recipes.insert(std::move(id)).second;
    }

    bool RunSpellbook::grant(const SpellCatalog& catalog, SpellId id)
    {
        if (!catalog.findSpell(id))
            throw std::invalid_argument("Cannot grant unknown spell '" + id + "'");
        return m_available.insert(std::move(id)).second;
    }
}
