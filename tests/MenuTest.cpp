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
    bool mouse(Terminal::GameView& view, Position p, bool down)
    {
        ftxui::Mouse event;
        event.button = ftxui::Mouse::Left;
        event.motion = down ? ftxui::Mouse::Pressed : ftxui::Mouse::Released;
        event.x = p.x;
        event.y = p.y;
        return view.onMouse(event);
    }
    void click(Terminal::GameView& view, Command command)
    {
        const auto p = view.getButtonBounds(command).position;
        mouse(view, p, true);
        mouse(view, p, false);
    }
    void destroyMonolithe(Core::Game& game)
    {
        Core::Destructible* target = &game.getMonolithe();
        ASSERT_EQ(game.castAreaSpell(Core::Spell{{100, Core::Damage::Fire}}, {&target, 1}).touched, 1u);
    }
}

TEST(Menu, SummaryShowsActualWaveAndEnemies)
{
    Core::Game game;
    std::vector<Core::Destructible*> enemies;
    for (const auto& enemy : game.getMonsters())
        enemies.push_back(enemy.get());
    ASSERT_EQ(game.castAreaSpell(Core::Spell{{100, Core::Damage::Fire}}, enemies).touched, 4u);
    game.onUpdate(Core::Game::waveDelay);
    destroyMonolithe(game);
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    const auto text = output.ToString();
    EXPECT_NE(text.find("PARTIE TERMINEE"), std::string::npos);
    EXPECT_NE(text.find("Vague atteinte : 2"), std::string::npos);
    EXPECT_NE(text.find("Ennemis encore en vie : 5"), std::string::npos);
    EXPECT_NE(text.find("[ Recommencer ]"), std::string::npos);
    EXPECT_NE(text.find("[ Quitter ]"), std::string::npos);
}

TEST(Menu, RestartWorksOnReleaseDuringAndAfterGame)
{
    for (bool lost : {false, true})
    {
        Core::Game game;
        if (lost)
            destroyMonolithe(game);
        else
            game.getMonolithe().onTakingDamage({20, Core::Damage::Normal});
        Terminal::GameView view{game};
        auto output = screen();
        view.render(output);
        const auto p = view.getButtonBounds(Command::Restart).position;
        mouse(view, p, true);
        EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), lost ? 0 : 80);
        mouse(view, p, false);
        EXPECT_FALSE(game.isLost());
        EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
        EXPECT_EQ(game.getWaveNumber(), 1u);
        EXPECT_EQ(game.getAliveMonsterCount(), 4u);
        EXPECT_EQ(game.getSelectedMonster(), nullptr);
        EXPECT_FALSE(view.wantsToQuit());
        EXPECT_FALSE(view.getLastRecognition());
    }
}

TEST(Menu, QuitRequiresPressAndReleaseOnSameButton)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    const auto quit = view.getButtonBounds(Command::Quit).position;
    mouse(view, quit, false);
    EXPECT_FALSE(view.wantsToQuit());
    mouse(view, quit, true);
    EXPECT_FALSE(view.wantsToQuit());
    mouse(view, quit, false);
    EXPECT_TRUE(view.wantsToQuit());
}

TEST(Menu, DraggingBetweenButtonsDoesNotActivateEither)
{
    Core::Game game;
    game.getMonolithe().onTakingDamage({20, Core::Damage::Normal});
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    mouse(view, view.getButtonBounds(Command::Restart).position, true);
    mouse(view, view.getButtonBounds(Command::Quit).position, true);
    mouse(view, view.getButtonBounds(Command::Quit).position, false);
    EXPECT_FALSE(view.wantsToQuit());
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 80);
    click(view, Command::Restart);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
}

TEST(Menu, DraggingInkOntoQuitCannotExit)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    mouse(view, {32, 12}, true);
    mouse(view, {44, 12}, true);
    mouse(view, view.getButtonBounds(Command::Quit).position, true);
    mouse(view, view.getButtonBounds(Command::Quit).position, false);
    view.onUpdate(1.f);
    EXPECT_FALSE(view.wantsToQuit());
    EXPECT_FALSE(view.getLastRecognition());
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
}

