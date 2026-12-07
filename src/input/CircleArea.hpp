#pragma once

#include "SymbolInputHelper.hpp"

namespace Input
{
    // Fit the recognized ink's physical bounds. This keeps area targeting in
    // the same coordinates as the displayed trace, without normalizing its size.
    class CircleArea
    {
        public:
            [[nodiscard]] static std::optional<CircleArea> fromDrawing(const Drawing& drawing);
            [[nodiscard]] bool contains(Point point) const;
            [[nodiscard]] Point center() const { return m_center; }
            [[nodiscard]] float radiusX() const { return m_radiusX; }
            [[nodiscard]] float radiusY() const { return m_radiusY; }

        private:
            CircleArea(Point center, float radiusX, float radiusY)
                : m_center(center), m_radiusX(radiusX), m_radiusY(radiusY) {}
            Point m_center;
            float m_radiusX;
            float m_radiusY;
    };
}
