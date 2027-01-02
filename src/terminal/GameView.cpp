#include "GameView.hpp"
#include "../input/TriangleArea.hpp"
#include "../rendering/RenderHelper.hpp"

#include <ftxui/component/mouse.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <limits>
#include <string_view>
#include <utility>

namespace Terminal
{
    namespace
    {
        constexpr std::array<std::string_view, 3> monsterSprite{
            R"(/\_/\)", " o o ", R"( \_/ )"
        };
        constexpr std::array<std::string_view, 3> monolitheSprite{
            R"( /\ )", "[##]", "[##]"
        };
        constexpr std::array<std::string_view, 3> destroyedMonolitheSprite{
            R"( /\ )", "[xx]", "[xx]"
        };
        constexpr float flashDuration = 0.1f;
        constexpr float hitDuration = 0.7f;
        constexpr float deathDuration = 0.4f;
        constexpr float markerDuration = 2.f * flashDuration;
        // docs/EFFECTS.md 5: one flash, number and frame alert per entity in this
        // span; only the player's base attack clicks are not limited.
        constexpr float hitCooldown = 0.5f;
        constexpr float alertDuration = 0.2f;
        // docs/EFFECTS.md 5.5: the end-of-game panel waits 600 ms after a hit destroys the monolith.
        constexpr float destructionDuration = 0.6f;
        // Owner decision: a successful fire circle is orange so it never reads as a red failure.
        // docs/VISUALS.md: Indexed(208) orange, flickering with Indexed(214) every 125 ms.
        // FTXUI 5 spells Indexed(n) as Palette256(n). On a 16-colour terminal FTXUI
        // maps both to bright yellow (11): no visible flicker, still distinct from red.
        constexpr auto fireColor = ftxui::Color::Palette256(208);
        constexpr auto fireFlicker = ftxui::Color::Palette256(214);
        constexpr float flickerPeriod = 0.125f;
        // docs/EFFECTS.md 6.1: burn mark ^ alternates 208/214 every 250 ms while it burns.
        constexpr double burnFlickerPeriod = 0.25;

        std::string health(const Core::Destructible& entity)
        {
            const int displayed = entity.isAlive() ? std::max(1, int(entity.getLife())) : 0;
            return std::to_string(displayed) + "/" +
                   std::to_string(int(entity.getMaxLife()));
        }
    }

    GameView::GameView(Core::Game& game, const Core::SpellCatalog& catalog, Core::Progression* progression, StartScreen start)
        : m_game(game), m_catalog(catalog), m_localProgression(m_catalog),
          m_progression(progression ? *progression : m_localProgression),
          m_reportPersistence(progression != nullptr),
          m_monolitheLife(game.getMonolithe().getLife())
    {
        if (!progression && catalog.findSpell("water.triangle"))
            m_localProgression.configureRewards({"water.triangle", {}});
        catalog.registerSymbols(m_input);
        setCellAspect(m_cellAspect);
        for (const auto& symbol : catalog.symbols())
            m_symbolLabels.emplace(symbol.id, symbol.label);
        for (const auto& spell : m_catalog.spells())
        {
            if (spell.symbol && spell.circleDamage)
                m_circleSpells.emplace(*spell.symbol, &spell);
        }
        for (const auto* id : {"basic", "fire.circle"})
            if (catalog.findSpell(id))
                m_startingSpells.emplace_back(id);
        m_titleOpen = start == StartScreen::MainMenu;
        if (m_titleOpen)
            m_progression.beginRun({});
        else
            beginRun();
    }

    void GameView::setCellAspect(float value)
    {
        m_cellAspect = value;
        // One terminal cell in physical units: a triangle that ends in a
        // neighbouring cell still looks closed on screen.
        if (std::isfinite(value) && value > 0.f)
            m_input.setInputCell({1.f, value});
    }

    void GameView::beginRun()
    {
        m_progression.beginRun(m_startingSpells);
    }

    Position GameView::toScreen(Position world) const
    {
        return m_viewport.toScreen(world);
    }

    Position GameView::monsterToScreen(Position world) const
    {
        for (const auto& monster : m_game.getMonsters())
        {
            const auto p = monster->getPosition();
            if (monster->isAlive() && p.x == world.x && p.y == world.y)
                return displayedCenter(*monster);
        }
        return projectMonster(world);
    }

    Position GameView::displayedCenter(const Core::Monster& monster) const
    {
        const auto it = m_centers.find(&monster);
        return it == m_centers.end() ? projectMonster(monster.getPosition()) : it->second.center;
    }

    void GameView::layoutMonsters()
    {
        // Reserve stationary targets before placing newcomers or moving enemies.
        // A death must not pull a survivor into the vacated cell.
        decltype(m_centers) previous;
        previous.swap(m_centers);
        for (const auto& monster : m_game.getMonsters())
        {
            const auto it = previous.find(monster.get());
            if (!monster->isAlive() || it == previous.end())
                continue;
            const auto origin = projectMonster(monster->getPosition());
            if (origin.x == it->second.origin.x && origin.y == it->second.origin.y)
                m_centers.emplace(*it);
        }
        const auto arena = m_viewport.bounds();
        const auto center = toScreen(m_game.getMonolithe().getPosition());
        const auto available = [&](Position p)
        {
            if (std::abs(p.x - center.x) < (m_compact ? 4 : 6) &&
                std::abs(p.y - center.y) < (m_compact ? 2 : 6))
                return false;
            for (const auto& [monster, other] : m_centers)
                if (std::abs(p.x - other.center.x) < (m_compact ? 2 : 6) &&
                    std::abs(p.y - other.center.y) < (m_compact ? 1 : 5))
                    return false;
            return true;
        };
        for (const auto& monster : m_game.getMonsters())
        {
            if (!monster->isAlive() || m_centers.contains(monster.get()))
                continue;
            const auto origin = projectMonster(monster->getPosition());
            auto best = origin;
            if (!available(origin))
            {
                float distance = std::numeric_limits<float>::max();
                const int margin = m_compact ? 2 : 4;
                for (int y = arena.position.y + margin; y < arena.position.y + arena.size.height - margin; ++y)
                {
                    for (int x = arena.position.x + margin; x < arena.position.x + arena.size.width - margin; ++x)
                    {
                        const float dx = x - origin.x;
                        const float dy = (y - origin.y) * m_cellAspect;
                        const float d = dx * dx + dy * dy;
                        if (d < distance && available({x, y}))
                        {
                            distance = d;
                            best = {x, y};
                        }
                    }
                }
                // A crowded frame may not fit all full-size sprites.
                if (!m_compact && distance == std::numeric_limits<float>::max())
                {
                    m_centers.clear();
                    m_compact = true;
                    layoutMonsters();
                    return;
                }
            }
            m_centers.emplace(monster.get(), Placement{origin, best});
        }
    }

