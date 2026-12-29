#include "SymbolInputHelper.hpp"
#include "TriangleArea.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace Input
{
    namespace
    {
        void validate(Point p)
        {
            if (!std::isfinite(p.x) || !std::isfinite(p.y))
                throw std::invalid_argument("Symbol coordinates must be finite");
        }

        double distance(Point a, Point b)
        {
            return std::hypot(double(a.x) - b.x, double(a.y) - b.y);
        }

        // Uniform arc-length sampling preserves pen lifts: no artificial line
        // is ever inserted between separate strokes. Sampling density follows
        // total ink length so splitting a line changes the cloud only slightly.
        std::vector<Point> normalize(const Drawing& drawing)
        {
            std::vector<double> lengths;
            double total = 0;
            double minX = std::numeric_limits<double>::infinity();
            double minY = minX;
            double maxX = -minX;
            double maxY = -minX;
            for (const auto& stroke : drawing)
            {
                double length = 0;
                for (std::size_t i = 0; i < stroke.size(); ++i)
                {
                    validate(stroke[i]);
                    if (i > 0)
                        length += distance(stroke[i - 1], stroke[i]);
                }
                lengths.push_back(length);
                total += length;
                if (length == 0)
                    continue;
                for (auto p : stroke)
                {
                    minX = std::min(minX, double(p.x));
                    minY = std::min(minY, double(p.y));
                    maxX = std::max(maxX, double(p.x));
                    maxY = std::max(maxY, double(p.y));
                }
            }
            if (total == 0)
                return {};

            const double scale = std::max(maxX - minX, maxY - minY);
            const double centerX = (minX + maxX) / 2;
            const double centerY = (minY + maxY) / 2;
            std::vector<Point> points;
            const auto append = [&](Point p)
            {
                points.push_back({float((p.x - centerX) / scale),
                                  float((p.y - centerY) / scale)});
            };

            for (std::size_t s = 0; s < drawing.size(); ++s)
            {
                if (lengths[s] == 0)
                    continue;
                const auto& stroke = drawing[s];
                const int intervals = std::max(1, int(std::ceil(128 * lengths[s] / total)));
                append(stroke.front());
                std::size_t segment = 1;
                double traversed = 0;
                for (int i = 1; i < intervals; ++i)
                {
                    const double target = lengths[s] * i / intervals;
                    while (segment < stroke.size() - 1 &&
                           traversed + distance(stroke[segment - 1], stroke[segment]) < target)
                    {
                        traversed += distance(stroke[segment - 1], stroke[segment]);
                        ++segment;
                    }
                    const auto a = stroke[segment - 1];
                    const auto b = stroke[segment];
                    const double length = distance(a, b);
                    const double t = length == 0 ? 0 : (target - traversed) / length;
                    append({float(a.x + t * (double(b.x) - a.x)),
                            float(a.y + t * (double(b.y) - a.y))});
                }
                append(stroke.back());
            }
            return points;
        }

        double nearestMean(const std::vector<Point>& from, const std::vector<Point>& to)
        {
            double sum = 0;
            for (auto p : from)
            {
                double nearest = std::numeric_limits<double>::infinity();
                for (auto q : to)
                    nearest = std::min(nearest, distance(p, q));
                sum += nearest;
            }
            return sum / from.size();
        }
    }

    SymbolInputHelper::SymbolInputHelper(std::chrono::milliseconds releaseTimeout,
                                       float maxDistance)
        : releaseTimeout_(releaseTimeout), maxDistance_(maxDistance)
    {
        if (releaseTimeout.count() < 0 || !std::isfinite(maxDistance) || maxDistance < 0)
            throw std::invalid_argument("Invalid symbol timeout or distance threshold");
    }

    void SymbolInputHelper::addSymbol(std::string name, const Drawing& reference)
    {
        auto points = normalize(reference);
        if (name.empty() || points.empty())
            throw std::invalid_argument("A symbol needs a name and a nonzero line");
        references_.push_back({std::move(name), std::move(points)});
    }

    void SymbolInputHelper::setInputCell(Point cell)
    {
        if (!std::isfinite(cell.x) || !std::isfinite(cell.y) || cell.x < 0 || cell.y < 0)
            throw std::invalid_argument("Invalid input cell");
        inputCell_ = cell;
    }

    std::optional<SymbolMatch> SymbolInputHelper::recognize(const Drawing& drawing) const
    {
        const auto points = normalize(drawing);
        if (points.empty())
            return std::nullopt;
        std::optional<SymbolMatch> best, triangle;
        for (const auto& reference : references_)
        {
            // Require coverage in both directions: averaging would let a
            // partial symbol pass when all its ink lies on the reference.
            const float score = float(std::max(nearestMean(points, reference.points),
                                               nearestMean(reference.points, points)));
            if (reference.name == "triangle" && (!triangle || score < triangle->distance))
                triangle = SymbolMatch{reference.name, score};
            if (score <= maxDistance_ && (!best || score < best->distance))
                best = SymbolMatch{reference.name, score};
        }
        // A shallow closed triangle can score closer to a horizontal line.
        // Resolve only that ambiguity geometrically, before checking availability.
        if (triangle && (!best || best->name == "triangle" || best->name == "trait"))
        {
            if (TriangleArea::fromDrawing(drawing, inputCell_))
                return triangle;
            if (best && best->name == "triangle")
                return std::nullopt;
        }
        return best;
    }

    std::optional<SymbolResult> SymbolInputHelper::pointerDown(Point position, TimePoint now)
    {
        validate(position);
        if (pressed_)
            return std::nullopt;
        auto previous = update(now);
        drawing_.push_back({position});
        strokeStart_ = now;
        pressed_ = true;
        releasedAt_.reset();
        return previous;
    }

    void SymbolInputHelper::pointerMove(Point position, TimePoint now)
    {
        validate(position);
        if (!pressed_)
            return;
        const auto last = drawing_.back().back();
        if (last.x != position.x || last.y != position.y)
        {
            drawing_.back().push_back(position);
            // A lone press has no ink and is ignored by normalization.
            if (!firstPoint_)
                firstPoint_ = strokeStart_;
            lastPoint_ = now;
        }
    }

    void SymbolInputHelper::pointerUp(Point position, TimePoint now)
    {
        if (!pressed_)
            return;
        pointerMove(position, now);
        pressed_ = false;
        releasedAt_ = now;
    }

    std::optional<SymbolResult> SymbolInputHelper::update(TimePoint now)
    {
        if (pressed_ || !releasedAt_ || now - *releasedAt_ < releaseTimeout_)
            return std::nullopt;
        auto match = recognize(drawing_);
        SymbolResult result{std::move(drawing_), std::move(match)};
        if (firstPoint_ && lastPoint_ > *firstPoint_)
            result.drawingDuration = lastPoint_ - *firstPoint_;
        cancel();
        return result;
    }

    void SymbolInputHelper::cancel()
    {
        drawing_.clear();
        firstPoint_.reset();
        pressed_ = false;
        releasedAt_.reset();
    }
}
