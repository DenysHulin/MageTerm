#include "EffectLayer.hpp"

#include <utility>

namespace Terminal
{
    void EffectLayer::add(Plane plane, float duration, Draw draw)
    {
        m_effects.push_back({plane, duration, std::move(draw)});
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
