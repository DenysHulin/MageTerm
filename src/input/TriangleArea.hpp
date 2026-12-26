#pragma once

#include "SymbolInputHelper.hpp"

namespace Input
{
    struct TriangleArea
    {
        Point a, b, c;
        [[nodiscard]] static std::optional<TriangleArea> fromDrawing(const Drawing& drawing);
        [[nodiscard]] bool contains(Point point) const;
    };
}
