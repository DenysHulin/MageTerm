#pragma once

#include <functional>
#include <vector>

namespace ftxui { class Screen; }

namespace Terminal
{
    // The effect planes of docs/VISUALS.md 5, back to front. The owner of the
    // screen draws Zone and Point before the entities, Status above them and
    // below the selection, Number above the selection. Drawing order is what
    // keeps a zone or point effect from hiding a health bar or a selection.
    enum class Plane { Zone, Point, Status, Number };

    // Timed display-only effects. Each one draws as a pure function of the time
    // elapsed since it was added (R4): no state is kept from frame to frame.
    class EffectLayer
    {
        public:
            using Draw = std::function<void(ftxui::Screen&, float age)>;
            // Durations and ages are in seconds. An owner has one effect at a
            // time: adding another, or removing, drops the previous one.
            void add(Plane plane, float duration, Draw draw, const void* owner = nullptr);
            void remove(const void* owner);
            void advance(float deltaTime);
            // Effects of a plane are drawn in the order they were added: newer over older.
            void draw(ftxui::Screen& screen, Plane plane) const;
            void clear() { m_effects.clear(); }

        private:
            struct Effect { Plane plane; float duration; Draw draw; const void* owner; float age = 0.f; };
            std::vector<Effect> m_effects;
    };
}
