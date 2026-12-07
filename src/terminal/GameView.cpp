#include "GameView.hpp"
#include "../rendering/RenderHelper.hpp"

#include <ftxui/component/mouse.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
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

        std::string health(const Core::Destructible& entity)
        {
            return std::to_string(int(entity.getLife())) + "/" +
                   std::to_string(int(entity.getMaxLife()));
        }
    }

    GameView::GameView(Core::Game& game, const Core::SpellCatalog& catalog) : m_game(game)
    {
        catalog.registerSymbols(m_input);
        for (const auto& symbol : catalog.symbols())
            m_symbolLabels.emplace(symbol.id, symbol.label);
        for (const auto& spell : catalog.spells())
            if (spell.symbol && spell.circleDamage)
                m_circleEffects.emplace(*spell.symbol, *spell.circleDamage);
    }

    Position GameView::toScreen(Position world) const
    {
        return m_viewport.toScreen(world);
    }

    Position GameView::monsterToScreen(Position world) const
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
        return command == MenuCommand::Restart ? m_restartButton : m_quitButton;
    }

    std::optional<GameView::MenuCommand> GameView::buttonAt(Position position) const
    {
        for (const auto command : {MenuCommand::Restart, MenuCommand::Quit})
            if (Render::contains(getButtonBounds(command), position))
                return command;
        return std::nullopt;
    }

    void GameView::renderButtons(ftxui::Screen& screen)
    {
        if (m_restartButton.size.width == 0)
            return;
        Render::drawText(screen, m_restartButton.position, "[ Recommencer ]",
                        m_pressedButton == MenuCommand::Restart ? Render::Color::Yellow : Render::Color::Cyan);
        Render::drawText(screen, m_quitButton.position, "[ Quitter ]",
                        m_pressedButton == MenuCommand::Quit ? Render::Color::Yellow : Render::Color::Cyan);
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

    void GameView::render(ftxui::Screen& screen)
    {
        using namespace Render;
        const Rect restartButton = screen.dimx() >= 32 && screen.dimy() >= 3
            ? Rect{{1, screen.dimy() - 1}, {15, 1}} : Rect{};
        const Rect quitButton = screen.dimx() >= 32 && screen.dimy() >= 3
            ? Rect{{19, screen.dimy() - 1}, {11, 1}} : Rect{};
        if (m_pressedButton && (restartButton.position.y != m_restartButton.position.y ||
            restartButton.size.width != m_restartButton.size.width))
            cancelGesture();
        m_restartButton = restartButton;
        m_quitButton = quitButton;
        if (m_game.isLost() && !m_summaryVisible)
            cancelGesture();
        m_summaryVisible = m_game.isLost();
        const auto previous = m_viewport.bounds();
        const bool wasReady = m_ready;
        m_viewport.layout({screen.dimx(), screen.dimy()}, m_cellAspect);
        m_ready = m_viewport.isReady();
        const auto current = m_viewport.bounds();
        if (wasReady && (!m_ready || previous.position.x != current.position.x ||
            previous.position.y != current.position.y || previous.size.width != current.size.width ||
            previous.size.height != current.size.height || m_layoutAspect != m_cellAspect))
        {
            cancelGesture();
            m_lastRecognition.reset();
        }
        m_layoutAspect = m_cellAspect;
        if (!m_ready)
        {
            drawText(screen, {0, 0}, "Agrandir le terminal : au moins 64 x 22.", Color::Yellow);
            drawText(screen, {0, 1}, "Quitter : bouton en bas ou Q / Echap.");
            renderButtons(screen);
            return;
        }
        const auto arena = m_viewport.bounds();
        m_compact = arena.size.height < 23 || arena.size.width < 33;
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

        drawRect(screen, arena);
        const auto monolithePosition = toScreen(monolithe.getPosition());
        if (m_spellTarget)
            drawLine(screen, monolithePosition, monsterToScreen(*m_spellTarget), '*', Color::Yellow);
        drawSprite(screen, {monolithePosition.x - 2, monolithePosition.y - 1},
                   monolitheSprite, monolithe.isAlive() ? Color::Cyan : Color::GrayDark);
        if (!m_compact)
            drawText(screen, {monolithePosition.x - 4, monolithePosition.y + 2}, "MONOLITHE");

        for (const auto& monster : m_game.getMonsters())
        {
            if (!monster->isAlive())
                continue;
            const auto position = monsterToScreen(monster->getPosition());
            const bool selected = monster.get() == m_game.getSelectedMonster();
            if (m_compact)
            {
                drawChar(screen, position, 'm', selected ? Color::Yellow : Color::Red);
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
                drawSprite(screen, {position.x - 2, position.y - 1}, monsterSprite,
                           selected ? Color::Yellow : Color::Red);
            }
        }

        const auto drawTrace = [&](const Input::Drawing& drawing, Color color)
        {
            for (const auto& stroke : drawing)
            {
                for (std::size_t i = 0; i < stroke.size(); ++i)
                {
                    const Position point{int(std::lround(stroke[i].x)),
                                         int(std::lround(stroke[i].y / m_cellAspect))};
                    if (i == 0)
                        drawChar(screen, point, '*', color);
                    else
                        drawLine(screen,
                            {int(std::lround(stroke[i - 1].x)),
                             int(std::lround(stroke[i - 1].y / m_cellAspect))}, point, '*', color);
                }
            }
        };
        if (m_input.hasGesture())
            drawTrace(m_input.drawing(), Color::Cyan);
        else if (m_lastRecognition && m_traceTime > 0.f)
        {
            if (m_fireArea)
            {
                Input::Stroke ring;
                const auto center = m_fireArea->center();
                for (int i = 0; i <= 64; ++i)
                {
                    const float angle = 2.f * std::numbers::pi_v<float> * i / 64.f;
                    ring.push_back({center.x + m_fireArea->radiusX() * std::cos(angle),
                                    center.y + m_fireArea->radiusY() * std::sin(angle)});
                }
                drawTrace({ring}, Color::Red);
            }
            else
                drawTrace(m_lastRecognition->drawing, m_lastRecognition->match ? Color::Green : Color::Red);
        }

        const int statusRow = screen.dimy() - 3;
        if (m_game.isLost())
            textAt(statusRow, "Clique sur Recommencer ou Quitter.", Color::Red);
        else if (m_game.isWaveCleared())
            textAt(statusRow, "Vague terminee ! Prochaine dans " +
                   std::to_string(int(std::ceil(m_game.getNextWaveIn()))) + " s.", Color::Green);
        else if (m_input.hasGesture())
            textAt(statusRow, m_input.isPressed() ? "Dessin en cours..." : "Autre trait possible ; reconnaissance apres 500 ms.", Color::Cyan);
        else
            textAt(statusRow, m_message);
        textAt(statusRow + 1, "Gauche : clic = sort ; maintenir/deplacer = dessin");
        if (m_summaryVisible)
            renderSummary(screen);
        renderButtons(screen);
    }

    bool GameView::onMouse(const ftxui::Mouse& mouse, Input::LeftGestureInput::TimePoint now)
    {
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
            const bool overSameButton = buttonAt({mouse.x, mouse.y}) == command;
            if (released)
            {
                m_pressedButton.reset();
                if (overSameButton)
                {
                    if (command == MenuCommand::Restart)
                        restart();
                    else
                        m_wantsQuit = true;
                }
            }
            else if (mouse.button == ftxui::Mouse::Left && mouse.motion == ftxui::Mouse::Pressed && !overSameButton)
            {
                m_pressedButton.reset();
                m_buttonBlocked = true;
            }
            return true;
        }
        if (mouse.button == ftxui::Mouse::Left && mouse.motion == ftxui::Mouse::Pressed)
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
                    m_pressedButton = command;
                }
                return true;
            }
        }
        if (m_game.isLost())
        {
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
            m_input.pointerMove(point);
        else
            process(m_input.pointerDown(point, now));
        return true;
    }

    void GameView::click(Position mouse)
    {
        Core::Monster* closest = nullptr;
        float closestDistance = 0.f;
        for (const auto& monster : m_game.getMonsters())
        {
            const auto position = monsterToScreen(monster->getPosition());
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
        const auto target = selected ? std::optional{selected->getPosition()} : std::nullopt;
        if (m_game.castBasicSpell())
        {
            m_spellTarget = target;
            m_spellTime = 0.12f;
            m_message = "Sort de base : -20 PV sur la cible.";
        }
        else
            m_message = "Aucune cible vivante selectionnee.";
    }

    void GameView::process(std::optional<Input::LeftInputAction> action)
    {
        if (!action)
            return;
        m_fireArea.reset();
        if (const auto* tap = std::get_if<Input::Click>(&*action))
        {
            m_lastRecognition.reset();
            click({int(std::lround(tap->position.x)), int(std::lround(tap->position.y / m_cellAspect))});
        }
        else
        {
            m_lastRecognition = std::move(std::get<Input::SymbolResult>(*action));
            m_traceTime = 1.2f;
            m_message = m_lastRecognition->match
                ? "Symbole reconnu : " + m_symbolLabels.at(m_lastRecognition->match->name) + " (test, sans effet)."
                : "Symbole non reconnu. Dessine plus grand ou recommence.";
            if (m_lastRecognition->match)
            {
                const auto effect = m_circleEffects.find(m_lastRecognition->match->name);
                if (effect != m_circleEffects.end())
                {
                    m_fireArea = Input::CircleArea::fromDrawing(m_lastRecognition->drawing);
                    if (!m_fireArea)
                    {
                        m_message = "Zone de feu invalide.";
                        return;
                    }
                    std::vector<Core::Destructible*> targets;
                    for (const auto& monster : m_game.getMonsters())
                    {
                        const auto position = monsterToScreen(monster->getPosition());
                        if (monster->isAlive() && m_fireArea->contains(
                                {float(position.x), float(position.y) * m_cellAspect}))
                            targets.push_back(monster.get());
                    }
                    const auto monolithe = toScreen(m_game.getMonolithe().getPosition());
                    if (m_fireArea->contains({float(monolithe.x), float(monolithe.y) * m_cellAspect}))
                        targets.push_back(&m_game.getMonolithe());
                    const Core::Spell spell{effect->second.damage, effect->second.manaCost};
                    const auto hits = m_game.castAreaSpell(spell, targets);
                    m_message = "Cercle de feu : " + std::to_string(hits) + " cible(s) touchee(s).";
                }
            }
        }
    }

    bool GameView::cancelGesture()
    {
        const bool held = m_input.isPressed() || m_pressedButton.has_value();
        const bool active = m_input.cancel() || m_pressedButton.has_value();
        m_pressedButton.reset();
        m_buttonBlocked |= held;
        m_lastRecognition.reset();
        m_fireArea.reset();
        m_traceTime = 0.f;
        if (active)
            m_message = "Dessin annule.";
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
        if (m_focused && !m_game.isLost())
            process(m_input.update(now));
        m_traceTime = std::max(0.f, m_traceTime - deltaTime);
        m_spellTime = std::max(0.f, m_spellTime - deltaTime);
        if (m_spellTime == 0.f)
            m_spellTarget.reset();
    }

    void GameView::restart()
    {
        m_game.reset();
        m_buttonBlocked |= m_pressedButton.has_value();
        m_pressedButton.reset();
        m_summaryVisible = false;
        m_wantsQuit = false;
        m_input.cancel();
        m_lastRecognition.reset();
        m_fireArea.reset();
        m_traceTime = 0.f;
        m_spellTarget.reset();
        m_spellTime = 0.f;
        m_message = "Clique sur le monstre pour lancer le sort de base.";
    }
}
