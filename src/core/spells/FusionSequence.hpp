#pragma once

#include "SpellCatalog.hpp"
#include <chrono>

namespace Core
{
    enum class FusionOrder { Ordered, Unordered };
    enum class FusionKind { SingleSpell, Recipe, NoRecipe, Ambiguous };

    struct FusionResolution
    {
        FusionKind kind = FusionKind::NoRecipe;
        std::vector<SpellId> components;
        std::optional<SpellId> result;
        std::optional<RecipeId> recipe;
    };

    // Framework only: reports a resolution, never casts, grants or discovers.
    // The catalog must outlive the sequence. Timeout/order are explicit choices.
    class FusionSequence
    {
        public:
            using Clock = std::chrono::steady_clock;
            using TimePoint = Clock::time_point;
            FusionSequence(const SpellCatalog& catalog, std::chrono::milliseconds inactivity,
                           FusionOrder order, std::size_t componentLimit = 32);

            // Return a previous expired sequence before retaining the new input.
            [[nodiscard]] std::optional<FusionResolution> push(SpellId id, TimePoint now = Clock::now());
            [[nodiscard]] std::optional<FusionResolution> update(TimePoint now = Clock::now());
            // Keep the inactivity timer suspended until an entire symbol has
            // finished capture/recognition, including all its pen lifts.
            [[nodiscard]] std::optional<FusionResolution> beginInput(TimePoint now = Clock::now());
            void endInput(TimePoint now = Clock::now());
            bool cancel();
            [[nodiscard]] std::span<const SpellId> pending() const { return m_components; }
            [[nodiscard]] bool isInputActive() const { return m_inputActive; }

        private:
            [[nodiscard]] FusionResolution resolve();
            const SpellCatalog& m_catalog;
            std::chrono::milliseconds m_inactivity;
            FusionOrder m_order;
            std::size_t m_limit;
            std::vector<SpellId> m_components;
            std::optional<TimePoint> m_deadline;
            bool m_inputActive = false;
    };
}
