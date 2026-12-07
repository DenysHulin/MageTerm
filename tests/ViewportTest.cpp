#include "Game.hpp"
#include "../src/terminal/ArenaViewport.hpp"
#include "../src/terminal/GameView.hpp"

#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <gtest/gtest.h>
#include <cmath>

namespace
{
    auto screen(Size size)
    {
        return ftxui::Screen::Create(ftxui::Dimension::Fixed(size.width),
                                    ftxui::Dimension::Fixed(size.height));
    }

    bool press(Terminal::GameView& view, Position position)
    {
        ftxui::Mouse event;
        event.button = ftxui::Mouse::Left;
        event.motion = ftxui::Mouse::Pressed;
        event.x = position.x;
        event.y = position.y;
        const bool consumed = view.onMouse(event);
        event.motion = ftxui::Mouse::Released;
        view.onMouse(event);
        return consumed;
    }

    void release(Terminal::GameView& view)
    {
        ftxui::Mouse event;
        event.button = ftxui::Mouse::Left;
        event.motion = ftxui::Mouse::Released;
        view.onMouse(event);
    }
}

TEST(Viewport, PhysicalSquareFitsLandscapePortraitAndWideTerminals)
{
    for (const auto size : {Size{64, 22}, Size{80, 24}, Size{120, 40},
                            Size{64, 80}, Size{180, 22}})
    {
        for (const float aspect : {1.f, 2.f, 2.4f})
        {
            Terminal::ArenaViewport viewport;
            viewport.layout(size, aspect);
            ASSERT_TRUE(viewport.isReady());
            const auto frame = viewport.bounds();
            EXPECT_NEAR(frame.size.width - 1, (frame.size.height - 1) * aspect, 0.51f);
            EXPECT_GE(frame.position.x, 1);
            EXPECT_GE(frame.position.y, 4);
            EXPECT_LE(frame.position.x + frame.size.width, size.width - 1);
            EXPECT_LE(frame.position.y + frame.size.height, size.height - 3);
            const auto center = viewport.toScreen(Core::Arena::center);
            const auto east = viewport.toScreen({Core::Arena::center.x + 50, Core::Arena::center.y});
            const auto south = viewport.toScreen({Core::Arena::center.x, Core::Arena::center.y + 50});
            EXPECT_NEAR(east.x - center.x, (south.y - center.y) * aspect, 1.f + aspect / 2.f);
            EXPECT_NEAR(center.x, size.width / 2, 1);
            EXPECT_NEAR(center.y, size.height / 2, 1);
        }
    }
}

TEST(Viewport, ResizingRetainsSimulationAndSelection)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto* monster = game.getMonsters().front().get();
    game.selectMonster(monster);
    const auto world = monster->getPosition();
    for (const auto size : {Size{80, 24}, Size{120, 40}, Size{64, 80}, Size{64, 22}})
    {
        auto output = screen(size);
        view.render(output);
        EXPECT_EQ(game.getSelectedMonster(), monster);
        EXPECT_EQ(monster->getPosition().x, world.x);
        EXPECT_EQ(monster->getPosition().y, world.y);
        EXPECT_FLOAT_EQ(monster->getLife(), 60);
        EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
        EXPECT_EQ(game.getWaveNumber(), 1u);
    }
}

TEST(Viewport, MouseUsesNewProjectionAfterResize)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto small = screen({80, 24});
    view.render(small);
    const auto oldPosition = view.monsterToScreen(game.getMonsters().front()->getPosition());
    auto large = screen({120, 40});
    view.render(large);
    const auto newPosition = view.monsterToScreen(game.getMonsters().front()->getPosition());
    ASSERT_NE(oldPosition.x, newPosition.x);
    press(view, oldPosition);
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    release(view);
    press(view, newPosition);
    ASSERT_EQ(game.getSelectedMonster(), game.getMonsters().front().get());
    EXPECT_FLOAT_EQ(game.getSelectedMonster()->getLife(), 40);
}

TEST(Viewport, ResizeCancelsHeldInputWithoutCasting)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto small = screen({80, 24});
    view.render(small);
    const auto oldTarget = view.monsterToScreen(game.getMonsters().front()->getPosition());
    ftxui::Mouse held;
    held.button = ftxui::Mouse::Left;
    held.motion = ftxui::Mouse::Pressed;
    held.x = oldTarget.x;
    held.y = oldTarget.y;
    view.onMouse(held);
    auto large = screen({120, 40});
    view.render(large);
    const auto target = view.monsterToScreen(game.getMonsters().front()->getPosition());
    held.x = target.x;
    held.y = target.y;
    view.onMouse(held);
    release(view);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 60);
    press(view, target);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 40);
}

TEST(Viewport, MarginsOutsideSquareDoNotLaunchSpells)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen({120, 24});
    view.render(output);
    game.selectMonster(game.getMonsters().front().get());
    ASSERT_FALSE(press(view, {1, 5}));
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 60);
    release(view);
    press(view, view.toScreen({0, 0}));
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 40);
}

TEST(Viewport, ContactMonsterAndMonolithStayVisibleAndClickable)
{
    for (const auto size : {Size{64, 22}, Size{80, 24}, Size{120, 40}})
    {
        for (const auto direction : {Position{0, -4}, Position{0, 4}, Position{-4, 0}, Position{4, 0}})
        {
            Core::Game game;
            const Position world{Core::Arena::center.x + direction.x,
                                 Core::Arena::center.y + direction.y};
            auto& monster = game.spawnMonster(world);
            Terminal::GameView view{game};
            auto output = screen(size);
            view.render(output);
            const auto center = view.toScreen(Core::Arena::center);
            EXPECT_EQ(output.PixelAt(center.x, center.y).character, "#");
            const auto target = view.monsterToScreen(world);
            EXPECT_TRUE(target.x != center.x || target.y != center.y);
            press(view, target);
            EXPECT_EQ(game.getSelectedMonster(), &monster);
            EXPECT_FLOAT_EQ(monster.getLife(), 40);
            EXPECT_EQ(monster.getPosition().x, world.x);
            EXPECT_EQ(monster.getPosition().y, world.y);
        }
    }
}

TEST(Viewport, ClosestGlyphWinsWhenSelectionFramesOverlap)
{
    Core::Game game;
    auto& closer = game.spawnMonster({Core::Arena::center.x, 17});
    Terminal::GameView view{game};
    auto output = screen({120, 40});
    view.render(output);
    press(view, view.monsterToScreen(closer.getPosition()));
    EXPECT_EQ(game.getSelectedMonster(), &closer);
    EXPECT_FLOAT_EQ(closer.getLife(), 40);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 60);
}

TEST(Viewport, CustomCellAspectChangesOnlyProjection)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen({120, 40});
    view.setCellAspect(1.f);
    view.render(output);
    const auto squareCells = view.getArenaBounds();
    view.setCellAspect(2.f);
    output.Clear();
    view.render(output);
    const auto tallCells = view.getArenaBounds();
    EXPECT_GT(tallCells.size.width, squareCells.size.width);
    EXPECT_EQ(tallCells.size.height, squareCells.size.height);
    EXPECT_EQ(game.getMonolithe().getPosition().x, Core::Arena::center.x);
    EXPECT_EQ(game.getMonolithe().getPosition().y, Core::Arena::center.y);
}
