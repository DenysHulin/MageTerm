#pragma once

#include "../core/Game.hpp"
#include <optional>
#include <string>

namespace ftxui { class Screen; struct Mouse; }

namespace Terminal
{
    class GameView
    {
        public:
            explicit GameView(Core::Game& game) : m_game(game) {}
            void render(ftxui::Screen& screen);
            bool onMouse(const ftxui::Mouse& mouse);
            void onUpdate(float deltaTime);
            void restart();
            [[nodiscard]] bool isReady() const { return m_ready; }
            [[nodiscard]] Position toScreen(Position world) const;

        private:
            [[nodiscard]] Rect monsterBounds(Position position) const;
            Core::Game& m_game;
            Rect m_arena{};
            bool m_compact = true;
            bool m_ready = false;
            bool m_leftHeld = false;
            std::string m_message = "Clique sur le monstre pour lancer le sort de base.";
            std::optional<Position> m_spellTarget;
            float m_spellTime = 0.f;
    };
}
