#include "TerminalApp.hpp"
#include "GameView.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/loop.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/node.hpp>

#include <algorithm>
#include <chrono>
#include <memory>
#include <thread>

namespace Terminal
{
    namespace
    {
        class GameFrame : public ftxui::Node
        {
            public:
                explicit GameFrame(GameView& view) : m_view(view) {}
                void Render(ftxui::Screen& screen) override { m_view.render(screen); }
            private:
                GameView& m_view;
        };
    }

    int App::run()
    {
        Core::Game game;
        GameView view(game);
        auto screen = ftxui::ScreenInteractive::Fullscreen();
        screen.TrackMouse();
        const auto quit = screen.ExitLoopClosure();
        auto component = ftxui::Renderer([&] { return std::make_shared<GameFrame>(view); });
        component |= ftxui::CatchEvent([&](ftxui::Event event)
        {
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
            return event.is_mouse() && view.onMouse(event.mouse());
        });

        ftxui::Loop loop(&screen, component);
        auto previous = std::chrono::steady_clock::now();
        while (!loop.HasQuitted())
        {
            const auto now = std::chrono::steady_clock::now();
            const float deltaTime = std::min(0.1f, std::chrono::duration<float>(now - previous).count());
            previous = now;
            if (view.isReady())
                game.onUpdate(deltaTime);
            view.onUpdate(deltaTime);
            screen.PostEvent(ftxui::Event::Custom);
            loop.RunOnce();
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
        return 0;
    }
}