TEST(Menu, RestartWhileDrawingBlocksDragOntoQuitUntilRelease)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    mouse(view, {32, 12}, true);
    mouse(view, {44, 12}, true);
    view.restart();
    view.render(output);
    const auto quit = view.getButtonBounds(Command::Quit).position;
    mouse(view, quit, true);
    mouse(view, quit, false);
    EXPECT_FALSE(view.wantsToQuit());
    click(view, Command::Quit);
    EXPECT_TRUE(view.wantsToQuit());
}

TEST(Menu, FocusLossCancelsArmedButtonAndAllowsNextClick)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    const auto quit = view.getButtonBounds(Command::Quit).position;
    mouse(view, quit, true);
    view.setFocused(false);
    view.setFocused(true);
    mouse(view, quit, false);
    EXPECT_FALSE(view.wantsToQuit());
    click(view, Command::Quit);
    EXPECT_TRUE(view.wantsToQuit());
}

TEST(Menu, ResizeCancelsArmedButtonAndUpdatesBounds)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto small = screen();
    view.render(small);
    const auto oldQuit = view.getButtonBounds(Command::Quit).position;
    mouse(view, oldQuit, true);
    auto large = screen(120, 40);
    view.render(large);
    const auto newQuit = view.getButtonBounds(Command::Quit).position;
    EXPECT_NE(oldQuit.y, newQuit.y);
    mouse(view, newQuit, false);
    EXPECT_FALSE(view.wantsToQuit());
    click(view, Command::Quit);
    EXPECT_TRUE(view.wantsToQuit());
}

TEST(Menu, MouseQuitRemainsAvailableWhenTerminalIsTooSmallForArena)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen(40, 10);
    view.render(output);
    EXPECT_FALSE(view.isReady());
    EXPECT_NE(output.ToString().find("[ Quitter ]"), std::string::npos);
    click(view, Command::Quit);
    EXPECT_TRUE(view.wantsToQuit());
}

TEST(Menu, DefeatBeforeNextRenderDisarmsQuit)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    const auto quit = view.getButtonBounds(Command::Quit).position;
    mouse(view, quit, true);
    destroyMonolithe(game);
    mouse(view, quit, false);
    EXPECT_FALSE(view.wantsToQuit());
    view.render(output);
    click(view, Command::Quit);
    EXPECT_TRUE(view.wantsToQuit());
}

TEST(Menu, DefeatCancelsHeldInputAndCannotTurnReleaseIntoRestart)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    mouse(view, {32, 12}, true);
    destroyMonolithe(game);
    output.Clear();
    view.render(output);
    const auto restart = view.getButtonBounds(Command::Restart).position;
    mouse(view, restart, true);
    mouse(view, restart, false);
    EXPECT_TRUE(game.isLost());
    click(view, Command::Restart);
    EXPECT_FALSE(game.isLost());
}

TEST(Menu, SummaryBackgroundDoesNotCaptureGesturesOrDamageEnemies)
{
    Core::Game game;
    Terminal::GameView view{game};
    destroyMonolithe(game);
    auto output = screen();
    view.render(output);
    mouse(view, {32, 12}, true);
    mouse(view, {44, 12}, true);
    mouse(view, {44, 12}, false);
    view.onUpdate(1.f);
    EXPECT_FALSE(view.getLastRecognition());
    EXPECT_EQ(game.getWaveNumber(), 1u);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 20);
}

TEST(MainMenu, WaitsForPlayWithoutDiscoveringSpellsOrAdvancingGame)
{
    Core::Game game;
    Core::Progression progression(Core::prototypeCatalog());
    Terminal::GameView view(game, Core::prototypeCatalog(), &progression, Terminal::GameView::StartScreen::MainMenu);
    auto output = screen();
    view.render(output);
    EXPECT_TRUE(view.isMainMenuOpen());
    EXPECT_FALSE(view.isPlaying());
    EXPECT_TRUE(progression.discoveries().spells().empty());
    EXPECT_TRUE(progression.runSpells().spells().empty());
    EXPECT_NE(output.ToString().find("[ Jouer ]"), std::string::npos);
    for (int i = 0; i < 100; ++i)
    {
        if (view.isPlaying()) game.onUpdate(0.1f);
        view.onUpdate(0.1f);
    }
    EXPECT_EQ(game.getMonsters().front()->getPosition().y, 10);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
}

