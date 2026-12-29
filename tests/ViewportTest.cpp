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
        EXPECT_FLOAT_EQ(monster->getLife(), 20);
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
    auto* monster = game.getMonsters().front().get();
    monster->setResistance(Core::Damage::Normal, 50);
    const auto oldPosition = view.monsterToScreen(monster->getPosition());
    auto large = screen({120, 40});
    view.render(large);
    const auto newPosition = view.monsterToScreen(monster->getPosition());
    ASSERT_NE(oldPosition.x, newPosition.x);
    press(view, oldPosition);
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    release(view);
    press(view, newPosition);
    ASSERT_EQ(game.getSelectedMonster(), monster);
    EXPECT_FLOAT_EQ(monster->getLife(), 10);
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
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 20);
    press(view, target);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 0);
}

TEST(Viewport, MarginsOutsideSquareDoNotLaunchSpells)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen({120, 24});
    view.render(output);
    game.selectMonster(game.getMonsters().front().get());
    ASSERT_FALSE(press(view, {1, 5}));
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 20);
    release(view);
    press(view, view.toScreen({0, 0}));
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 0);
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
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 20);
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

TEST(Viewport, DragFromMarginDoesNotCast)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen({80, 24});
    view.render(output);
    ftxui::Mouse down;
    down.button = ftxui::Mouse::Left;
    down.motion = ftxui::Mouse::Pressed;
    down.x = 0;
    down.y = 5;
    view.onMouse(down);
    const auto& enemy = *game.getMonsters().front();
    auto target = view.monsterToScreen(enemy.getPosition());
    press(view, target);
    EXPECT_EQ(enemy.getLife(), 20);
    press(view, target);
    EXPECT_EQ(enemy.getLife(), 0);
}

TEST(Viewport, CrowdedContactCentersRemainClickableAfterResize)
{
    Core::Game game;
    const auto c = Core::Arena::center;
    std::vector<Position> positions;
    for (auto offset : {Position{-3, 2}, {-4, 1}, {-4, 0}, {-4, -1}, {-3, -2},
                        {0, -4}, {1, -4}, {3, -2}, {4, 0}, {4, 1}, {3, 2}, {0, 4}})
    {
        positions.push_back({c.x + offset.x, c.y + offset.y});
        game.spawnMonster(positions.back());
    }
    Terminal::GameView view{game};
    for (auto size : {Size{80, 24}, Size{120, 40}})
    {
        auto output = screen(size);
        for (size_t i = 0; i < positions.size(); ++i)
        {
            view.onUpdate(0.7f); // Let the previous damage number expire.
            output.Clear();
            view.render(output);
            auto& enemy = *game.getMonsters()[i + 4];
            auto target = view.monsterToScreen(positions[i]);
            if (size.width == 80)
                EXPECT_EQ(output.PixelAt(target.x, target.y).character, "m");
            press(view, target);
            EXPECT_EQ(game.getSelectedMonster(), &enemy);
            EXPECT_EQ(enemy.getLife(), size.width == 80 ? 40 : 20);
            EXPECT_EQ(enemy.getPosition().x, positions[i].x);
            EXPECT_EQ(enemy.getPosition().y, positions[i].y);
        }
    }
}

TEST(Viewport, IdenticalWorldPositionsStillHaveIndividualTargets)
{
    Core::Game game;
    const auto c = Core::Arena::center;
    for (int i = 0; i < 8; ++i)
        game.spawnMonster({c.x - 4, c.y});
    Terminal::GameView view{game};
    auto output = screen({64, 22});
    view.render(output);
    const auto arena = view.getArenaBounds();
    int count = 0;
    for (int y = arena.position.y; y < arena.position.y + arena.size.height; ++y)
    {
        for (int x = arena.position.x; x < arena.position.x + arena.size.width; ++x)
        {
            if (output.PixelAt(x, y).character == "m")
            {
                press(view, {x, y});
                ++count;
            }
        }
    }
    EXPECT_EQ(count, 12);
    for (const auto& enemy : game.getMonsters())
        EXPECT_EQ(enemy->getLife(), enemy->getMaxLife() - 20);
}

