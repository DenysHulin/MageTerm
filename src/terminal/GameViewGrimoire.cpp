#include "GameView.hpp"
#include "../rendering/RenderHelper.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Terminal
{
    std::vector<GameView::GrimoireEntry> GameView::grimoireEntries() const
    {
        const auto& knowledge = m_progression.discoveries();
        std::vector<std::string> spells(knowledge.spells().begin(), knowledge.spells().end());
        std::vector<std::string> recipes(knowledge.recipes().begin(), knowledge.recipes().end());
        std::sort(spells.begin(), spells.end());
        std::sort(recipes.begin(), recipes.end());
        std::vector<GrimoireEntry> entries;
        for (const auto& id : spells)
            if (m_catalog.findSpell(id)) entries.push_back({false, id});
        for (const auto& id : recipes)
            if (const auto* recipe = m_catalog.findRecipe(id))
                for (std::size_t offset = 0; offset < recipe->components.size(); offset += 4)
                    entries.push_back({true, id, offset});
        return entries;
    }

    void GameView::renderGrimoire(ftxui::Screen& screen)
    {
        using namespace Render;
        const Rect panel{{(screen.dimx() - 60) / 2, (screen.dimy() - 16) / 2}, {60, 16}};
        fillRect(screen, panel, Color::Black);
        drawRect(screen, panel, Color::Cyan);
        const auto textAt = [&](int row, const std::string& value, Color color = Color::White)
        {
            drawText(screen, {panel.position.x + 2, panel.position.y + row}, value.substr(0, 56), color);
        };
        const auto entries = grimoireEntries();
        m_grimoirePage = entries.empty() ? 0 : std::min(m_grimoirePage, entries.size() - 1);
        textAt(1, "GRIMOIRE - " + std::to_string(entries.empty() ? 0 : m_grimoirePage + 1) +
                  "/" + std::to_string(entries.size()), Color::Cyan);
        if (entries.empty())
            textAt(5, "Aucune decouverte pour le moment.");
        else if (const auto& entry = entries[m_grimoirePage]; entry.recipe)
        {
            const auto& recipe = *m_catalog.findRecipe(entry.id);
            textAt(4, "Fusion : " + m_catalog.findSpell(recipe.result)->label, Color::Yellow);
            textAt(6, "Composants " + std::to_string(entry.componentOffset + 1) + "-" +
                      std::to_string(std::min(entry.componentOffset + 4, recipe.components.size())) +
                      "/" + std::to_string(recipe.components.size()) + " :");
            for (std::size_t i = entry.componentOffset; i < std::min(entry.componentOffset + 4, recipe.components.size()); ++i)
                textAt(7 + int(i - entry.componentOffset), m_catalog.findSpell(recipe.components[i])->label);
            textAt(12, "Protocole de fusion encore a definir.");
        }
        else
        {
            const auto& spell = *m_catalog.findSpell(entry.id);
            textAt(4, spell.label, Color::Yellow);
            if (!spell.symbol)
                textAt(6, "Commande : clic court gauche.");
            else
            {
                const auto& symbol = *m_catalog.findSymbol(*spell.symbol);
                textAt(6, "Symbole : " + symbol.label);
                textAt(7, "Maintenir gauche et dessiner.");
                const auto& drawing = symbol.examples.front();
                float minX = std::numeric_limits<float>::infinity(), minY = minX;
                float maxX = -minX, maxY = -minX;
                for (const auto& stroke : drawing)
                    for (auto point : stroke)
                    {
                        minX = std::min(minX, point.x); maxX = std::max(maxX, point.x);
                        minY = std::min(minY, point.y); maxY = std::max(maxY, point.y);
                    }
                const float scale = std::min(maxX > minX ? 16.f / (maxX - minX) : 1e6f,
                    maxY > minY ? 4.f * m_cellAspect / (maxY - minY) : 1e6f);
                const Rect preview{{panel.position.x + 36, panel.position.y + 7}, {21, 7}};
                drawRect(screen, preview);
                // docs/EFFECTS.md 7: the preview takes the color of the spell's element.
                const auto type = spell.circleDamage ? spell.circleDamage->damage.type : Core::Damage::Normal;
                const Color element = type == Core::Damage::Fire ? Color(Color::DarkOrange)
                    : type == Core::Damage::Water || spell.id == "water.triangle" ? Color(Color::Blue)
                    : Color(Color::White);
                const auto project = [&](Input::Point p)
                {
                    return Position{preview.position.x + 10 + int(std::lround((p.x - (minX + maxX) / 2) * scale)),
                        preview.position.y + 3 + int(std::lround((p.y - (minY + maxY) / 2) * scale / m_cellAspect))};
                };
                for (const auto& stroke : drawing)
                    for (std::size_t i = 0; i < stroke.size(); ++i)
                        if (i == 0) drawChar(screen, project(stroke[i]), '*', element);
                        else drawLine(screen, project(stroke[i - 1]), project(stroke[i]), '*', element);
            }
            if (spell.circleDamage)
            {
                textAt(9, "Degats de zone : " + std::to_string(int(spell.circleDamage->damage.amount)) +
                    " + " + std::to_string(int(spell.circleDamage->damagePerSecond)) + "/s de dessin");
                if (spell.circleDamage->ignites)
                    textAt(10, "Brulure : 3 x 2, propagation a 2 unites au 1er tic.");
                textAt(11, "Le monolithe peut aussi etre touche.");
            }
        }
        if (!m_progression.isPersistent())
            textAt(14, "Session uniquement.", Color::Yellow);
        else if (m_progression.hasUnsavedChanges() ||
                 (m_progression.loadStatus() != Core::StoreStatus::Loaded &&
                  m_progression.loadStatus() != Core::StoreStatus::Missing))
            textAt(14, "Non enregistre : fichier existant conserve.", Color::Yellow);
        else if (m_progression.loadStatus() == Core::StoreStatus::Missing &&
                 m_progression.lastSaveStatus() != Core::StoreStatus::Saved)
            textAt(14, "Aucune decouverte enregistree pour le moment.");
        else
            textAt(14, "Progression enregistree.", Color::Green);
    }
}
