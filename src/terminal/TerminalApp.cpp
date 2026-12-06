
#include "TerminalApp.hpp"
#include "../rendering/RenderHelper.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

#include <array>
#include <string_view>

namespace mageterm
{
    int TerminalApp::run()
    {
        using namespace mage::render;

        auto screen = ftxui::Screen::Create(
            ftxui::Dimension::Full(),
            ftxui::Dimension::Full()
        );

        constexpr std::array<std::string_view, 3> monster{
            R"(/\_/\)",
            R"( o o )",
            R"( \_/ )"
        };

        const auto center = getCenter(screen);

        drawChar(screen, center, '@', Color::Cyan);

        drawSprite(screen, {10, 5}, monster, Color::Red);

        drawProgressBar(
            screen,
            {10, 4},
            5,
            0.6f,
            Color::Green
        );

        drawText(screen, {2, 1}, "MageTerm", Color::Yellow);
        drawText(screen, {2, 2}, "Score: 0");

        drawRect(
            screen,
            {{0, 0}, getSize(screen)}
        );

        screen.Print();

        return 0;
    }

}
