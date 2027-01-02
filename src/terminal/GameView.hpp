#pragma once

#include "../core/Game.hpp"
#include "../core/spells/SpellCatalog.hpp"
#include "../core/progression/Progression.hpp"
#include "ArenaViewport.hpp"
#include "EffectLayer.hpp"
#include "../input/LeftGestureInput.hpp"
#include "../input/CircleArea.hpp"
#include <ftxui/screen/color.hpp>
#include <optional>
#include <string>
#include <unordered_map>

namespace ftxui { class Screen; struct Mouse; }

namespace Terminal
{
    class GameView
    {
        public:
            enum class StartScreen { Playing, MainMenu };
            enum class MenuCommand { Restart, Quit, Grimoire, Back, Previous, Next };
            explicit GameView(Core::Game& game, const Core::SpellCatalog& catalog = Core::prototypeCatalog(),
                              Core::Progression* progression = nullptr, StartScreen start = StartScreen::Playing);
            GameView(const GameView&) = delete;
            GameView& operator=(const GameView&) = delete;
            void render(ftxui::Screen& screen);
            bool onMouse(const ftxui::Mouse& mouse, Input::LeftGestureInput::TimePoint now = Input::LeftGestureInput::Clock::now());
            void onUpdate(float deltaTime, Input::LeftGestureInput::TimePoint now = Input::LeftGestureInput::Clock::now());
            [[nodiscard]] bool hasHeldInput() const { return m_input.isPressed() || m_pressedButton.has_value(); }
            bool cancelGesture();
            void setFocused(bool focused);
            [[nodiscard]] const auto& getLastRecognition() const { return m_lastRecognition; }
            void restart();
            [[nodiscard]] bool isReady() const { return m_ready; }
            [[nodiscard]] bool wantsToQuit() const { return m_wantsQuit; }
            [[nodiscard]] bool isMainMenuOpen() const { return m_titleOpen; }
            [[nodiscard]] bool isPlaying() const
            {
                return m_ready && !m_titleOpen && !m_grimoireOpen && !m_game.isLost();
            }
            [[nodiscard]] bool isGrimoireOpen() const { return m_grimoireOpen; }
            void closeGrimoire();
            [[nodiscard]] Rect getButtonBounds(MenuCommand command) const;
            [[nodiscard]] Position toScreen(Position world) const;
            [[nodiscard]] Position monsterToScreen(Position world) const;
            [[nodiscard]] Rect getArenaBounds() const { return m_viewport.bounds(); }
            void setCellAspect(float value);
            // Lays the arena out for this terminal; a changed projection cancels the gesture.
            void syncProjection(Size terminal, float cellAspect);

        private:
            void layoutMonsters();
            [[nodiscard]] Position projectMonster(Position world) const;
            [[nodiscard]] Position displayedCenter(const Core::Monster& monster) const;
            struct Placement { Position origin; Position center; };
            std::unordered_map<const Core::Monster*, Placement> m_centers;
            std::size_t m_layoutWave = 0;
            [[nodiscard]] Rect monsterBounds(Position position) const;
            void click(Position position);
            void process(std::optional<Input::LeftInputAction> action);
            void renderButtons(ftxui::Screen& screen);
            void renderSummary(ftxui::Screen& screen);
            void renderMainMenu(ftxui::Screen& screen);
            [[nodiscard]] bool persistenceProblem() const;
            void renderGrimoire(ftxui::Screen& screen);
            void configureButtons(Size size);
            void activate(MenuCommand command);
            void beginRun();
            struct GrimoireEntry { bool recipe; std::string id; std::size_t componentOffset = 0; };
            [[nodiscard]] std::vector<GrimoireEntry> grimoireEntries() const;
            [[nodiscard]] std::optional<MenuCommand> buttonAt(Position position) const;
            Core::Game& m_game;
            Core::SpellCatalog m_catalog;
            Core::Progression m_localProgression;
            Core::Progression& m_progression;
            std::vector<Core::SpellId> m_startingSpells;
            bool m_reportPersistence = false;
            ArenaViewport m_viewport;
            float m_cellAspect = 2.f;
            bool m_compact = true;
            bool m_ready = false;
            Input::LeftGestureInput m_input;
            std::unordered_map<Core::SymbolId, std::string> m_symbolLabels;
            std::unordered_map<Core::SymbolId, const Core::SpellDefinition*> m_circleSpells;
            bool m_focused = true;
            float m_layoutAspect = 2.f;
            std::optional<Input::SymbolResult> m_lastRecognition;
            // Outcome of the last attempt drawn in the arena: glyph until fadeAt, then a GrayDark dot.
            struct Trace
            {
                Input::Drawing drawing;
                char glyph;
                ftxui::Color color;
                float fadeAt;
                float duration;
                float age = 0.f;
                std::optional<Input::CircleArea> embers; // Area filled while the outline lasts.
                // Outline colour alternates with this one every flickerPeriod (fire success).
                std::optional<ftxui::Color> flicker;
            };
            std::optional<Trace> m_trace;
            void report(std::string message, ftxui::Color color = ftxui::Color::White);
            void fail(Input::Drawing drawing, std::string message);
            std::string m_message = "Clique sur le monstre pour lancer le sort de base.";
            ftxui::Color m_messageColor = ftxui::Color::White;
            // Display-only feedback on an entity hit by a spell.
            struct Hit
            {
                const Core::Destructible* target;
                Position position;
                float removed; // Life removed since this number appeared.
                bool killed;
                float age = 0.f;
            };
            std::vector<Hit> m_hits;
            // Two glyphs beside a hit target: the base attack's + or a spell's sign.
            struct Marker { char glyph; ftxui::Color color; };
            EffectLayer m_effects;
            void drawDeath(ftxui::Screen& screen, Position position, float age) const;
            void drawMarkers(ftxui::Screen& screen, const Core::Destructible& target, Position position,
                             const Marker& marker, float age) const;
            // Returns the life this hit removed, rounded like the arena number. A click
            // is the player's base attack: it adds + markers and is never rate limited.
            int addHit(const Core::Destructible& target, Position position, float lifeBefore, bool click,
                       std::optional<Marker> sign = std::nullopt);
            void showMonolitheDamage(std::optional<Marker> sign = std::nullopt);
            [[nodiscard]] bool isSelectionOrHealthBar(Position cell) const;
            float m_monolitheLife; // Last monolith life shown.
            void renderNumbers(ftxui::Screen& screen);
            [[nodiscard]] bool isFlashing(const Core::Destructible& target) const;
            [[nodiscard]] bool isDestructionPlaying() const;
            void showBurnPulses();
            void renderStatuses(ftxui::Screen& screen);
            struct Button { MenuCommand command; std::string label; Rect bounds; bool enabled; };
            std::vector<Button> m_buttons;
            std::optional<MenuCommand> m_pressedButton;
            Position m_buttonOrigin{};
            bool m_buttonBlocked = false;
            bool m_wantsQuit = false;
            bool m_summaryVisible = false;
            bool m_titleOpen = false;
            bool m_grimoireOpen = false;
            std::size_t m_grimoirePage = 0;
    };
}
