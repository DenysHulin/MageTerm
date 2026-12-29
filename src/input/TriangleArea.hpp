#pragma once

#include "SymbolInputHelper.hpp"

namespace Input
{
    struct TriangleArea
    {
        Point a, b, c;
        // inputStep: physical distance between neighbouring input positions
        // (one terminal cell diagonal). Closure and edge deviations up to that
        // distance are accepted even when they exceed the relative tolerances.
        [[nodiscard]] static std::optional<TriangleArea> fromDrawing(const Drawing& drawing,
                                                                     float inputStep = 0.f);
        [[nodiscard]] bool contains(Point point) const;
    };
}
