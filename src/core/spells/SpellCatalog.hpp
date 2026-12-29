#pragma once

#include "../../input/LeftGestureInput.hpp"
#include "Spell.hpp"
#include <chrono>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Core
{
    using SymbolId = std::string;
    using SpellId = std::string;
    using RecipeId = std::string;

    struct SymbolDefinition
    {
        SymbolId id;
        std::string label;
        std::vector<Input::Drawing> examples;
    };

    struct CircleDamageEffect
    {
        Damage damage;
        float manaCost = 0.f;
        bool ignites = false;

        [[nodiscard]] Spell makeSpell(std::chrono::duration<float> drawingDuration) const
        {
            return Spell{impact(drawingDuration), manaCost, ignites};
        }

        static constexpr float damagePerSecond = 5.f;
        [[nodiscard]] Damage impact(std::chrono::duration<float> drawingDuration) const
        {
            return {damage.amount + damagePerSecond * drawingDuration.count(), damage.type};
        }
    };

    struct SpellDefinition
    {
        SpellId id;
        std::string label;
        std::optional<SymbolId> symbol; // Empty for button-based spells.
        std::optional<CircleDamageEffect> circleDamage;
    };

    struct RecipeDefinition
    {
        RecipeId id;
        // Preserve order and repetitions as authored. Matching policy is not
        // imposed here: the fusion input protocol is still a design decision.
        std::vector<SpellId> components;
        SpellId result;
    };

    struct CatalogData
    {
        std::vector<SymbolDefinition> symbols;
        std::vector<SpellDefinition> spells;
        std::vector<RecipeDefinition> recipes;
    };

    [[nodiscard]] std::vector<std::string> validateCatalog(const CatalogData& data);

    // Definitions only: neither discovery nor run availability gate validation.
    // Immutable after construction; invalid definitions throw invalid_argument.
    class SpellCatalog
    {
        public:
            explicit SpellCatalog(CatalogData data);
            [[nodiscard]] const SymbolDefinition* findSymbol(std::string_view id) const;
            [[nodiscard]] const SpellDefinition* findSpell(std::string_view id) const;
            [[nodiscard]] const RecipeDefinition* findRecipe(std::string_view id) const;
            [[nodiscard]] std::span<const SymbolDefinition> symbols() const { return m_data.symbols; }
            [[nodiscard]] std::span<const SpellDefinition> spells() const { return m_data.spells; }
            [[nodiscard]] std::span<const RecipeDefinition> recipes() const { return m_data.recipes; }
            void registerSymbols(Input::LeftGestureInput& input) const;

        private:
            CatalogData m_data;
    };

    // Prototype metadata, diagnostic gestures and the fire-circle effect.
    [[nodiscard]] const SpellCatalog& prototypeCatalog();
}
