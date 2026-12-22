#include "FusionSequence.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace Core
{
    FusionSequence::FusionSequence(const SpellCatalog& catalog, std::chrono::milliseconds inactivity,
                                   FusionOrder order, std::size_t componentLimit)
        : m_catalog(catalog), m_inactivity(inactivity), m_order(order), m_limit(componentLimit)
    {
        if (inactivity.count() <= 0 || componentLimit == 0 ||
            (order != FusionOrder::Ordered && order != FusionOrder::Unordered))
            throw std::invalid_argument("Invalid fusion sequence configuration");
    }

    std::optional<FusionResolution> FusionSequence::push(SpellId id, TimePoint now)
    {
        if (!m_catalog.findSpell(id))
            throw std::invalid_argument("Unknown fusion component '" + id + "'");
        auto previous = update(now);
        if (m_components.size() >= m_limit)
            throw std::length_error("Fusion sequence component limit exceeded");
        m_components.push_back(std::move(id));
        m_deadline = now + m_inactivity;
        return previous;
    }

    std::optional<FusionResolution> FusionSequence::beginInput(TimePoint now)
    {
        auto previous = update(now);
        m_inputActive = true;
        return previous;
    }

    void FusionSequence::endInput(TimePoint now)
    {
        if (!m_inputActive)
            return;
        m_inputActive = false;
        if (!m_components.empty())
            m_deadline = now + m_inactivity;
    }

    std::optional<FusionResolution> FusionSequence::update(TimePoint now)
    {
        if (m_inputActive || !m_deadline || now < *m_deadline)
            return std::nullopt;
        m_deadline.reset();
        return resolve();
    }

    FusionResolution FusionSequence::resolve()
    {
        FusionResolution resolution;
        resolution.components = std::move(m_components);
        m_components.clear();
        if (resolution.components.size() == 1)
        {
            resolution.kind = FusionKind::SingleSpell;
            resolution.result = resolution.components.front();
            return resolution;
        }
        auto wanted = resolution.components;
        if (m_order == FusionOrder::Unordered)
            std::sort(wanted.begin(), wanted.end());
        const RecipeDefinition* match = nullptr;
        for (const auto& recipe : m_catalog.recipes())
        {
            auto components = recipe.components;
            if (m_order == FusionOrder::Unordered)
                std::sort(components.begin(), components.end());
            if (components != wanted)
                continue;
            if (match)
            {
                resolution.kind = FusionKind::Ambiguous;
                return resolution;
            }
            match = &recipe;
        }
        if (match)
        {
            resolution.kind = FusionKind::Recipe;
            resolution.result = match->result;
            resolution.recipe = match->id;
        }
        return resolution;
    }

    bool FusionSequence::cancel()
    {
        const bool active = m_inputActive || !m_components.empty();
        m_components.clear();
        m_deadline.reset();
        m_inputActive = false;
        return active;
    }
}
