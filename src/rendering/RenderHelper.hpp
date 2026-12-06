#pragma once

#include <ftxui/screen/screen.hpp>
#include <ftxui/screen/color.hpp>

#include <string_view>
#include <span>

namespace mage::render
{
    struct Position
    {
        int x{};
        int y{};
    };

    struct Size
    {
        int width{};
        int height{};
    };

    struct Rect
    {
        Position position;
        Size size;
    };

    using Color = ftxui::Color;

    [[nodiscard]] Size getSize(const ftxui::Screen& screen);

    [[nodiscard]] Position getCenter(const ftxui::Screen& screen);

    [[nodiscard]] bool contains(Rect rect, Position position);

    [[nodiscard]] bool isInside(
        const ftxui::Screen& screen,
        Position position
    );

    void drawChar(
        ftxui::Screen& screen,
        Position position,
        char character,
        Color color = Color::White
    );

    void drawText(
        ftxui::Screen& screen,
        Position position,
        std::string_view text,
        Color color = Color::White
    );

    void drawSprite(
        ftxui::Screen& screen,
        Position position,
        std::span<const std::string_view> sprite,
        Color color = Color::White
    );

    void drawRect(
        ftxui::Screen& screen,
        Rect rect,
        Color color = Color::White
    );

    void fillRect(
        ftxui::Screen& screen,
        Rect rect,
        Color color
    );

    void drawLine(
        ftxui::Screen& screen,
        Position start,
        Position end,
        char character = '*',
        Color color = Color::White
    );

    void drawProgressBar(
        ftxui::Screen& screen,
        Position position,
        int width,
        float progress,
        Color foreground = Color::Green,
        Color background = Color::GrayDark
    );
}
