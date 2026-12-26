#include "SpellCatalog.hpp"
#include "../../input/CircleArea.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace Core
{
    namespace
    {
        template<class Definition>
        std::unordered_set<std::string> validateIds(const std::vector<Definition>& definitions,
            std::string_view kind, std::vector<std::string>& errors)
        {
            std::unordered_set<std::string> ids;
            for (const auto& definition : definitions)
            {
                const auto& id = definition.id;
                if (id.empty() || std::any_of(id.begin(), id.end(),
                        [](unsigned char ch) { return std::isspace(ch); }))
                    errors.push_back(std::string(kind) + " id must be nonempty and contain no whitespace: '" + id + "'");
                if (!ids.insert(id).second)
                    errors.push_back("Duplicate " + std::string(kind) + " id: '" + id + "'");
            }
            return ids;
        }

        template<class Definition>
        const Definition* find(const std::vector<Definition>& definitions, std::string_view id)
        {
            const auto it = std::find_if(definitions.begin(), definitions.end(),
                [id](const auto& definition) { return definition.id == id; });
            return it == definitions.end() ? nullptr : &*it;
        }
    }

    std::vector<std::string> validateCatalog(const CatalogData& data)
    {
        std::vector<std::string> errors;
        const auto symbols = validateIds(data.symbols, "symbol", errors);
        const auto spells = validateIds(data.spells, "spell", errors);
        validateIds(data.recipes, "recipe", errors);
        Input::SymbolInputHelper geometry;
        for (const auto& symbol : data.symbols)
        {
            if (symbol.label.empty())
                errors.push_back("Missing label for symbol '" + symbol.id + "'");
            if (symbol.examples.empty())
                errors.push_back("Missing examples for symbol '" + symbol.id + "'");
            for (const auto& example : symbol.examples)
            {
                try { geometry.addSymbol(symbol.id, example); }
                catch (const std::invalid_argument& error)
                {
                    errors.push_back("Invalid geometry for symbol '" + symbol.id + "': " + error.what());
                }
            }
        }
        std::unordered_set<SymbolId> damageBindings;
        for (const auto& spell : data.spells)
        {
            if (spell.label.empty())
                errors.push_back("Missing label for spell '" + spell.id + "'");
            if (spell.symbol && !symbols.contains(*spell.symbol))
                errors.push_back("Unknown symbol '" + *spell.symbol + "' in spell '" + spell.id + "'");
            if (spell.circleDamage)
            {
                const auto& effect = *spell.circleDamage;
                if (!std::isfinite(effect.damage.amount) || effect.damage.amount <= 0.f ||
                    (effect.ignites && effect.damage.type != Damage::Fire) ||
                    !std::isfinite(effect.manaCost) || effect.manaCost < 0.f ||
                    effect.damage.type < Damage::Normal || effect.damage.type > Damage::Ground)
                    errors.push_back("Invalid circle damage effect in spell '" + spell.id + "'");
                if (!spell.symbol)
                    errors.push_back("Circle spell '" + spell.id + "' needs a symbol");
                else if (!damageBindings.insert(*spell.symbol).second)
                    errors.push_back("Ambiguous circle damage binding for symbol '" + *spell.symbol + "'");
                else if (const auto* definition = find(data.symbols, *spell.symbol))
                    for (const auto& example : definition->examples)
                        if (!Input::CircleArea::fromDrawing(example))
                            errors.push_back("Circle symbol '" + *spell.symbol + "' needs two nonzero axes");
            }
        }
        for (const auto& recipe : data.recipes)
        {
            if (recipe.components.size() < 2)
                errors.push_back("Recipe '" + recipe.id + "' needs at least two components");
            for (const auto& component : recipe.components)
                if (!spells.contains(component))
                    errors.push_back("Unknown component '" + component + "' in recipe '" + recipe.id + "'");
            if (!spells.contains(recipe.result))
                errors.push_back("Unknown result '" + recipe.result + "' in recipe '" + recipe.id + "'");
        }
        return errors;
    }

    SpellCatalog::SpellCatalog(CatalogData data) : m_data(std::move(data))
    {
        const auto errors = validateCatalog(m_data);
        if (!errors.empty())
        {
            std::string message = "Invalid spell catalog:";
            for (const auto& error : errors)
                message += "\n- " + error;
            throw std::invalid_argument(message);
        }
    }

    const SymbolDefinition* SpellCatalog::findSymbol(std::string_view id) const { return find(m_data.symbols, id); }
    const SpellDefinition* SpellCatalog::findSpell(std::string_view id) const { return find(m_data.spells, id); }
    const RecipeDefinition* SpellCatalog::findRecipe(std::string_view id) const { return find(m_data.recipes, id); }

    void SpellCatalog::registerSymbols(Input::LeftGestureInput& input) const
    {
        for (const auto& symbol : m_data.symbols)
            for (const auto& example : symbol.examples)
                input.addSymbol(symbol.id, example);
    }

    const SpellCatalog& prototypeCatalog()
    {
        static const Input::Drawing circle = []
        {
            Input::Stroke stroke;
            for (int i = 0; i <= 64; ++i)
            {
                const float angle = 2.f * std::numbers::pi_v<float> * i / 64.f;
                stroke.push_back({10.f * std::cos(angle), 10.f * std::sin(angle)});
            }
            return Input::Drawing{std::move(stroke)};
        }();
        static const SpellCatalog catalog{CatalogData{
            {
                {"trait", "trait", {{{{0, 0}, {10, 0}}}}},
                {"croix", "croix", {{{{0, 5}, {10, 5}}, {{5, 0}, {5, 10}}}}},
                {"cercle", "cercle", {circle}},
                {"triangle", "triangle ferme", {{{{5, 0}, {10, 10}, {0, 10}, {5, 0}}}}}
            },
            {{"basic", "Sort de base", std::nullopt, std::nullopt},
             {"fire.circle", "Cercle de feu", "cercle", CircleDamageEffect{{30.f, Damage::Fire}, 0.f, true}},
             {"water.triangle", "Soutien Eau", "triangle", std::nullopt}},
            {}
        }};
        return catalog;
    }
}
