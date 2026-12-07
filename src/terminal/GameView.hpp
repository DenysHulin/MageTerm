#pragma once

#include "../core/Game.hpp"
#include "../core/spells/SpellCatalog.hpp"
#include "ArenaViewport.hpp"
#include "../input/LeftGestureInput.hpp"
#include "../input/CircleArea.hpp"
#include <optional>
#include <string>
#include <unordered_map>

namespace ftxui { class Screen; struct Mouse; }

namespace Terminal
{
    class GameView
    {
        public:
            enum class MenuCommand { Restart, Quit };
            explicit GameView(Core::Game& game, const Core::SpellCatalog& catalog = Core::prototypeCatalog());
            void render(ftxui::Screen& screen);
            bool onMouse(const ftxui::Mouse& mouse, Input::LeftGestureInput::TimePoint now = Input::LeftGestureInput::Clock::now());
            void onUpdate(float deltaTime, Input::LeftGestureInput::TimePoint now = Input::LeftGestureInput::Clock::now());
            bool cancelGesture();
            void setFocused(bool focused);
            [[nodiscard]] const auto& getLastRecognition() const { return m_lastRecognition; }
            void restart();
            [[nodiscard]] bool isReady() const { return m_ready; }
            [[nodiscard]] bool wantsToQuit() const { return m_wantsQuit; }
            [[nodiscard]] Rect getButtonBounds(MenuCommand command) const;
            [[nodiscard]] Position toScreen(Position world) const;
            [[nodiscard]] Position monsterToScreen(Position world) const;
            [[nodiscard]] Rect getArenaBounds() const { return m_viewport.bounds(); }
            void setCellAspect(float value) { m_cellAspect = value; }

        private:
            [[nodiscard]] Rect monsterBounds(Position position) const;
            void click(Position position);
            void process(std::optional<Input::LeftInputAction> action);
            void renderButtons(ftxui::Screen& screen);
            void renderSummary(ftxui::Screen& screen);
            [[nodiscard]] std::optional<MenuCommand> buttonAt(Position position) const;
            Core::Game& m_game;
            ArenaViewport m_viewport;
            float m_cellAspect = 2.f;
            bool m_compact = true;
            bool m_ready = false;
            Input::LeftGestureInput m_input;
            std::unordered_map<Core::SymbolId, std::string> m_symbolLabels;
            std::unordered_map<Core::SymbolId, Core::CircleDamageEffect> m_circleEffects;
            std::optional<Input::CircleArea> m_fireArea;
            bool m_focused = true;
            float m_layoutAspect = 2.f;
            std::optional<Input::SymbolResult> m_lastRecognition;
            float m_traceTime = 0.f;
            std::string m_message = "Clique sur le monstre pour lancer le sort de base.";
            std::optional<Position> m_spellTarget;
            float m_spellTime = 0.f;
            Rect m_restartButton{};
            Rect m_quitButton{};
            std::optional<MenuCommand> m_pressedButton;
            bool m_buttonBlocked = false;
            bool m_wantsQuit = false;
            bool m_summaryVisible = false;
    };
}