    Position GameView::projectMonster(Position world) const
    {
        const auto monolithe = m_game.getMonolithe().getPosition();
        const auto center = toScreen(monolithe);
        float dx = (world.x - monolithe.x) * m_viewport.scaleX();
        float dy = (world.y - monolithe.y) * m_viewport.scaleY();
        // Fixed-size glyphs must stay readable at contact even when several
        // world units fit in one cell. This affects drawing/hit tests only.
        const float gapX = m_compact ? 4.f : 6.f;
        const float gapY = m_compact ? 2.f : 6.f;
        const float extent = std::max(std::abs(dx) / gapX, std::abs(dy) / gapY);
        if (extent == 0.f)
            dy = -gapY;
        else if (extent < 1.f)
        {
            dx /= extent;
            dy /= extent;
        }
        return {center.x + int(std::lround(dx)), center.y + int(std::lround(dy))};
    }

    Rect GameView::monsterBounds(Position position) const
    {
        if (m_compact)
            return {{position.x - 1, position.y}, {3, 1}};
        return {{position.x - 3, position.y - 2}, {7, 5}};
    }

    Rect GameView::getButtonBounds(MenuCommand command) const
    {
        for (const auto& button : m_buttons)
            if (button.command == command && button.enabled)
                return button.bounds;
        return {};
    }

    void GameView::configureButtons(Size size)
    {
        const auto oldBounds = m_pressedButton ? getButtonBounds(*m_pressedButton) : Rect{};
        m_buttons.clear();
        if (size.width >= 32 && size.height >= 3)
        {
            const auto add = [&](MenuCommand command, std::string label, int x, bool enabled = true)
            {
                const int width = int(label.size());
                m_buttons.push_back({command, std::move(label), {{x, size.height - 1}, {width, 1}},
                                     enabled && x + width <= size.width});
            };
            if (m_grimoireOpen)
            {
                const auto entries = grimoireEntries();
                m_grimoirePage = entries.empty() ? 0 : std::min(m_grimoirePage, entries.size() - 1);
                if (size.width < 55)
                {
                    add(MenuCommand::Back, "[Retour]", 0);
                    add(MenuCommand::Previous, "[<]", 10, m_grimoirePage > 0);
                    add(MenuCommand::Next, "[>]", 15, m_grimoirePage + 1 < entries.size());
                    add(MenuCommand::Quit, "[Quitter]", 20);
                }
                else
                {
                    add(MenuCommand::Back, "[ Retour ]", 1);
                    add(MenuCommand::Previous, "[ Precedent ]", 14, m_grimoirePage > 0);
                    add(MenuCommand::Next, "[ Suivant ]", 30, m_grimoirePage + 1 < entries.size());
                    add(MenuCommand::Quit, "[ Quitter ]", 44);
                }
            }
            else if (m_titleOpen && size.width < 41)
            {
                add(MenuCommand::Restart, "[Jouer]", 0);
                add(MenuCommand::Grimoire, "[Grimoire]", 9);
                add(MenuCommand::Quit, "[Quitter]", 21);
            }
            else if (!m_titleOpen && m_game.isLost() && size.width < 45)
            {
                add(MenuCommand::Restart, "[Rejouer]", 0);
                add(MenuCommand::Quit, "[Quitter]", 10);
                add(MenuCommand::Grimoire, "[Grimoire]", 20);
            }
            else if (m_titleOpen)
            {
                add(MenuCommand::Restart, "[ Jouer ]", 1);
                add(MenuCommand::Grimoire, "[ Grimoire ]", 14);
                add(MenuCommand::Quit, "[ Quitter ]", 30);
            }
            else
            {
                add(MenuCommand::Restart, "[ Recommencer ]", 1);
                add(MenuCommand::Quit, "[ Quitter ]", 19);
                if (m_game.isLost())
                    add(MenuCommand::Grimoire, "[ Grimoire ]", 33);
            }
        }
        if (m_pressedButton)
        {
            const auto current = getButtonBounds(*m_pressedButton);
            if (oldBounds.position.x != current.position.x || oldBounds.position.y != current.position.y ||
                oldBounds.size.width != current.size.width)
                cancelGesture();
        }
    }

    std::optional<GameView::MenuCommand> GameView::buttonAt(Position position) const
    {
        for (const auto& button : m_buttons)
            if (button.enabled && Render::contains(button.bounds, position))
                return button.command;
        return std::nullopt;
    }

    void GameView::activate(MenuCommand command)
    {
        switch (command)
        {
            case MenuCommand::Restart: restart(); break;
            case MenuCommand::Quit: m_wantsQuit = true; break;
            case MenuCommand::Grimoire:
                if (m_game.isLost() || m_titleOpen)
                {
                    cancelGesture();
                    m_grimoireOpen = true;
                    m_grimoirePage = 0;
                }
                break;
            case MenuCommand::Back: closeGrimoire(); break;
            case MenuCommand::Previous:
                if (m_grimoirePage > 0) --m_grimoirePage;
                break;
            case MenuCommand::Next:
                if (m_grimoirePage + 1 < grimoireEntries().size()) ++m_grimoirePage;
                break;
        }
    }

