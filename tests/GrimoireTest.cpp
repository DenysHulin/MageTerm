#include "Game.hpp"
#include "../src/terminal/GameView.hpp"
#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <gtest/gtest.h>

namespace
{
    using Command = Terminal::GameView::MenuCommand;
    auto screen(int width = 80, int height = 24)
    {
        return ftxui::Screen::Create(ftxui::Dimension::Fixed(width), ftxui::Dimension::Fixed(height));
    }
    void click(Terminal::GameView& view, Command command)
    {
        const auto p = view.getButtonBounds(command).position;
        ftxui::Mouse event;
        event.button = ftxui::Mouse::Left;
        event.motion = ftxui::Mouse::Pressed;
        event.x = p.x;
        event.y = p.y;
        view.onMouse(event);
        event.motion = ftxui::Mouse::Released;
        view.onMouse(event);
    }
    void lose(Core::Game& game)
    {
        Core::Destructible* monolithe = &game.getMonolithe();
        ASSERT_EQ(game.castAreaSpell(Core::Spell{{100, Core::Damage::Fire}}, {&monolithe, 1}), 1u);
    }
}

TEST(Grimoire, MouseNavigationShowsAvailableSpellsAndGesturePreview)
{
    Core::Game game;
    Core::Progression progression(Core::prototypeCatalog());
    Terminal::GameView view(game, Core::prototypeCatalog(), &progression);
    EXPECT_TRUE(progression.discoveries().knowsSpell("basic"));
    EXPECT_TRUE(progression.discoveries().knowsSpell("fire.circle"));
    lose(game);
    auto output = screen();
    view.render(output);
    click(view, Command::Grimoire);
    ASSERT_TRUE(view.isGrimoireOpen());
    output.Clear(); view.render(output);
    EXPECT_NE(output.ToString().find("GRIMOIRE - 1/2"), std::string::npos);
    EXPECT_NE(output.ToString().find("Sort de base"), std::string::npos);
    EXPECT_EQ(view.getButtonBounds(Command::Previous).size.width, 0);
    click(view, Command::Next);
    output.Clear(); view.render(output);
    EXPECT_NE(output.ToString().find("Cercle de feu"), std::string::npos);
    EXPECT_NE(output.ToString().find("Brulure : 3 x 2"), std::string::npos);
    EXPECT_NE(output.ToString().find("30 + 5/s de dessin"), std::string::npos);
    EXPECT_NE(output.ToString().find("Symbole : cercle"), std::string::npos);
    EXPECT_NE(output.ToString().find("Le monolithe peut aussi etre touche."), std::string::npos);
    EXPECT_EQ(output.ToString().find("Mana"), std::string::npos); // No mana in the game (#28).
    EXPECT_NE(output.ToString().find("*"), std::string::npos);
    EXPECT_EQ(view.getButtonBounds(Command::Next).size.width, 0);
    click(view, Command::Back);
    EXPECT_FALSE(view.isGrimoireOpen());
    output.Clear(); view.render(output);
    EXPECT_NE(output.ToString().find("PARTIE TERMINEE"), std::string::npos);
    click(view, Command::Restart);
    EXPECT_FALSE(game.isLost());
    EXPECT_TRUE(progression.discoveries().knowsSpell("fire.circle"));
}

TEST(Grimoire, HiddenEntriesAreNotShownUntilAvailable)
{
    const Core::SpellCatalog catalog{Core::CatalogData{{},
        {{"basic", "Sort de base", std::nullopt}, {"secret", "SORT CACHE", std::nullopt},
         {"result", "RESULTAT CACHE", std::nullopt}}, {{"hidden", {"basic", "secret"}, "result"}}}};
    Core::Progression progression(catalog);
    Core::Game game;
    Terminal::GameView view(game, catalog, &progression);
    lose(game);
    auto output = screen(); view.render(output);
    click(view, Command::Grimoire);
    output.Clear(); view.render(output);
    EXPECT_NE(output.ToString().find("GRIMOIRE - 1/1"), std::string::npos);
    EXPECT_EQ(output.ToString().find("CACHE"), std::string::npos);
    EXPECT_EQ(view.getButtonBounds(Command::Next).size.width, 0);
    progression.grantSpell("secret");
    output.Clear(); view.render(output);
    click(view, Command::Next);
    output.Clear(); view.render(output);
    EXPECT_NE(output.ToString().find("SORT CACHE"), std::string::npos);
    EXPECT_EQ(output.ToString().find("RESULTAT CACHE"), std::string::npos);
}

TEST(Grimoire, KnownRecipeCanShowAllIngredientsAcrossPages)
{
    Core::CatalogData data;
    for (int i = 1; i <= 6; ++i)
        data.spells.push_back({"s" + std::to_string(i), "Composant " + std::to_string(i), std::nullopt});
    data.spells.push_back({"result", "Resultat", std::nullopt});
    data.recipes.push_back({"recipe", {"s1", "s2", "s3", "s4", "s5", "s6"}, "result"});
    const Core::SpellCatalog catalog{data};
    Core::Progression progression(catalog);
    progression.discoverRecipe("recipe");
    Core::Game game;
    Terminal::GameView view(game, catalog, &progression);
    lose(game);
    auto output = screen(); view.render(output);
    click(view, Command::Grimoire);
    output.Clear(); view.render(output);
    EXPECT_NE(output.ToString().find("Composants 1-4/6"), std::string::npos);
    EXPECT_NE(output.ToString().find("Composant 4"), std::string::npos);
    click(view, Command::Next);
    output.Clear(); view.render(output);
    EXPECT_NE(output.ToString().find("Composants 5-6/6"), std::string::npos);
    EXPECT_NE(output.ToString().find("Composant 6"), std::string::npos);
}

TEST(Grimoire, IsBetweenRunsAndDoesNotAdvanceTheGame)
{
    Core::Game game;
    Terminal::GameView view(game);
    auto output = screen(); view.render(output);
    EXPECT_EQ(view.getButtonBounds(Command::Grimoire).size.width, 0);
    EXPECT_FALSE(view.isGrimoireOpen());
    lose(game);
    output.Clear(); view.render(output);
    click(view, Command::Grimoire);
    output.Clear(); view.render(output);
    view.onUpdate(10.f);
    EXPECT_TRUE(game.isLost());
    EXPECT_EQ(game.getWaveNumber(), 1u);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 20);
}

TEST(Grimoire, EmptyBookDoesNotRevealCatalogAndReturnStillWorks)
{
    const Core::SpellCatalog catalog{Core::CatalogData{}};
    Core::Game game;
    Terminal::GameView view(game, catalog);
    lose(game);
    auto output = screen(); view.render(output);
    click(view, Command::Grimoire);
    output.Clear(); view.render(output);
    EXPECT_NE(output.ToString().find("Aucune decouverte"), std::string::npos);
    EXPECT_EQ(view.getButtonBounds(Command::Previous).size.width, 0);
    EXPECT_EQ(view.getButtonBounds(Command::Next).size.width, 0);
    view.closeGrimoire();
    EXPECT_FALSE(view.isGrimoireOpen());
}
