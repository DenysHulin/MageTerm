#pragma once

#include "SymbolInputHelper.hpp"

namespace Input
{
    struct TriangleArea
    {
        Point a, b, c;
        // inputCell: physical size of one input cell (terminal: 1 x cell aspect).
        // Ending in a neighbouring cell closes the triangle, sides may deviate
        // by half a cell diagonal (staircase rendering of a straight side),
        // even beyond the relative tolerances, and each corner may be moved by
        // 0.35 cell to fit them, unless the ink shows a fourth corner. Zero keeps the relative tolerances only.
        [[nodiscard]] static std::optional<TriangleArea> fromDrawing(const Drawing& drawing,
                                                                     Point inputCell = {});
        [[nodiscard]] bool contains(Point point) const;
    };
}
