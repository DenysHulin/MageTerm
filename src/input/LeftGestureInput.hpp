#pragma once

#include "SymbolInputHelper.hpp"
#include <variant>

namespace Input
{
    struct Click { Point position; };
    using LeftInputAction = std::variant<Click, SymbolResult>;

    // Coordinates use physical cell-width units (multiply terminal Y by the
    // cell aspect). A click is emitted on release, never at the start of ink.
    class LeftGestureInput
    {
        public:
            using Clock = SymbolInputHelper::Clock;
            using TimePoint = Clock::time_point;
            explicit LeftGestureInput(
                std::chrono::milliseconds timeout = std::chrono::milliseconds{500},
                std::chrono::milliseconds holdDelay = std::chrono::milliseconds{250},
                float movementThreshold = 3.f);

            void addSymbol(std::string name, const Drawing& drawing);
            void setInputStep(float step) { m_symbols.setInputStep(step); }
            [[nodiscard]] float inputStep() const { return m_symbols.inputStep(); }
            [[nodiscard]] std::optional<LeftInputAction> pointerDown(Point p, TimePoint now = Clock::now());
            void pointerMove(Point p, TimePoint now = Clock::now());
            [[nodiscard]] std::optional<LeftInputAction> pointerUp(Point p, TimePoint now = Clock::now());
            [[nodiscard]] std::optional<LeftInputAction> update(TimePoint now = Clock::now());
            bool cancel();
            void reset();
            [[nodiscard]] bool isPressed() const { return m_pressed; }
            [[nodiscard]] bool hasGesture() const { return m_gesture; }
            [[nodiscard]] const Drawing& drawing() const { return m_symbols.pendingDrawing(); }

        private:
            SymbolInputHelper m_symbols;
            std::chrono::milliseconds m_holdDelay;
            float m_threshold;
            Point m_start{};
            TimePoint m_pressedAt{};
            bool m_pressed = false;
            bool m_gesture = false;
            bool m_blockUntilRelease = false;
    };
}
