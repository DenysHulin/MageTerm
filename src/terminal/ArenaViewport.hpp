#pragma once

#include "../utilities/utilities.hpp"

namespace Terminal
{
    // Height / width of one character cell. Uses terminal pixel metrics when
    // available, otherwise 2. MAGETERM_CELL_ASPECT can override the measurement.
    [[nodiscard]] float terminalCellAspect();

    class ArenaViewport
    {
        public:
            void layout(Size terminal, float cellAspect);
            [[nodiscard]] bool isReady() const { return m_ready; }
            [[nodiscard]] Rect bounds() const { return m_bounds; }
            [[nodiscard]] Position toScreen(Position world) const;
            [[nodiscard]] float scaleX() const { return m_scaleX; }
            [[nodiscard]] float scaleY() const { return m_scaleY; }

        private:
            Rect m_bounds{};
            Position m_center{};
            float m_scaleX = 0.f;
            float m_scaleY = 0.f;
            bool m_ready = false;
    };
}
