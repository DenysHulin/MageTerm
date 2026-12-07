#include "ArenaViewport.hpp"
#include "../core/Arena.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#if defined(__unix__) || defined(__APPLE__)
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace Terminal
{
    namespace
    {
        bool validAspect(float value)
        {
            return std::isfinite(value) && value >= 0.5f && value <= 4.f;
        }
    }

    float terminalCellAspect()
    {
        if (const char* override = std::getenv("MAGETERM_CELL_ASPECT"))
        {
            char* end = nullptr;
            const float value = std::strtof(override, &end);
            if (end != override && *end == '\0' && validAspect(value))
                return value;
        }
#if defined(__unix__) || defined(__APPLE__)
        winsize size{};
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col && size.ws_row &&
            size.ws_xpixel && size.ws_ypixel)
        {
            const float value = (float(size.ws_ypixel) / size.ws_row) /
                                (float(size.ws_xpixel) / size.ws_col);
            if (validAspect(value))
                return value;
        }
#endif
        return 2.f;
    }

    void ArenaViewport::layout(Size terminal, float cellAspect)
    {
        m_ready = false;
        m_bounds = {};
        m_scaleX = m_scaleY = 0.f;
        if (terminal.width < 64 || terminal.height < 22 || !validAspect(cellAspect))
            return;

        // Header: rows 0..3, footer: last three rows. Fit a physically square
        // frame in the remainder. Edge spans, rather than cell counts, keep
        // opposite border centers at the same physical distance.
        const int availableWidth = terminal.width - 2;
        const int availableHeight = terminal.height - 7;
        const int spanY = std::min(availableHeight - 1,
                                  int(std::floor((availableWidth - 1) / cellAspect)));
        const int spanX = int(std::lround(spanY * cellAspect));
        if (spanY < 12 || spanX < 12)
            return;

        m_bounds = {{(terminal.width - spanX - 1) / 2,
                     4 + (availableHeight - spanY - 1) / 2}, {spanX + 1, spanY + 1}};
        m_center = {m_bounds.position.x + spanX / 2, m_bounds.position.y + spanY / 2};
        // Reserve three rows around the projected world for sprites, health
        // bars and selection. Use the same physical gutter on both axes.
        m_scaleY = float(spanY - 6) / Core::Arena::size.height;
        m_scaleX = m_scaleY * cellAspect;
        m_ready = true;
    }

    Position ArenaViewport::toScreen(Position world) const
    {
        return {m_center.x + int(std::lround((world.x - Core::Arena::center.x) * m_scaleX)),
                m_center.y + int(std::lround((world.y - Core::Arena::center.y) * m_scaleY))};
    }
}