TEST(Viewport, ShotFollowsDisplayedTargetAmongCoincidentMonsters)
{
    for (auto size : {Size{64, 22}, Size{80, 24}})
    {
        Core::Game game;
        const auto c = Core::Arena::center;
        for (int i = 0; i < 8; ++i)
            game.spawnMonster({c.x - 4, c.y});
        Terminal::GameView view{game};
        view.setCellAspect(2.f);
        auto output = screen(size);
        view.render(output);
        const auto origin = view.toScreen(c);
        const Position target{origin.x - 6, origin.y - (size.width == 64 ? 2 : 1)};
        ASSERT_EQ(output.PixelAt(target.x, target.y).character, "m");
        press(view, target);
        const auto* hit = game.getSelectedMonster();
        ASSERT_NE(hit, nullptr);
        ASSERT_NE(hit, game.getMonsters()[4].get());
        output.Clear();
        view.render(output);
        // The impact flashes the displayed target only; no line leaves the monolith.
        EXPECT_EQ(output.PixelAt(target.x, target.y).foreground_color, ftxui::Color::White);
        const auto arena = view.getArenaBounds();
        for (int y = arena.position.y + 1; y < arena.position.y + arena.size.height - 1; ++y)
            for (int x = arena.position.x + 1; x < arena.position.x + arena.size.width - 1; ++x)
            {
                EXPECT_NE(output.PixelAt(x, y).character, "*");
                if (output.PixelAt(x, y).character == "m" && (x != target.x || y != target.y))
                    EXPECT_NE(output.PixelAt(x, y).foreground_color, ftxui::Color::White);
            }
        for (size_t i = 4; i < game.getMonsters().size(); ++i)
        {
            const auto& enemy = game.getMonsters()[i];
            EXPECT_EQ(enemy->getLife(), enemy.get() == hit ? 40 : 60);
            EXPECT_EQ(enemy->getPosition().x, c.x - 4);
            EXPECT_EQ(enemy->getPosition().y, c.y);
        }
    }
}

namespace
{
    // The basic spell impact shows a damage number inside the arena.
    bool hasShot(ftxui::Screen& output, Rect arena)
    {
        for (int y = arena.position.y + 1; y < arena.position.y + arena.size.height - 1; ++y)
            for (int x = arena.position.x + 1; x < arena.position.x + arena.size.width - 1; ++x)
                if (output.PixelAt(x, y).character == "-")
                    return true;
        return false;
    }

    void checkShotCleared(Size nextSize, float nextAspect)
    {
        Core::Game game;
        Terminal::GameView view{game};
        view.setCellAspect(2.f);
        auto output = screen({80, 24});
        view.render(output);
        const auto arena = view.getArenaBounds();
        ASSERT_FALSE(hasShot(output, arena));
        auto* monster = game.getMonsters().front().get();
        monster->setResistance(Core::Damage::Normal, 50);
        press(view, view.monsterToScreen(monster->getPosition()));
        output.Clear();
        view.render(output);
        ASSERT_TRUE(hasShot(output, arena));

        // Render the very next frame without onUpdate: the 120 ms timer cannot expire.
        view.setCellAspect(nextAspect);
        auto next = screen(nextSize);
        view.render(next);
        const auto bounds = view.getArenaBounds();
        ASSERT_GT(bounds.size.width, 0);
        ASSERT_GT(bounds.size.height, 0);
        if (nextAspect != 2.f)
        {
            EXPECT_EQ(bounds.position.x, arena.position.x);
            EXPECT_EQ(bounds.position.y, arena.position.y);
            EXPECT_EQ(bounds.size.width, arena.size.width);
            EXPECT_EQ(bounds.size.height, arena.size.height);
        }
        EXPECT_FALSE(hasShot(next, bounds));
        EXPECT_EQ(game.getSelectedMonster(), monster);
        EXPECT_EQ(monster->getLife(), 10);
    }
}

TEST(Viewport, ResizeImmediatelyClearsVisibleShot)
{
    checkShotCleared({96, 24}, 2.f);
}

TEST(Viewport, AspectChangeImmediatelyClearsVisibleShot)
{
    // At 80 x 24 both ratios round to the same arena bounds.
    checkShotCleared({80, 24}, 2.01f);
}

TEST(Viewport, SurvivingMonsterKeepsOneHealthBarCellAtHalfAPoint)
{
    Core::Game game;
    auto& enemy = game.spawnMonster({60, 35});
    enemy.onTakingDamage({59.5f, Core::Damage::Normal});
    Terminal::GameView view{game};
    auto output = screen({180, 90});
    view.render(output);
    const auto p = view.monsterToScreen(enemy.getPosition());
    EXPECT_EQ(output.PixelAt(p.x - 2, p.y - 3).background_color, ftxui::Color::Green);
    EXPECT_EQ(output.PixelAt(p.x - 1, p.y - 3).background_color, ftxui::Color::GrayDark);
    EXPECT_FLOAT_EQ(enemy.getLife(), .5f);
}

TEST(Viewport, StationaryContactTargetKeepsItsCellWhenNeighborDies)
{
    Core::Game game;
    const auto c = Core::Arena::center;
    const Position first{c.x - 3, c.y + 2};
    const Position second{c.x - 4, c.y + 1};
    game.spawnMonster(first);
    auto& survivor = game.spawnMonster(second);
    Terminal::GameView view{game};
    auto output = screen({80, 24});
    view.render(output);
    const auto target = view.monsterToScreen(second);
    for (int i = 0; i < 3; ++i)
        press(view, view.monsterToScreen(first));
    ASSERT_FALSE(game.getMonsters()[4]->isAlive());
    view.onUpdate(0.7f); // Let the death effect and damage number expire.
    output.Clear();
    view.render(output);
    EXPECT_EQ(output.PixelAt(target.x, target.y).character, "m");
    press(view, target);
    EXPECT_EQ(game.getSelectedMonster(), &survivor);
}