    void GameView::closeGrimoire()
    {
        cancelGesture();
        m_grimoireOpen = false;
    }

    void GameView::renderButtons(ftxui::Screen& screen)
    {
        for (const auto& button : m_buttons)
            Render::drawText(screen, button.bounds.position, button.label,
                !button.enabled ? Render::Color::GrayDark :
                m_pressedButton == button.command ? Render::Color::Yellow : Render::Color::Cyan);
        if (!m_game.isLost() && !m_titleOpen)
            Render::drawText(screen, {33, screen.dimy() - 1}, "Droit/Echap : annuler");
    }

    void GameView::renderSummary(ftxui::Screen& screen)
    {
        using namespace Render;
        const Rect panel{{(screen.dimx() - 50) / 2, (screen.dimy() - 12) / 2}, {50, 12}};
        fillRect(screen, panel, Color::Black);
        drawRect(screen, panel, Color::Red);
        const auto textAt = [&](int row, const std::string& value, Color color = Color::White)
        {
            drawText(screen, {panel.position.x + 2, panel.position.y + row}, value, color);
        };
        textAt(1, "PARTIE TERMINEE", Color::Red);
        textAt(3, "Monolithe detruit.");
        textAt(5, "Vague atteinte : " + std::to_string(m_game.getWaveNumber()));
        textAt(6, "Ennemis encore en vie : " + std::to_string(m_game.getAliveMonsterCount()));
        textAt(9, "Utilise les boutons en bas pour la suite.");
    }

    bool GameView::persistenceProblem() const
    {
        const auto loaded = m_progression.loadStatus();
        return m_reportPersistence && (!m_progression.isPersistent() || m_progression.hasUnsavedChanges() ||
            (loaded != Core::StoreStatus::Loaded && loaded != Core::StoreStatus::Missing));
    }

    void GameView::renderMainMenu(ftxui::Screen& screen)
    {
        using namespace Render;
        const Rect panel{{(screen.dimx() - 60) / 2, (screen.dimy() - 16) / 2}, {60, 16}};
        fillRect(screen, panel, Color::Black);
        drawRect(screen, panel, Color::Cyan);
        const auto textAt = [&](int row, const std::string& value, Color color = Color::White)
        {
            drawText(screen, {panel.position.x + 2, panel.position.y + row}, value.substr(0, 56), color);
        };
        textAt(1, "MAGETERM", Color::Yellow);
        textAt(3, "Defense du monolithe");
        textAt(5, "Jouer pour lancer une nouvelle partie.");
        textAt(7, "Grimoire : " + std::to_string(m_progression.discoveries().spells().size()) +
                  " sort(s), " + std::to_string(m_progression.discoveries().recipes().size()) + " recette(s).");
        textAt(9, "Clic court gauche : sort de base");
        textAt(10, "Maintenir gauche : dessiner un symbole");
        textAt(11, "Cercle : feu en zone, monolithe compris");
        if (persistenceProblem())
            textAt(14, "Progression non enregistree ; fichier conserve.", Color::Yellow);
        else
            textAt(14, "La partie attend ton clic sur Jouer.", Color::Cyan);
    }

    void GameView::syncProjection(Size terminal, float cellAspect)
    {
        setCellAspect(cellAspect);
        const auto previous = m_viewport.bounds();
        const bool wasReady = m_ready;
        m_viewport.layout(terminal, m_cellAspect);
        m_ready = m_viewport.isReady();
        const auto current = m_viewport.bounds();
        if (wasReady && (!m_ready || previous.position.x != current.position.x ||
            previous.position.y != current.position.y || previous.size.width != current.size.width ||
            previous.size.height != current.size.height || m_layoutAspect != m_cellAspect))
        {
            cancelGesture();
            m_centers.clear();
            m_hits.clear();
            m_effects.clear();
            m_trace.reset();
            m_lastRecognition.reset();
        }
        m_layoutAspect = m_cellAspect;
    }

