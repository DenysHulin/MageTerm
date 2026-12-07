#include "CircleArea.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Input
{
    std::optional<CircleArea> CircleArea::fromDrawing(const Drawing& drawing)
    {
        double minX = std::numeric_limits<double>::infinity(), minY = minX;
        double maxX = -minX, maxY = -minX;
        for (const auto& stroke : drawing)
        {
            bool hasLength = false;
            for (std::size_t i = 0; i < stroke.size(); ++i)
            {
                if (!std::isfinite(stroke[i].x) || !std::isfinite(stroke[i].y))
                    return std::nullopt;
                if (i && (stroke[i].x != stroke[i - 1].x || stroke[i].y != stroke[i - 1].y))
                    hasLength = true;
            }
            // The recognizer ignores taps too: an isolated outlying click must
            // not expand the damage area of an otherwise valid circle.
            if (!hasLength)
                continue;
            for (auto point : stroke)
            {
                minX = std::min(minX, double(point.x));
                minY = std::min(minY, double(point.y));
                maxX = std::max(maxX, double(point.x));
                maxY = std::max(maxY, double(point.y));
            }
        }
        if (!(maxX > minX && maxY > minY))
            return std::nullopt;
        return CircleArea{{float((minX + maxX) / 2), float((minY + maxY) / 2)},
                          float((maxX - minX) / 2), float((maxY - minY) / 2)};
    }

    bool CircleArea::contains(Point point) const
    {
        const double dx = (double(point.x) - m_center.x) / m_radiusX;
        const double dy = (double(point.y) - m_center.y) / m_radiusY;
        return std::isfinite(dx) && std::isfinite(dy) && dx * dx + dy * dy <= 1.000001;
    }
}
