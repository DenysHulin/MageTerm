#include "LeftGestureInput.hpp"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace Input
{
    LeftGestureInput::LeftGestureInput(std::chrono::milliseconds timeout,
                                     std::chrono::milliseconds holdDelay, float movementThreshold)
        : m_symbols(timeout), m_holdDelay(holdDelay), m_threshold(movementThreshold)
    {
        if (holdDelay.count() < 0 || !std::isfinite(movementThreshold) || movementThreshold <= 0.f)
            throw std::invalid_argument("Invalid click/gesture thresholds");
    }

    void LeftGestureInput::addSymbol(std::string name, const Drawing& drawing)
    {
        m_symbols.addSymbol(std::move(name), drawing);
    }

    std::optional<LeftInputAction> LeftGestureInput::pointerDown(Point p, TimePoint now)
    {
        if (m_pressed || m_blockUntilRelease)
            return std::nullopt;
        auto previous = m_symbols.pointerDown(p, now);
        m_gesture = m_symbols.pendingDrawing().size() > 1;
        m_pressed = true;
        m_start = p;
        m_pressedAt = now;
        if (previous)
            return LeftInputAction{std::move(*previous)};
        return std::nullopt;
    }

    void LeftGestureInput::pointerMove(Point p, TimePoint now)
    {
        if (!m_pressed)
            return;
        m_symbols.pointerMove(p, now);
        if (std::hypot(p.x - m_start.x, p.y - m_start.y) >= m_threshold)
            m_gesture = true;
    }

    std::optional<LeftInputAction> LeftGestureInput::pointerUp(Point p, TimePoint now)
    {
        if (m_blockUntilRelease)
        {
            m_blockUntilRelease = false;
            return std::nullopt;
        }
        if (!m_pressed)
            return std::nullopt;
        pointerMove(p, now);
        m_gesture |= now - m_pressedAt >= m_holdDelay;
        m_pressed = false;
        if (!m_gesture)
        {
            m_symbols.cancel();
            return LeftInputAction{Click{m_start}};
        }
        m_symbols.pointerUp(p, now);
        return std::nullopt;
    }

    std::optional<LeftInputAction> LeftGestureInput::update(TimePoint now)
    {
        if (m_pressed && now - m_pressedAt >= m_holdDelay)
            m_gesture = true;
        if (auto result = m_symbols.update(now))
        {
            m_gesture = false;
            return LeftInputAction{std::move(*result)};
        }
        return std::nullopt;
    }

    bool LeftGestureInput::cancel()
    {
        const bool active = m_pressed || !m_symbols.pendingDrawing().empty();
        m_blockUntilRelease |= m_pressed;
        m_symbols.cancel();
        m_pressed = false;
        m_gesture = false;
        return active;
    }

    void LeftGestureInput::reset()
    {
        cancel();
        m_blockUntilRelease = false;
    }
}