TEST(MainMenu, EmptyGrimoireCanBeOpenedBeforeFirstRunAndReturnsToMenu)
{
    Core::Game game;
    Core::Progression progression(Core::prototypeCatalog());
    Terminal::GameView view(game, Core::prototypeCatalog(), &progression, Terminal::GameView::StartScreen::MainMenu);
    auto output = screen(); view.render(output);
    click(view, Command::Grimoire);
    output.Clear(); view.render(output);
    EXPECT_TRUE(view.isGrimoireOpen());
    EXPECT_FALSE(view.isPlaying());
    EXPECT_NE(output.ToString().find("Aucune decouverte"), std::string::npos);
    click(view, Command::Back);
    output.Clear(); view.render(output);
    EXPECT_FALSE(view.isGrimoireOpen());
    EXPECT_TRUE(view.isMainMenuOpen());
    EXPECT_NE(output.ToString().find("[ Jouer ]"), std::string::npos);
    EXPECT_TRUE(progression.discoveries().spells().empty());
}

TEST(MainMenu, RetainsKnowledgeButClearsRunAvailabilityBeforePlaying)
{
    Core::Game game;
    Core::Progression progression(Core::prototypeCatalog());
    progression.grantSpell("fire.circle");
    Terminal::GameView view(game, Core::prototypeCatalog(), &progression, Terminal::GameView::StartScreen::MainMenu);
    EXPECT_TRUE(progression.discoveries().knowsSpell("fire.circle"));
    EXPECT_TRUE(progression.runSpells().spells().empty());
    auto output = screen(); view.render(output);
    click(view, Command::Grimoire);
    output.Clear(); view.render(output);
    EXPECT_NE(output.ToString().find("Cercle de feu"), std::string::npos);
    view.closeGrimoire();
    EXPECT_TRUE(view.isMainMenuOpen());
    EXPECT_FALSE(view.isPlaying());
}

TEST(MainMenu, PlayStartsFreshRunOnReleaseExactlyOnce)
{
    Core::Game game;
    Core::Progression progression(Core::prototypeCatalog());
    Terminal::GameView view(game, Core::prototypeCatalog(), &progression, Terminal::GameView::StartScreen::MainMenu);
    auto output = screen(); view.render(output);
    const auto p = view.getButtonBounds(Command::Restart).position;
    mouse(view, p, true);
    EXPECT_FALSE(view.isPlaying());
    EXPECT_TRUE(progression.discoveries().spells().empty());
    mouse(view, p, false);
    EXPECT_TRUE(view.isPlaying());
    EXPECT_FALSE(view.isMainMenuOpen());
    EXPECT_TRUE(progression.discoveries().knowsSpell("basic"));
    EXPECT_TRUE(progression.discoveries().knowsSpell("fire.circle"));
    game.getMonolithe().onTakingDamage({20, Core::Damage::Normal});
    mouse(view, p, false);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 80);
    game.onUpdate(1);
    EXPECT_EQ(game.getMonsters().front()->getPosition().y, 13);
}

TEST(MainMenu, QuitBeforePlayingDoesNotDiscoverAnything)
{
    Core::Game game;
    Core::Progression progression(Core::prototypeCatalog());
    Terminal::GameView view(game, Core::prototypeCatalog(), &progression, Terminal::GameView::StartScreen::MainMenu);
    auto output = screen(); view.render(output);
    click(view, Command::Quit);
    EXPECT_TRUE(view.wantsToQuit());
    EXPECT_TRUE(progression.discoveries().spells().empty());
    EXPECT_TRUE(progression.runSpells().spells().empty());
}

TEST(MainMenu, BackgroundDrawingDoesNotCastOrStartTheGame)
{
    Core::Game game;
    Terminal::GameView view(game, Core::prototypeCatalog(), nullptr, Terminal::GameView::StartScreen::MainMenu);
    auto output = screen(); view.render(output);
    mouse(view, {32, 12}, true);
    mouse(view, {44, 12}, true);
    mouse(view, {44, 12}, false);
    view.onUpdate(1.f);
    EXPECT_FALSE(view.isPlaying());
    EXPECT_FALSE(view.getLastRecognition());
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
}

TEST(MainMenu, SmallViewportKeepsGamePausedEvenAfterPlay)
{
    Core::Game game;
    Terminal::GameView view(game, Core::prototypeCatalog(), nullptr, Terminal::GameView::StartScreen::MainMenu);
    auto small = screen(40, 10); view.render(small);
    click(view, Command::Restart);
    EXPECT_FALSE(view.isMainMenuOpen());
    EXPECT_FALSE(view.isPlaying());
    auto large = screen(); view.render(large);
    EXPECT_TRUE(view.isPlaying());
}