    void GameView::render(ftxui::Screen& screen)
    {
        using namespace Render;
        if (!m_game.isLost() && !m_titleOpen)
            m_grimoireOpen = false;
        configureButtons({screen.dimx(), screen.dimy()});
        if (m_game.isLost() && !m_summaryVisible)
            cancelGesture();
        m_summaryVisible = m_game.isLost() && !isDestructionPlaying();
        syncProjection({screen.dimx(), screen.dimy()}, m_cellAspect);
        if (!m_ready)
        {
            drawText(screen, {0, 0}, "Agrandir le terminal : au moins 64 x 22.", Color::Yellow);
            drawText(screen, {0, 1}, "Quitter : bouton en bas ou Q / Echap.");
            renderButtons(screen);
            return;
        }
        if (m_titleOpen)
        {
            if (m_grimoireOpen)
                renderGrimoire(screen);
            else
                renderMainMenu(screen);
            renderButtons(screen);
            return;
        }
        const auto arena = m_viewport.bounds();
        if (m_layoutWave != m_game.getWaveNumber() || m_centers.empty())
        {
            m_centers.clear();
            m_layoutWave = m_game.getWaveNumber();
            m_compact = arena.size.height < 23 || arena.size.width < 33;
        }
        layoutMonsters();
        const auto textAt = [&](int row, const std::string& value, Color color = Color::White)
        {
            drawText(screen, {1, row}, value, color);
        };
        const auto& monolithe = m_game.getMonolithe();
        textAt(0, "MageTerm - defense du monolithe", Color::Cyan);
        textAt(1, "Monolithe : " + health(monolithe) + " PV | Vague : " +
               std::to_string(m_game.getWaveNumber()) + " | Ennemis : " +
               std::to_string(m_game.getAliveMonsterCount()), Color::Cyan);
        if (const auto* selected = m_game.getSelectedMonster())
            textAt(2, "Cible : monstre - " + health(*selected) + " PV", Color::Yellow);
        else
            textAt(2, "Cible : aucune");
        if (persistenceProblem())
            textAt(3, "Progression non enregistree ; fichier existant conserve.", Color::Yellow);

        drawRect(screen, arena, Color::GrayLight);
        m_effects.draw(screen, Plane::Zone);
        if (m_trace && m_trace->embers && !m_compact && !m_input.hasGesture())
        {
            // Fixed embers below the entities: positions depend on the cell only, 8 at most.
            const auto& area = *m_trace->embers;
            int embers = 0;
            const int top = int(std::floor((area.center().y - area.radiusY()) / m_cellAspect));
            const int bottom = int(std::ceil((area.center().y + area.radiusY()) / m_cellAspect));
            const int left = int(std::floor(area.center().x - area.radiusX()));
            const int right = int(std::ceil(area.center().x + area.radiusX()));
            for (int y = top + 1; y < bottom && embers < 8; ++y)
                for (int x = left + 1; x < right && embers < 8; ++x)
                    if ((3 * x + 5 * y) % 11 == 0 && area.contains({float(x), float(y) * m_cellAspect}) &&
                        Render::contains({{arena.position.x + 1, arena.position.y + 1},
                                          {arena.size.width - 2, arena.size.height - 2}}, {x, y}))
                    {
                        drawChar(screen, {x, y}, embers % 2 ? '.' : '*', fireColor);
                        ++embers;
                    }
        }
        const auto monolithePosition = toScreen(monolithe.getPosition());
        m_effects.draw(screen, Plane::Point);
        // docs/EFFECTS.md 5.5: a destroyed monolith turns its # into x after the flash.
        drawSprite(screen, {monolithePosition.x - 2, monolithePosition.y - 1},
                   monolithe.isAlive() || isFlashing(monolithe) ? monolitheSprite : destroyedMonolitheSprite,
                   isFlashing(monolithe) ? Color::White : !monolithe.isAlive() ? Color::GrayDark : Color::Cyan);
        if (!m_compact)
            drawText(screen, {monolithePosition.x - 4, monolithePosition.y + 2}, "MONOLITHE");

        for (const auto& monster : m_game.getMonsters())
        {
            if (!monster->isAlive())
                continue;
            const auto position = displayedCenter(*monster);
            const bool selected = monster.get() == m_game.getSelectedMonster();
            // Selection is the yellow frame or brackets only: the monster itself stays red.
            const auto color = isFlashing(*monster) ? Color::White : Color::Red;
            if (m_compact)
            {
                drawChar(screen, position, 'm', color);
                if (selected)
                {
                    drawChar(screen, {position.x - 1, position.y}, '[', Color::Yellow);
                    drawChar(screen, {position.x + 1, position.y}, ']', Color::Yellow);
                }
            }
            else
            {
                if (selected)
                    drawRect(screen, monsterBounds(position), Color::Yellow);
                drawProgressBar(screen, {position.x - 2, position.y - 3}, 5,
                                monster->getLife() / monster->getMaxLife(), Color::Green);
                drawSprite(screen, {position.x - 2, position.y - 1}, monsterSprite, color);
            }
        }
        renderStatuses(screen);
        m_effects.draw(screen, Plane::Status);
        renderNumbers(screen);
        m_effects.draw(screen, Plane::Number);

        const auto drawTrace = [&](const Input::Drawing& drawing, char glyph, Color color)
        {
            for (const auto& stroke : drawing)
            {
                for (std::size_t i = 0; i < stroke.size(); ++i)
                {
                    const Position point{int(std::lround(stroke[i].x)),
                                         int(std::lround(stroke[i].y / m_cellAspect))};
                    if (i == 0)
                        drawChar(screen, point, glyph, color);
                    else
                        drawLine(screen,
                            {int(std::lround(stroke[i - 1].x)),
                             int(std::lround(stroke[i - 1].y / m_cellAspect))}, point, glyph, color);
                }
            }
        };
        if (m_input.hasGesture())
            drawTrace(m_input.drawing(), '*', Color::White);
        else if (m_trace)
        {
            const bool fading = m_trace->age >= m_trace->fadeAt;
            const bool alternate = m_trace->flicker && int(m_trace->age / flickerPeriod) % 2 == 1;
            drawTrace(m_trace->drawing, fading ? '.' : m_trace->glyph,
                      fading ? Color::GrayDark : alternate ? *m_trace->flicker : m_trace->color);
        }

        const int statusRow = screen.dimy() - 3;
        const auto countdown = "Vague terminee ! Prochaine dans " +
            std::to_string(int(std::ceil(m_game.getNextWaveIn()))) + " s.";
        if (m_game.isLost())
            textAt(statusRow, "Recommencer, consulter le Grimoire ou Quitter.", Color::Red);
        else if (m_game.isWaveCleared() && !m_trace && m_hits.empty())
            textAt(statusRow, countdown, Color::Green);
        else if (m_input.hasGesture())
            textAt(statusRow, m_input.isPressed() ? "Dessin en cours..." : "Autre trait possible ; reconnaissance apres 500 ms.", Color::Cyan);
        else
            textAt(statusRow, m_message, m_messageColor);
        // The result of the last attempt stays visible while its effect lasts, above the countdown.
        if (m_game.isLost() || !m_game.isWaveCleared() || (!m_trace && m_hits.empty()))
            textAt(statusRow + 1, m_game.isLost() ? "Choisir un bouton avec le clic gauche." :
               m_game.getWaveNumber() == 1 && m_game.isWaveCleared() &&
               m_progression.runSpells().contains("water.triangle")
                   ? "Soutien Eau obtenu : triangle ferme."
                   : "Gauche : clic = sort ; maintenir/deplacer = dessin");
        else
            textAt(statusRow + 1, countdown, Color::Green);
        if (m_grimoireOpen)
            renderGrimoire(screen);
        else if (m_summaryVisible)
            renderSummary(screen);
        renderButtons(screen);
    }

