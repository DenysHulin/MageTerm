#include "RenderHelper.hpp"

#include <algorithm>
#include <cmath>

namespace Render
{
    Size getSize(const ftxui::Screen& screen)
    {
        return {screen.dimx(), screen.dimy()};
    }

    Position getCenter(const ftxui::Screen& screen)
    {
        return {screen.dimx() / 2, screen.dimy() / 2};
    }

    bool contains(Rect rect, Position position)
    {
        return position.x >= rect.position.x
            && position.y >= rect.position.y
            && position.x < rect.position.x + rect.size.width
            && position.y < rect.position.y + rect.size.height;
    }

    bool isInside(
        const ftxui::Screen& screen,
        Position position)
    {
        return contains({{0, 0}, getSize(screen)}, position);
    }

    void drawChar(
        ftxui::Screen& screen,
        Position position,
        char character,
        Color color)
    {
        if (!isInside(screen, position))
            return;

        auto& pixel = screen.PixelAt(position.x, position.y);

        pixel.character = std::string(1, character);
        pixel.foreground_color = color;
    }

    void drawText(
        ftxui::Screen& screen,
        Position position,
        std::string_view text,
        Color color)
    {
        for (char character : text)
        {
            drawChar(screen, position, character, color);
            ++position.x;
        }
    }

    void drawSprite(
        ftxui::Screen& screen,
        Position position,
        std::span<const std::string_view> sprite,
        Color color)
    {
        for (int y = 0; y < static_cast<int>(sprite.size()); ++y)
        {
            const auto row = sprite[y];

            for (int x = 0; x < static_cast<int>(row.size()); ++x)
            {
                // Les espaces sont considérés comme transparents.
                if (row[x] == ' ')
                    continue;

                drawChar(
                    screen,
                    {position.x + x, position.y + y},
                    row[x],
                    color
                );
            }
        }
    }

    void drawRect(
        ftxui::Screen& screen,
        Rect rect,
        Color color)
    {
        const auto [x, y] = rect.position;
        const auto [w, h] = rect.size;

        if (w < 2 || h < 2)
            return;

        for (int i = 1; i < w - 1; ++i)
        {
            drawChar(screen, {x + i, y}, '-', color);
            drawChar(screen, {x + i, y + h - 1}, '-', color);
        }

        for (int i = 1; i < h - 1; ++i)
        {
            drawChar(screen, {x, y + i}, '|', color);
            drawChar(screen, {x + w - 1, y + i}, '|', color);
        }

        drawChar(screen, {x, y}, '+', color);
        drawChar(screen, {x + w - 1, y}, '+', color);
        drawChar(screen, {x, y + h - 1}, '+', color);
        drawChar(screen, {x + w - 1, y + h - 1}, '+', color);
    }

    void fillRect(
        ftxui::Screen& screen,
        Rect rect,
        Color color)
    {
        for (int y = 0; y < rect.size.height; ++y)
        {
            for (int x = 0; x < rect.size.width; ++x)
            {
                Position position{
                    rect.position.x + x,
                    rect.position.y + y
                };

                if (!isInside(screen, position))
                    continue;

                auto& pixel = screen.PixelAt(
                    position.x, position.y
                );

                pixel.character = " ";
                pixel.background_color = color;
            }
        }
    }

    void drawLine(
        ftxui::Screen& screen,
        Position start,
        Position end,
        char character,
        Color color)
    {
        int dx = std::abs(end.x - start.x);
        int dy = -std::abs(end.y - start.y);

        int sx = start.x < end.x ? 1 : -1;
        int sy = start.y < end.y ? 1 : -1;

        int error = dx + dy;

        while (true)
        {
            drawChar(screen, start, character, color);

            if (start.x == end.x && start.y == end.y)
                break;

            const int e2 = 2 * error;

            if (e2 >= dy)
            {
                error += dy;
                start.x += sx;
            }

            if (e2 <= dx)
            {
                error += dx;
                start.y += sy;
            }
        }
    }

    void drawProgressBar(
        ftxui::Screen& screen,
        Position position,
        int width,
        float progress,
        Color foreground,
        Color background)
    {
        if (width <= 0)
            return;

        progress = std::clamp(progress, 0.0f, 1.0f);

        const int filled = progress > 0.f ? std::max(1, static_cast<int>(width * progress)) : 0;

        fillRect(screen, {position, {width, 1}}, background);
        fillRect(screen, {position, {filled, 1}}, foreground);
    }
}