TEST(Menu, DragFromBackgroundNeverActivatesCommand)
{
    using Start = Terminal::GameView::StartScreen;
    for (int state : {0, 1, 2})
    for (auto command : {Command::Restart, Command::Quit})
    {
        Core::Game game;
        Terminal::GameView view(game, Core::prototypeCatalog(), nullptr,
                                state == 0 ? Start::MainMenu : Start::Playing);
        if (state == 2)
            destroyMonolithe(game);
        else if (state == 1)
            game.getMonolithe().onTakingDamage({20, Core::Damage::Normal});
        auto output = screen();
        view.render(output);
        const auto life = game.getMonolithe().getLife();
        mouse(view, {0, 5}, true);
        click(view, command);
        EXPECT_FALSE(view.wantsToQuit());
        EXPECT_EQ(view.isMainMenuOpen(), state == 0);
        EXPECT_EQ(game.getMonolithe().getLife(), life);
        click(view, command);
        EXPECT_EQ(view.wantsToQuit(), command == Command::Quit);
        if (command == Command::Restart)
            EXPECT_TRUE(view.isPlaying());
    }
}

TEST(Menu, SmallWindowsKeepMouseNavigation)
{
    for (auto size : {Size{32, 3}, Size{40, 10}, Size{64, 22}})
    for (int quitAt : {0, 1, 2, 3})
    {
        Core::Game game;
        Terminal::GameView view(game, Core::prototypeCatalog(), nullptr,
                                Terminal::GameView::StartScreen::MainMenu);
        auto output = screen(size.width, size.height);
        auto check = [&](std::initializer_list<Command> commands)
        {
            output.Clear();
            view.render(output);
            int end = 0;
            for (auto command : commands)
            {
                auto bounds = view.getButtonBounds(command);
                ASSERT_GT(bounds.size.width, 0);
                EXPECT_GE(bounds.position.x, end);
                end = bounds.position.x + bounds.size.width;
                ASSERT_LE(end, size.width);
                EXPECT_EQ(output.PixelAt(bounds.position.x, size.height - 1).character, "[");
                EXPECT_EQ(output.PixelAt(end - 1, size.height - 1).character, "]");
            }
        };
        check({Command::Restart, Command::Grimoire, Command::Quit});
        if (quitAt >= 1)
        {
            click(view, Command::Restart);
            ASSERT_FALSE(view.isMainMenuOpen());
            game.getMonolithe().onTakingDamage({20, Core::Damage::Normal});
            check({Command::Restart, Command::Quit});
            auto large = screen();
            view.render(large);
            EXPECT_TRUE(view.isPlaying());
            EXPECT_EQ(game.getMonolithe().getLife(), 80);
            check({Command::Restart, Command::Quit});
        }
        if (quitAt >= 2)
        {
            destroyMonolithe(game);
            check({Command::Restart, Command::Quit, Command::Grimoire});
        }
        if (quitAt == 3)
        {
            click(view, Command::Grimoire);
            ASSERT_TRUE(view.isGrimoireOpen());
            check({Command::Back, Command::Next, Command::Quit});
            click(view, Command::Next);
            check({Command::Back, Command::Previous, Command::Quit});
            click(view, Command::Previous);
            check({Command::Back, Command::Next, Command::Quit});
            click(view, Command::Back);
            ASSERT_FALSE(view.isGrimoireOpen());
            view.render(output);
            click(view, Command::Grimoire);
            view.render(output);
        }
        click(view, Command::Quit);
        EXPECT_TRUE(view.wantsToQuit());
    }
}

TEST(Menu, DragWithinButtonCancelsEvenWhenReturningToStart)
{
    for (bool returnToStart : {false, true})
    {
        Core::Game game;
        Terminal::GameView view{game};
        auto output = screen();
        view.render(output);
        const auto start = view.getButtonBounds(Command::Quit).position;
        const Position adjacent{start.x + 1, start.y};
        mouse(view, start, true);
        if (returnToStart)
            mouse(view, adjacent, true);
        mouse(view, returnToStart ? start : adjacent, false);
        EXPECT_FALSE(view.wantsToQuit());
        click(view, Command::Quit);
        EXPECT_TRUE(view.wantsToQuit());
    }
}