    bool GameView::onMouse(const ftxui::Mouse& mouse, Input::LeftGestureInput::TimePoint now)
    {
        // A release can arrive after the simulation ends but before the summary is drawn.
        if (m_game.isLost() && !m_summaryVisible)
        {
            cancelGesture();
            m_buttonBlocked |= mouse.button == ftxui::Mouse::Left && mouse.motion == ftxui::Mouse::Pressed;
        }
        if (mouse.button == ftxui::Mouse::Right && mouse.motion == ftxui::Mouse::Pressed)
            return cancelGesture();
        if (!m_focused)
            return false;
        const bool released = mouse.motion == ftxui::Mouse::Released &&
            (mouse.button == ftxui::Mouse::Left || mouse.button == ftxui::Mouse::None);
        const Input::Point point{float(mouse.x), float(mouse.y) * m_cellAspect};
        if (m_buttonBlocked)
        {
            if (released)
            {
                m_buttonBlocked = false;
                // Clear the gesture guard too, without generating a click.
                process(m_input.pointerUp(point, now));
            }
            return true;
        }
        if (m_pressedButton)
        {
            const auto command = *m_pressedButton;
            const bool overSameButton = mouse.x == m_buttonOrigin.x && mouse.y == m_buttonOrigin.y &&
                buttonAt({mouse.x, mouse.y}) == command;
            if (released)
            {
                m_pressedButton.reset();
                if (overSameButton)
                {
                    activate(command);
                }
            }
            else if (mouse.button == ftxui::Mouse::Left && mouse.motion == ftxui::Mouse::Pressed && !overSameButton)
            {
                m_pressedButton.reset();
                m_buttonBlocked = true;
            }
            return true;
        }
        const bool pressed = mouse.button == ftxui::Mouse::Left && mouse.motion == ftxui::Mouse::Pressed;
        if (pressed)
        {
            if (const auto command = buttonAt({mouse.x, mouse.y}))
            {
                if (m_input.isPressed())
                {
                    cancelGesture(); // Dragging ink over a button must not activate it.
                    m_buttonBlocked = true;
                }
                else
                {
                    cancelGesture();
                    m_buttonOrigin = {mouse.x, mouse.y};
                    m_pressedButton = command;
                }
                return true;
            }
        }
        if (m_game.isLost() || m_titleOpen)
        {
            m_buttonBlocked |= pressed;
            if (released)
                process(m_input.pointerUp(point, now));
            return true;
        }
        const auto arena = m_viewport.bounds();
        const bool inside = m_ready && Render::contains(
            {{arena.position.x + 1, arena.position.y + 1},
             {arena.size.width - 2, arena.size.height - 2}}, {mouse.x, mouse.y});
        if (!inside)
        {
            // FTXUI also reports a drag as another press.
            m_buttonBlocked |= pressed;
            if (m_input.isPressed())
                cancelGesture();
            if (released)
                process(m_input.pointerUp(point, now));
            return false;
        }
        if (released)
        {
            process(m_input.pointerUp(point, now));
            return true;
        }
        if (mouse.button != ftxui::Mouse::Left || mouse.motion != ftxui::Mouse::Pressed)
            return false;
        if (m_input.isPressed())
            m_input.pointerMove(point, now);
        else
            process(m_input.pointerDown(point, now));
        return true;
    }

    void GameView::click(Position mouse)
    {
        const Input::Drawing cell{{{float(mouse.x), float(mouse.y) * m_cellAspect}}};
        if (!m_progression.runSpells().contains("basic"))
        {
            fail(cell, "Sort indisponible.");
            return;
        }
        Core::Monster* closest = nullptr;
        float closestDistance = 0.f;
        for (const auto& monster : m_game.getMonsters())
        {
            const auto position = displayedCenter(*monster);
            if (!monster->isAlive() || !Render::contains(monsterBounds(position), {mouse.x, mouse.y}))
                continue;
            const float dx = float(mouse.x - position.x);
            const float dy = float(mouse.y - position.y) * m_cellAspect;
            const float distance = dx * dx + dy * dy;
            if (!closest || distance < closestDistance)
            {
                closest = monster.get();
                closestDistance = distance;
            }
        }
        if (closest)
            m_game.selectMonster(closest);
        const auto* selected = m_game.getSelectedMonster();
        const float lifeBefore = selected ? selected->getLife() : 0.f;
        const auto target = selected ? displayedCenter(*selected) : Position{};
        if (m_game.castBasicSpell())
        {
            m_progression.onWaveCleared(m_game);
            // The banner announces the same amount as the arena number.
            const int amount = addHit(*selected, target, lifeBefore, true);
            report(amount > 0 ? "Sort de base : -" + std::to_string(amount) + " PV sur la cible."
                              : "Sort de base : aucun PV retire.", Render::Color::Green);
        }
        else
            fail(cell, "Aucune cible vivante selectionnee.");
    }

    void GameView::report(std::string message, Render::Color color)
    {
        m_message = std::move(message);
        m_messageColor = color;
    }

    void GameView::fail(Input::Drawing drawing, std::string message)
    {
        // A refusal never takes an element color: static x, then a dark dot.
        m_trace = Trace{std::move(drawing), 'x', Render::Color::RedLight, 0.45f, 0.6f};
        report(std::move(message), Render::Color::Red);
    }

