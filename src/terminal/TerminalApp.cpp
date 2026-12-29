#include "TerminalApp.hpp"
#include "GameView.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/loop.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/node.hpp>
#include <ftxui/screen/terminal.hpp>

#include <algorithm>
#include <charconv>
#include <chrono>
#include <memory>
#include <iostream>
#include <string_view>
#include <thread>

namespace Terminal
{
    namespace
    {
        // FTXUI 5 reports both a new press and a drag as Pressed. The SGR
        // motion bit survives in the original sequence, even across focus changes.
        bool isDrag(std::string_view input)
        {
            if (!input.starts_with("\x1b[<") || !input.ends_with('M'))
                return false;
            unsigned code = 0;
            const auto result = std::from_chars(input.data() + 3, input.data() + input.size(), code);
            return result.ec == std::errc{} && *result.ptr == ';' && (code & 32u);
        }

        class FocusReporting
        {
            public:
                FocusReporting() { std::cout << "\x1b[?1004h" << std::flush; }
                ~FocusReporting() { std::cout << "\x1b[?1004l" << std::flush; }
        };

        class GameFrame : public ftxui::Node
        {
            public:
                explicit GameFrame(GameView& view) : m_view(view) {}
                void Render(ftxui::Screen& screen) override
                {
                    m_view.setCellAspect(terminalCellAspect());
                    m_view.render(screen);
                }
            private:
                GameView& m_view;
        };
    }

    int App::run()
    {
        Core::Game game;
        Core::Progression progression(Core::prototypeCatalog(), Core::defaultProgressionPath(),
                                      {"water.triangle", {}});
        GameView view(game, Core::prototypeCatalog(), &progression, GameView::StartScreen::MainMenu);
        auto screen = ftxui::ScreenInteractive::Fullscreen();
        screen.TrackMouse();
        const auto quit = screen.ExitLoopClosure();
        const auto syncProjection = [&]
        {
            const auto size = ftxui::Terminal::Size();
            view.syncProjection({size.dimx, size.dimy}, terminalCellAspect());
        };
        auto component = ftxui::Renderer([&] { return std::make_shared<GameFrame>(view); });
        component |= ftxui::CatchEvent([&](ftxui::Event event)
        {
            // FTXUI 5 normalizes CSI O (focus out) to F3. Cancel for both,
            // without disabling input: a genuine F3 has no following focus-in.
            if (event == ftxui::Event::F3)
            {
                view.cancelGesture();
                return true;
            }
            if (event.input() == "\x1b[O" || event.input() == "\x1b[I")
            {
                view.setFocused(event.input() == "\x1b[I");
                return true;
            }
            if (event == ftxui::Event::Escape && view.isGrimoireOpen())
            {
                view.closeGrimoire();
                return true;
            }
            if (event == ftxui::Event::Escape && view.cancelGesture())
                return true;
            if (event == ftxui::Event::Escape || event == ftxui::Event::Character('q'))
            {
                quit();
                return true;
            }
            if (event == ftxui::Event::Character('r'))
            {
                view.restart();
                return true;
            }
            if (event.is_mouse())
            {
                // A resize may not be drawn yet: never resolve input with a stale projection.
                syncProjection();
                if (event.mouse().button == ftxui::Mouse::Left && !view.hasHeldInput() && isDrag(event.input()))
                    return true;
                const bool consumed = view.onMouse(event.mouse());
                if (view.wantsToQuit())
                    quit();
                return consumed;
            }
            return false;
        });

        ftxui::Loop loop(&screen, component);
        FocusReporting focusReporting;
        auto previous = std::chrono::steady_clock::now();
        while (!loop.HasQuitted())
        {
            const auto now = std::chrono::steady_clock::now();
            const float deltaTime = std::min(0.1f, std::chrono::duration<float>(now - previous).count());
            previous = now;
            // Before the gesture deadline: the next render may come too late.
            syncProjection();
            if (view.isPlaying())
                game.onUpdate(deltaTime);
            view.onUpdate(deltaTime);
            screen.PostEvent(ftxui::Event::Custom);
            loop.RunOnce();
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
        return 0;
    }
}
