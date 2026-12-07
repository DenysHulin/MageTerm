#include "GameView.hpp"
#include "../rendering/RenderHelper.hpp"

#include <ftxui/component/mouse.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace Terminal
{
    namespace
    {
        constexpr int sceneWidth = 64;
        constexpr int sceneHeight = 22;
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

    Position GameView::toScreen(Position world) const
    {
        return {
            m_arena.position.x + 4 + int(std::lround(float(world.x) *
                float(m_arena.size.width - 9) / float(Core::Arena::size.width))),
            m_arena.position.y + 4 + int(std::lround(float(world.y) *
                float(m_arena.size.height - 9) / float(Core::Arena::size.height)))
        };
    }

    Rect GameView::monsterBounds(Position position) const
    {
        if (m_compact)
            return {{position.x - 1, position.y}, {3, 1}};
        return {{position.x - 3, position.y - 2}, {7, 5}};
    }

    void GameView::render(ftxui::Screen& screen)
    {
        using namespace Render;
        m_ready = screen.dimx() >= sceneWidth && screen.dimy() >= sceneHeight;
        if (!m_ready)
        {
            drawText(screen, {0, 0}, "Agrandir le terminal : 64 x 22 minimum.", Color::Yellow);
            drawText(screen, {0, 1}, "Q / Echap : quitter");
            return;
        }
        m_arena = {{1, 4}, {screen.dimx() - 2, screen.dimy() - 7}};
        m_compact = m_arena.size.height < 23;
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

        drawRect(screen, m_arena);
        const auto monolithePosition = toScreen(monolithe.getPosition());
        if (m_spellTarget)
            drawLine(screen, monolithePosition, toScreen(*m_spellTarget), '*', Color::Yellow);
        drawSprite(screen, {monolithePosition.x - 2, monolithePosition.y - 1},
                   monolitheSprite, monolithe.isAlive() ? Color::Cyan : Color::GrayDark);
        if (!m_compact)
            drawText(screen, {monolithePosition.x - 4, monolithePosition.y + 2}, "MONOLITHE");

        for (const auto& monster : m_game.getMonsters())
        {
            if (!monster->isAlive())
                continue;
            const auto position = toScreen(monster->getPosition());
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

        const int statusRow = screen.dimy() - 3;
        if (m_game.isLost())
            textAt(statusRow, "Monolithe detruit. R pour recommencer.", Color::Red);
        else if (m_game.isWaveCleared())
            textAt(statusRow, "Vague terminee ! Prochaine dans " +
                   std::to_string(int(std::ceil(m_game.getNextWaveIn()))) + " s.", Color::Green);
        else
            textAt(statusRow, m_message);
        textAt(statusRow + 1, "Clic gauche : selection / sort (20 degats)");
        textAt(statusRow + 2, "R : recommencer | Q / Echap : quitter");
    }

    bool GameView::onMouse(const ftxui::Mouse& mouse)
    {
        if (mouse.motion == ftxui::Mouse::Released &&
            (mouse.button == ftxui::Mouse::Left || mouse.button == ftxui::Mouse::None))
        {
            m_leftHeld = false;
            return true;
        }
        if (mouse.button != ftxui::Mouse::Left || mouse.motion != ftxui::Mouse::Pressed || m_leftHeld)
            return false;
        m_leftHeld = true; // Drag reports more Pressed events: one spell per click.
        if (!m_ready || !Render::contains(
                {{m_arena.position.x + 1, m_arena.position.y + 1},
                 {m_arena.size.width - 2, m_arena.size.height - 2}}, {mouse.x, mouse.y}))
            return false;

        for (const auto& monster : m_game.getMonsters())
        {
            const auto position = toScreen(monster->getPosition());
            if (monster->isAlive() && Render::contains(monsterBounds(position), {mouse.x, mouse.y}))
            {
                m_game.selectMonster(monster.get());
                break;
            }
        }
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
        return true;
    }

    void GameView::onUpdate(float deltaTime)
    {
        m_spellTime = std::max(0.f, m_spellTime - deltaTime);
        if (m_spellTime == 0.f)
            m_spellTarget.reset();
    }

    void GameView::restart()
    {
        m_game.reset();
        m_leftHeld = false;
        m_spellTarget.reset();
        m_spellTime = 0.f;
        m_message = "Clique sur le monstre pour lancer le sort de base.";
    }
}