    int GameView::addHit(const Core::Destructible& target, Position position, float lifeBefore, bool click,
                         std::optional<Marker> sign)
    {
        const float removed = std::max(0.f, lifeBefore - target.getLife());
        const auto rounded = [](float life) { return life > 0.f ? std::max(1, int(std::lround(life))) : 0; };
        const bool isMonolithe = &target == &m_game.getMonolithe();
        const bool killed = !target.isAlive();
        const auto previous = std::find_if(m_hits.begin(), m_hits.end(),
            [&](const Hit& hit) { return hit.target == &target; });
        const bool recent = previous != m_hits.end() && previous->age < hitCooldown;
        const float total = recent && !click ? previous->removed + removed : removed;
        // Too soon for another flash and number: the shown number takes the life
        // removed since it appeared. A killing hit always restarts, so that the
        // death and the destruction play in full.
        const auto marker = click ? std::optional{Marker{'+', Render::Color::White}} : sign;
        const bool dies = killed && !isMonolithe;
        // One point effect per hit keeps death and markers in impact order.
        const auto addPointEffect = [&]
        {
            if (dies || marker)
                m_effects.add(Plane::Point, dies ? deathDuration : markerDuration,
                    [this, &target, position, dies, marker](ftxui::Screen& screen, float age)
                    {
                        if (dies)
                            drawDeath(screen, position, age);
                        if (marker && age < markerDuration)
                            drawMarkers(screen, target, position, *marker, age);
                    }, &target);
        };
        if (recent && !click && !killed)
        {
            previous->removed = total;
            addPointEffect(); // A spell still shows its sign.
            return rounded(removed);
        }
        if (previous != m_hits.end())
            m_hits.erase(previous);
        m_hits.push_back({&target, position, total, killed});
        if (isMonolithe && !recent)
            m_effects.add(Plane::Zone, alertDuration, [this](ftxui::Screen& screen, float)
                { Render::drawRect(screen, m_viewport.bounds(), Render::Color::RedLight); });
        addPointEffect();
        return rounded(removed);
    }

    void GameView::showMonolitheDamage(std::optional<Marker> sign)
    {
        // Monster attacks, burn pulses and area spells all show through here.
        const auto& monolithe = m_game.getMonolithe();
        const float before = std::exchange(m_monolitheLife, monolithe.getLife());
        if (monolithe.getLife() < before)
            addHit(monolithe, toScreen(monolithe.getPosition()), before, false, sign);
    }

    bool GameView::isSelectionOrHealthBar(Position cell) const
    {
        for (const auto& monster : m_game.getMonsters())
        {
            if (!monster->isAlive())
                continue;
            const auto p = displayedCenter(*monster);
            const bool selected = monster.get() == m_game.getSelectedMonster();
            if (m_compact)
            {
                if (selected && cell.y == p.y && std::abs(cell.x - p.x) == 1)
                    return true;
                continue;
            }
            if (cell.y == p.y - 3 && std::abs(cell.x - p.x) <= 2)
                return true;
            const auto frame = monsterBounds(p);
            if (selected && Render::contains(frame, cell) &&
                (cell.x == frame.position.x || cell.x == frame.position.x + frame.size.width - 1 ||
                 cell.y == frame.position.y || cell.y == frame.position.y + frame.size.height - 1))
                return true;
        }
        return false;
    }

    bool GameView::isFlashing(const Core::Destructible& target) const
    {
        return std::any_of(m_hits.begin(), m_hits.end(),
            [&](const Hit& hit) { return hit.target == &target && hit.age < flashDuration; });
    }

    bool GameView::isDestructionPlaying() const
    {
        const auto* monolithe = &m_game.getMonolithe();
        return std::any_of(m_hits.begin(), m_hits.end(), [&](const Hit& hit)
            { return hit.target == monolithe && hit.killed && hit.age < destructionDuration; });
    }

    void GameView::renderNumbers(ftxui::Screen& screen)
    {
        using namespace Render;
        const auto arena = m_viewport.bounds();
        const Rect inside{{arena.position.x + 1, arena.position.y + 1},
                          {arena.size.width - 2, arena.size.height - 2}};
        const auto& monolithe = m_game.getMonolithe();
        for (auto& hit : m_hits)
        {
            // Follow a living target; a dead one keeps its last displayed position.
            const bool isMonolithe = hit.target == &monolithe;
            if (isMonolithe)
                hit.position = toScreen(monolithe.getPosition());
            for (const auto& monster : m_game.getMonsters())
                if (monster.get() == hit.target && monster->isAlive())
                    hit.position = displayedCenter(*monster);
            const auto p = hit.position;
            if (hit.removed <= 0.f)
                continue;
            const auto text = "-" + std::to_string(std::max(1, int(std::lround(hit.removed))));
            const int low = isMonolithe ? p.y - 2 : m_compact ? p.y - 1 : p.y - 4;
            const Position nominal{p.x - int(text.size() - 1) / 2, hit.age < 0.35f ? low : low - 1};
            const auto color = hit.age >= 0.6f ? Color::GrayDark : isMonolithe ? Color::RedLight : Color::White;
            // A number is shown whole, inside the arena, and never covers a selection
            // or a health bar (R1): it slides sideways, then up, and is left out of
            // this frame if no spot fits.
            const auto free = [&](Position start)
            {
                for (int i = 0; i < int(text.size()); ++i)
                    if (const Position cell{start.x + i, start.y};
                        !contains(inside, cell) || isSelectionOrHealthBar(cell))
                        return false;
                return true;
            };
            std::optional<Position> spot;
            for (int up = 0; up <= 2 && !spot; ++up)
                for (const int dx : {0, -1, 1, -2, 2, -3, 3})
                    if (const Position start{nominal.x + dx, nominal.y - up}; free(start))
                    {
                        spot = start;
                        break;
                    }
            if (!spot)
                continue;
            for (std::size_t i = 0; i < text.size(); ++i)
                drawChar(screen, {spot->x + int(i), spot->y}, text[i], color);
        }
    }

