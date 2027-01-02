#include "EffectLayer.hpp"

#include <utility>

namespace Terminal
{
    void EffectLayer::add(Plane plane, float duration, Draw draw, const void* owner)
    {
        remove(owner);
        m_effects.push_back({plane, duration, std::move(draw), owner});
    }

    void EffectLayer::remove(const void* owner)
    {
        if (owner)
            std::erase_if(m_effects, [owner](const Effect& effect) { return effect.owner == owner; });
    }

    void EffectLayer::advance(float deltaTime)
    {
        for (auto& effect : m_effects)
            effect.age += deltaTime;
        std::erase_if(m_effects, [](const Effect& effect) { return effect.age >= effect.duration; });
    }

    void EffectLayer::draw(ftxui::Screen& screen, Plane plane) const
    {
        for (const auto& effect : m_effects)
            if (effect.plane == plane)
                effect.draw(screen, effect.age);
    }
}
