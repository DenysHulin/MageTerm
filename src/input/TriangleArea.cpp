#include "TriangleArea.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <vector>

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

        // True when four points of the ink enclose clearly more than three do:
        // a truncated tip or another fourth side. Both maxima are taken on the
        // convex hull.
        bool hasFourthCorner(std::span<const Point> ink)
        {
            std::vector<Point> points(ink.begin(), ink.end()), hull;
            std::ranges::sort(points, [](Point p, Point q) {
                return p.x < q.x || (p.x == q.x && p.y < q.y);
            });
            for (int chain = 0; chain < 2; ++chain) // Lower, then upper.
            {
                const auto start = hull.size();
                for (auto p : points)
                {
                    while (hull.size() >= start + 2 &&
                           cross(hull[hull.size() - 2], hull.back(), p) <= 0)
                        hull.pop_back();
                    hull.push_back(p);
                }
                hull.pop_back(); // It starts the other chain.
                std::ranges::reverse(points);
            }
            double three = 0, four = 0;
            for (std::size_t i = 0; i < hull.size(); ++i)
                for (std::size_t j = i + 2; j < hull.size(); ++j)
                {
                    // Farthest point on each side of the diagonal i-j.
                    double left = 0, right = 0;
                    for (std::size_t k = 0; k < hull.size(); ++k)
                    {
                        auto& side = k > i && k < j ? left : right;
                        side = std::max(side, std::abs(cross(hull[i], hull[j], hull[k])));
                    }
                    three = std::max({three, left, right});
                    four = std::max(four, left + right);
                }
            return four > 1.11 * three;
        }
    }

    std::optional<TriangleArea> TriangleArea::fromDrawing(const Drawing& drawing, Point inputCell)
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
        // Positions are quantized to cells. A shape at most one cell diagonal
        // high stays a line drawn out and back.
        const bool quantized = inputCell.x > 0 && inputCell.y > 0;
        const double diagonal = squared({}, inputCell);
        if (quantized && cross(*a, *b, *c) * cross(*a, *b, *c) <= diagonal * squared(*a, *b))
            return std::nullopt;
        // Closure: within 10% of the longest side, or in a neighbouring cell
        // (diagonal included), even when one cell exceeds 10% of a side.
        // The margin is per axis: two columns apart stays open.
        constexpr double slack = 1.001; // Float rounding of y * aspect.
        const bool neighbour = quantized &&
            std::abs(double(ink.front().x) - ink.back().x) <= slack * inputCell.x &&
            std::abs(double(ink.front().y) - ink.back().y) <= slack * inputCell.y;
        if (!neighbour && 100. * squared(ink.front(), ink.back()) > longest)
            return std::nullopt;

        // Check the three arcs in stroke order. The closure test above uses
        // the original endpoints, before considering the wraparound edge.
        constexpr double edgeTolerance = 0.08; // Fraction of the longest side.
        // A straight side drawn cell by cell deviates by at most half a cell
        // diagonal. A fourth side about that short can still fit under it.
        const double staircase = diagonal / 4.;
        std::array corners{a, b, c};
        std::ranges::sort(corners);
        const auto sideFits = [&](int i, Point from, Point to) {
            const double length = squared(from, to);
            for (auto it = corners[i]; it != corners[(i + 1) % 3]; )
            {
                const double area = cross(from, to, *it);
                if (area * area > std::max(edgeTolerance * edgeTolerance * longest, staircase) * length)
                    return false;
                if (++it == vertices.end())
                    it = vertices.begin();
            }
            return true;
        };
        bool straight = sideFits(0, *corners[0], *corners[1]) &&
                        sideFits(1, *corners[1], *corners[2]) &&
                        sideFits(2, *corners[2], *corners[0]);
        // The corners are quantized too, which tilts both adjacent sides: also
        // try each one moved by 0.35 cell. Slivers (height under 25% of the longest side) keep
        // the strict corners: they look like lines. Neither does ink with a
        // fourth corner, which the move would absorb.
        if (!straight && quantized && 4. * std::abs(cross(*a, *b, *c)) >= longest &&
            !hasFourthCorner(vertices))
        {
            std::array<std::array<Point, 9>, 3> nudged;
            for (int i = 0; i < 3; ++i)
            {
                int n = 0;
                for (float x : {-.35f, 0.f, .35f})
                    for (float y : {-.35f, 0.f, .35f})
                        nudged[i][n++] = {corners[i]->x + x * inputCell.x,
                                          corners[i]->y + y * inputCell.y};
            }
            // One position per corner, shared by its two sides.
            std::array<std::array<std::array<bool, 9>, 9>, 3> fits;
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 9; ++j)
                    for (int k = 0; k < 9; ++k)
                        fits[i][j][k] = sideFits(i, nudged[i][j], nudged[(i + 1) % 3][k]);
            for (int j = 0; j < 9 && !straight; ++j)
                for (int k = 0; k < 9 && !straight; ++k)
                    for (int l = 0; l < 9 && !straight; ++l)
                        straight = fits[0][j][k] && fits[1][k][l] && fits[2][l][j];
        }
        if (!straight)
            return std::nullopt;
        return TriangleArea{*a, *b, *c};
    }

    bool TriangleArea::contains(Point p) const
    {
        const double x = cross(a, b, p), y = cross(b, c, p), z = cross(c, a, p);
        return (x >= 0 && y >= 0 && z >= 0) || (x <= 0 && y <= 0 && z <= 0);
    }
}