    void GameView::drawMarkers(ftxui::Screen& screen, const Core::Destructible& target, Position p,
                               const Marker& marker, float age) const
    {
        using namespace Render;
        if (m_compact)
            return;
        // Follow a living target; a dead one keeps its last displayed position.
        for (const auto& monster : m_game.getMonsters())
            if (monster.get() == &target && monster->isAlive())
                p = displayedCenter(*monster);
        const auto arena = m_viewport.bounds();
        const Rect inside{{arena.position.x + 1, arena.position.y + 1},
                          {arena.size.width - 2, arena.size.height - 2}};
        // Markers sit two cells aside: beside a monster's eyes, inside its selection
        // frame. Drawn under the entities, the monolith sprite covers its left one.
        const bool lit = age < flashDuration;
        for (const int dx : {-2, 2})
            if (contains(inside, {p.x + dx, p.y})) // Never over the arena frame.
                drawChar(screen, {p.x + dx, p.y}, lit ? marker.glyph : '.', lit ? marker.color : Color::GrayDark);
    }

    void GameView::drawDeath(ftxui::Screen& screen, Position p, float age) const
    {
        using namespace Render;
        // Death at the last displayed position: flash, then x, then dot.
        const char glyph = age < flashDuration ? 0 : age < 0.25f ? 'x' : '.';
        const auto color = glyph == 0 ? Color::White : glyph == 'x' ? Color::GrayLight : Color::GrayDark;
        if (m_compact)
            drawChar(screen, p, glyph ? glyph : 'm', color);
        else
            for (int y = 0; y < int(monsterSprite.size()); ++y)
                for (int x = 0; x < int(monsterSprite[y].size()); ++x)
                    if (monsterSprite[y][x] != ' ')
                        drawChar(screen, {p.x - 2 + x, p.y - 1 + y}, glyph ? glyph : monsterSprite[y][x], color);
    }

    void GameView::renderStatuses(ftxui::Screen& screen)
    {
        const auto arena = m_viewport.bounds();
        const Rect inside{{arena.position.x + 1, arena.position.y + 1},
                          {arena.size.width - 2, arena.size.height - 2}};
        // Right of the health bar, of [m] in compact mode, of the monolith sprite.
        // A mark only takes a blank cell: it never hides a glyph, a bar or a selection.
        const auto mark = [&](const Core::Destructible& entity, Position p)
        {
            if (!entity.isBurning() || !Render::contains(inside, p) || screen.PixelAt(p.x, p.y).character != " ")
                return;
            const bool light = int(entity.getBurnAge() / burnFlickerPeriod) % 2 == 1;
            Render::drawChar(screen, p, '^', light ? fireFlicker : fireColor);
        };
        const auto& monolithe = m_game.getMonolithe();
        const auto center = toScreen(monolithe.getPosition());
        mark(monolithe, {center.x + 2, center.y - 1});
        for (const auto& monster : m_game.getMonsters())
        {
            const auto p = displayedCenter(*monster);
            mark(*monster, m_compact ? Position{p.x + 2, p.y} : Position{p.x + 3, p.y - 3});
        }
    }

    void GameView::showBurnPulses()
    {
        // Each pulse flashes its monster and shows the life it removed; a lethal
        // one plays the usual death at the last displayed position.
        for (const auto& pulse : m_game.takeBurnPulses())
        {
            // A monolith pulse is part of showMonolitheDamage.
            for (const auto& monster : m_game.getMonsters())
                if (monster.get() == pulse.target)
                    addHit(*monster, displayedCenter(*monster), monster->getLife() + pulse.damage, false);
        }
    }

