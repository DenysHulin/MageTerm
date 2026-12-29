#include "TriangleArea.hpp"

#include <algorithm>
#include <array>
#include <span>

namespace Input
{
    namespace
    {
        double cross(Point a, Point b, Point p)
        {
            return (double(b.x) - a.x) * (double(p.y) - a.y) -
                   (double(b.y) - a.y) * (double(p.x) - a.x);
        }

        double squared(Point a, Point b)
        {
            const double x = double(a.x) - b.x, y = double(a.y) - b.y;
            return x * x + y * y;
        }
    }

    std::optional<TriangleArea> TriangleArea::fromDrawing(const Drawing& drawing, float inputStep)
    {
        if (drawing.size() != 1 || drawing.front().size() < 4)
            return std::nullopt;
        const auto& ink = drawing.front();
        // The release point measures closure. An overshoot must not extend
        // a side and thereby increase its own tolerance.
        const auto vertices = std::span{ink}.first(ink.size() - 1);
        // Two farthest-point sweeps give a chord between corners, including
        // when drawing starts midway along an edge. Keep the actual vertices.
        const auto farthest = [&](Point p) {
            return std::ranges::max_element(vertices, {}, [&](Point q) { return squared(p, q); });
        };
        const auto a = farthest(ink.front());
        const auto b = farthest(*a);
        const auto c = std::ranges::max_element(vertices, {}, [&](Point q) {
            return std::abs(cross(*a, *b, q));
        });
        const double longest = std::max({squared(*a, *b), squared(*b, *c), squared(*c, *a)});
        // |cross| = base * height. Require height >= 10% of the longest side.
        if (longest == 0 || 10. * std::abs(cross(*a, *b, *c)) < longest)
            return std::nullopt;
        // Positions are quantized to cells: ending in a neighbouring cell
        // still closes the triangle, even when one cell exceeds 10% of a side.
        // A shape only one cell high stays a line drawn out and back.
        const double step = double(inputStep) * inputStep;
        const double base = squared(*a, *b);
        if (step > 0 && cross(*a, *b, *c) * cross(*a, *b, *c) <= step * base)
            return std::nullopt;
        if (squared(ink.front(), ink.back()) > std::max(longest / 100., step))
            return std::nullopt;

        // Check the three arcs in stroke order. The closure test above uses
        // the original endpoints, before considering the wraparound edge.
        constexpr double edgeTolerance = 0.08; // Fraction of the longest side.
        std::array corners{a, b, c};
        std::ranges::sort(corners);
        for (int i = 0; i < 3; ++i)
        {
            const auto start = corners[i], end = corners[(i + 1) % 3];
            const double length = squared(*start, *end);
            for (auto it = start; it != end; )
            {
                const double area = cross(*start, *end, *it);
                if (area * area > std::max(edgeTolerance * edgeTolerance * longest, step) * length)
                    return std::nullopt;
                if (++it == vertices.end())
                    it = vertices.begin();
            }
        }
        return TriangleArea{*a, *b, *c};
    }

    bool TriangleArea::contains(Point p) const
    {
        const double x = cross(a, b, p), y = cross(b, c, p), z = cross(c, a, p);
        return (x >= 0 && y >= 0 && z >= 0) || (x <= 0 && y <= 0 && z <= 0);
    }
}