    void GameView::process(std::optional<Input::LeftInputAction> action)
    {
        using Render::Color;
        if (!action)
            return;
        m_trace.reset();
        if (const auto* tap = std::get_if<Input::Click>(&*action))
        {
            m_lastRecognition.reset();
            click({int(std::lround(tap->position.x)), int(std::lround(tap->position.y / m_cellAspect))});
            return;
        }
        m_lastRecognition = std::move(std::get<Input::SymbolResult>(*action));
        const auto& drawing = m_lastRecognition->drawing;
        if (!m_lastRecognition->match)
        {
            fail(drawing, "Symbole non reconnu. Dessine plus grand ou recommence.");
            return;
        }
        // Records life before an area cast so each hit target gets a flash and its real number.
        struct Target { Core::Destructible* entity; Position position; float life; };
        const auto showHits = [&](const std::vector<Target>& targets, const Marker& sign)
        {
            for (const auto& target : targets)
                addHit(*target.entity, target.position, target.life, false, sign);
        };
        if (m_lastRecognition->match->name == "triangle" && m_catalog.findSpell("water.triangle"))
        {
            if (!m_progression.runSpells().contains("water.triangle"))
            {
                fail(drawing, "Sort indisponible.");
                return;
            }
            const auto area = Input::TriangleArea::fromDrawing(drawing, m_input.inputCell());
            if (!area || m_game.isLost())
            {
                fail(drawing, "Zone d eau invalide.");
                return;
            }
            // Project simulation centers without cell rounding or sprite separation.
            // The game decides which candidates are frozen and which take the hit.
            const auto origin = toScreen(Core::Arena::center);
            std::vector<const Core::Monster*> candidates;
            std::vector<Target> inside;
            for (const auto& monster : m_game.getMonsters())
            {
                const auto x = origin.x + (monster->centerX() - Core::Arena::center.x) * m_viewport.scaleX();
                const auto y = origin.y + (monster->centerY() - Core::Arena::center.y) * m_viewport.scaleY();
                if (monster->isAlive() && area->contains({float(x), float(y * m_cellAspect)}))
                {
                    candidates.push_back(monster.get());
                    inside.push_back({monster.get(), displayedCenter(*monster), monster->getLife()});
                }
            }
            const auto result = m_game.castWaterSupport(candidates);
            const auto& frozen = result.frozen;
            const auto touched = result.touched;
            std::vector<Target> hits;
            for (const auto* monster : result.firstTouches)
                hits.push_back(*std::find_if(inside.begin(), inside.end(),
                    [monster](const Target& target) { return target.entity == monster; }));
            m_progression.onWaveCleared(m_game);
            if (frozen.empty())
            {
                m_trace = Trace{drawing, '*', Color::BlueLight, 0.45f, 0.45f};
                report("Soutien Eau : aucune cible.", Color::Yellow);
                return;
            }
            if (touched > 0)
                showHits(hits, {'o', Color::BlueLight});
            const auto frozenAlive = std::count_if(frozen.begin(), frozen.end(),
                [](const Core::Monster* monster) { return monster->isAlive(); });
            m_trace = Trace{drawing, '*', Color::BlueLight, 1.2f, 1.2f};
            report("Soutien Eau : " + std::to_string(frozenAlive) + " monstre(s) gele(s), "
                + std::to_string(touched) + " touche(s).", Color::Green);
            return;
        }
        const auto effect = m_circleSpells.find(m_lastRecognition->match->name);
        if (effect == m_circleSpells.end())
        {
            // Diagnostic symbol: recognised, without effect.
            m_trace = Trace{drawing, '*', Color::GrayLight, 0.9f, 1.2f};
            report("Symbole reconnu : " + m_symbolLabels.at(m_lastRecognition->match->name) + " (test, sans effet).");
            return;
        }
        const auto& definition = *effect->second;
        if (!m_progression.runSpells().contains(definition.id))
        {
            fail(drawing, "Sort indisponible.");
            return;
        }
        const auto area = Input::CircleArea::fromDrawing(drawing);
        if (!area)
        {
            fail(drawing, "Zone de feu invalide.");
            return;
        }
        std::vector<Core::Destructible*> targets;
        std::vector<Target> hits;
        std::optional<Marker> monolitheSign;
        const Marker fireSign{'^', fireColor};
        for (const auto& monster : m_game.getMonsters())
        {
            const auto position = displayedCenter(*monster);
            if (monster->isAlive() && area->contains({float(position.x), float(position.y) * m_cellAspect}))
            {
                targets.push_back(monster.get());
                hits.push_back({monster.get(), position, monster->getLife()});
            }
        }
        auto& monolithe = m_game.getMonolithe();
        const auto center = toScreen(monolithe.getPosition());
        if (area->contains({float(center.x), float(center.y) * m_cellAspect}))
        {
            targets.push_back(&monolithe);
            monolitheSign = fireSign;
        }
        const auto spell = definition.circleDamage->makeSpell(m_lastRecognition->drawingDuration);
        const auto count = m_game.castAreaSpell(spell, targets);
        showMonolitheDamage(monolitheSign);
        m_progression.onWaveCleared(m_game);
        Input::Stroke ring;
        for (int i = 0; i <= 64; ++i)
        {
            const float angle = 2.f * std::numbers::pi_v<float> * i / 64.f;
            ring.push_back({area->center().x + area->radiusX() * std::cos(angle),
                            area->center().y + area->radiusY() * std::sin(angle)});
        }
        if (count == 0)
        {
            m_trace = Trace{{ring}, '*', fireColor, 0.45f, 0.45f, 0.f, std::nullopt, fireFlicker};
            report(definition.label + " : aucune cible.", Color::Yellow);
            return;
        }
        showHits(hits, fireSign);
        m_trace = Trace{{ring}, '*', fireColor, 1.2f, 1.2f, 0.f, area, fireFlicker};
        report(definition.label + " : " + std::to_string(count) + (count == 1 ? " cible." : " cibles."), Color::Green);
    }

    bool GameView::cancelGesture()
    {
        const bool held = hasHeldInput();
        auto drawing = m_input.hasGesture() ? std::optional{m_input.drawing()} : std::nullopt;
        const bool active = m_input.cancel() || m_pressedButton.has_value();
        m_pressedButton.reset();
        m_buttonBlocked |= held;
        m_lastRecognition.reset();
        m_trace.reset();
        // A cancelled stroke fades out without an x.
        if (drawing)
            m_trace = Trace{std::move(*drawing), '.', Render::Color::GrayDark, 0.f, 0.3f};
        if (active)
            report("Geste annule.", Render::Color::GrayLight);
        return active;
    }

    void GameView::setFocused(bool focused)
    {
        m_focused = focused;
        if (!focused)
            cancelGesture();
        else
        {
            m_input.reset();
            m_buttonBlocked = false;
            m_pressedButton.reset();
        }
    }

    void GameView::onUpdate(float deltaTime, Input::LeftGestureInput::TimePoint now)
    {
        // Age existing feedback first: an outcome produced by this update starts at zero.
        if (m_trace && (m_trace->age += deltaTime) >= m_trace->duration)
            m_trace.reset();
        for (auto& hit : m_hits)
            hit.age += deltaTime;
        std::erase_if(m_hits, [](const Hit& hit) { return hit.age >= hitDuration; });
        m_effects.advance(deltaTime);
        showBurnPulses();
        showMonolitheDamage();
        if (m_focused && !m_game.isLost() && !m_titleOpen)
            process(m_input.update(now));
        if (!m_titleOpen)
            m_progression.onWaveCleared(m_game);
    }

    void GameView::restart()
    {
        m_centers.clear();
        m_game.reset();
        m_monolitheLife = m_game.getMonolithe().getLife();
        cancelGesture();
        m_summaryVisible = false;
        m_titleOpen = false;
        m_grimoireOpen = false;
        m_grimoirePage = 0;
        m_wantsQuit = false;
        beginRun();
        m_hits.clear();
        m_effects.clear();
        m_trace.reset();
        report("Clique sur le monstre pour lancer le sort de base.");
    }
}
