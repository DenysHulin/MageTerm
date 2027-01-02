// docs/VISUALS.md 4: semantic palette of the arena and of the grimoire preview.
#include "Game.hpp"
#include "../src/core/Arena.hpp"
#include "../src/terminal/GameView.hpp"

#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <gtest/gtest.h>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace std::chrono_literals;
namespace
{
    const Input::LeftGestureInput::TimePoint start{};

    ftxui::Screen render(Terminal::GameView& view, Size size)
    {
        auto output = ftxui::Screen::Create(ftxui::Dimension::Fixed(size.width), ftxui::Dimension::Fixed(size.height));
        view.render(output);
        return output;
    }

    void mouse(Terminal::GameView& view, Position p, bool down, std::chrono::milliseconds time)
    {
        ftxui::Mouse event;
        event.button = ftxui::Mouse::Left;
        event.motion = down ? ftxui::Mouse::Pressed : ftxui::Mouse::Released;
        event.x = p.x;
        event.y = p.y;
        view.onMouse(event, start + time);
    }

    // One selected and one unselected monster, the monolith and a stroke in progress.
    // Each arena element lists the cells it occupies on the rendered screen.
    struct Scene
    {
        Core::Game game;
        Terminal::GameView view{game};
        ftxui::Screen output;
        bool compact = false;
        std::map<std::string, std::vector<Position>> elements;

        explicit Scene(Size size) : output(render(view, size))
        {
            auto* selected = game.getMonsters().front().get();
            const auto* other = game.getMonsters().back().get();
            game.selectMonster(selected);
            const auto arena = view.getArenaBounds();
            const int y = arena.position.y + 1;
            mouse(view, {arena.position.x + 1, y}, true, 0ms);
            mouse(view, {arena.position.x + 5, y}, true, 10ms);
            output = render(view, size);

            const auto add = [&](const std::string& name, Position p)
            {
                if (output.PixelAt(p.x, p.y).character != " ")
                    elements[name].push_back(p);
            };
            const auto perimeter = [&](const std::string& name, Rect r)
            {
                for (int x = r.position.x; x < r.position.x + r.size.width; ++x)
                {
                    add(name, {x, r.position.y});
                    add(name, {x, r.position.y + r.size.height - 1});
                }
                for (int row = r.position.y + 1; row < r.position.y + r.size.height - 1; ++row)
                {
                    add(name, {r.position.x, row});
                    add(name, {r.position.x + r.size.width - 1, row});
                }
            };
            perimeter("cadre", arena);
            for (int x = arena.position.x + 1; x <= arena.position.x + 5; ++x)
                add("trace", {x, y});
            const auto center = view.toScreen(game.getMonolithe().getPosition());
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -2; dx <= 1; ++dx)
                    add("monolithe", {center.x + dx, center.y + dy});

            const auto p = view.monsterToScreen(selected->getPosition());
            compact = output.PixelAt(p.x, p.y).character == "m";
            for (const auto* monster : {static_cast<const Core::Monster*>(selected), other})
            {
                const auto c = view.monsterToScreen(monster->getPosition());
                const std::string name = monster == selected ? "monstre selectionne" : "monstre";
                if (compact)
                    add(name, c);
                else
                {
                    for (int dy = -1; dy <= 1; ++dy)
                        for (int dx = -2; dx <= 2; ++dx)
                            add(name, {c.x + dx, c.y + dy});
                    for (int dx = -2; dx <= 2; ++dx)
                        elements["barre de vie"].push_back({c.x + dx, c.y - 3});
                }
            }
            if (compact)
            {
                add("selection", {p.x - 1, p.y});
                add("selection", {p.x + 1, p.y});
            }
            else
                perimeter("selection", {{p.x - 3, p.y - 2}, {7, 5}});
        }

        void expectColor(const std::string& name, ftxui::Color color) const
        {
            SCOPED_TRACE(name);
            ASSERT_TRUE(elements.contains(name));
            for (const auto p : elements.at(name))
                EXPECT_EQ(output.PixelAt(p.x, p.y).foreground_color, color) << p.x << ',' << p.y;
        }
    };

    const std::vector<Size> sizes{{80, 24}, {64, 30}, {120, 40}};
}

TEST(Palette, EachArenaElementHasItsSemanticColour)
{
    for (const auto size : sizes)
    {
        SCOPED_TRACE(std::to_string(size.width) + "x" + std::to_string(size.height));
        Scene scene{size};
        scene.expectColor("monstre", ftxui::Color::Red);
        scene.expectColor("monstre selectionne", ftxui::Color::Red);
        scene.expectColor("monolithe", ftxui::Color::Cyan);
        scene.expectColor("selection", ftxui::Color::Yellow);
        scene.expectColor("cadre", ftxui::Color::GrayLight);
        scene.expectColor("trace", ftxui::Color::White);
        EXPECT_EQ(scene.elements.at("trace").size(), 5u);
        if (scene.compact)
            continue; // No health bar in compact mode.
        const auto& bar = scene.elements.at("barre de vie");
        for (const auto p : bar) // Full life: green over the whole bar.
            EXPECT_EQ(scene.output.PixelAt(p.x, p.y).background_color, ftxui::Color::Green);
    }
}

TEST(Palette, SpriteSceneExists)
{
    // Guards the health bar assertions above against an all-compact size list.
    EXPECT_FALSE(Scene({120, 40}).compact);
}

TEST(Palette, ArenaElementsSharingAColourHaveDistinctGlyphs)
{
    for (const auto size : {Size{80, 24}, Size{64, 30}})
    {
        SCOPED_TRACE(std::to_string(size.width) + "x" + std::to_string(size.height));
        const Scene scene{size};
        // A selected and an unselected monster are the same element.
        std::map<std::string, std::set<std::string>> owners; // colour + glyph -> elements
        for (const auto& [name, cells] : scene.elements)
        {
            if (name == "barre de vie")
                continue; // Blank cells: only its background is drawn.
            for (const auto p : cells)
            {
                const auto& pixel = scene.output.PixelAt(p.x, p.y);
                owners[pixel.foreground_color.Print(false) + " " + pixel.character].insert(
                    name == "monstre selectionne" ? "monstre" : name);
            }
        }
        ASSERT_FALSE(owners.empty());
        for (const auto& [signature, names] : owners)
            EXPECT_EQ(names.size(), 1u) << signature;
    }
}

TEST(Palette, GrimoirePreviewTakesTheElementColour)
{
    const auto& catalog = Core::prototypeCatalog();
    Core::Progression progression{catalog, std::nullopt, {"water.triangle", {}}};
    progression.grantSpell("fire.circle");
    progression.grantSpell("water.triangle");
    Core::Game game;
    Terminal::GameView view{game, catalog, &progression};
    Core::Destructible* monolithe = &game.getMonolithe();
    ASSERT_EQ(game.castAreaSpell(Core::Spell{{100, Core::Damage::Fire}}, {&monolithe, 1}), 1u);
    const Size size{80, 24};
    render(view, size);
    const auto click = [&](Terminal::GameView::MenuCommand command)
    {
        const auto p = view.getButtonBounds(command).position;
        mouse(view, p, true, 0ms);
        mouse(view, p, false, 10ms);
    };
    click(Terminal::GameView::MenuCommand::Grimoire);
    std::map<std::string, ftxui::Color> expected{
        {"Cercle de feu", ftxui::Color::DarkOrange}, {"Soutien Eau", ftxui::Color::Blue}};
    for (int page = 0; page < 3; ++page)
    {
        const auto output = render(view, size);
        for (const auto& [label, color] : expected)
        {
            if (output.ToString().find(label) == std::string::npos)
                continue;
            SCOPED_TRACE(label);
            int stars = 0;
            for (int y = 0; y < size.height; ++y)
                for (int x = 0; x < size.width; ++x)
                    if (output.PixelAt(x, y).character == "*")
                    {
                        ++stars;
                        EXPECT_EQ(output.PixelAt(x, y).foreground_color, color);
                    }
            EXPECT_GT(stars, 0);
            expected.erase(label);
            break;
        }
        click(Terminal::GameView::MenuCommand::Next);
        render(view, size);
    }
    EXPECT_TRUE(expected.empty());
}

TEST(Palette, ImpactDuringAGestureKeepsSharedColoursDistinct)
{
    for (const auto size : {Size{80, 24}, Size{64, 30}})
    {
        SCOPED_TRACE(std::to_string(size.width) + "x" + std::to_string(size.height));
        Core::Game game;
        auto& target = game.spawnMonster({Core::Arena::center.x + 25, Core::Arena::center.y});
        Terminal::GameView view{game};
        render(view, size);
        const auto p = view.monsterToScreen(target.getPosition());
        const auto arena = view.getArenaBounds();
        const int y = arena.position.y + 1;
        mouse(view, p, true, 0ms);
        mouse(view, p, false, 10ms);
        mouse(view, {arena.position.x + 1, y}, true, 50ms); // Gesture begun during the impact.
        mouse(view, {arena.position.x + 5, y}, true, 60ms);
        view.onUpdate(0.05f, start + 60ms);
        auto output = render(view, size);
        const bool compact = output.PixelAt(p.x, p.y).character == "m";
        const int numberRow = compact ? p.y - 1 : p.y - 4;

        const auto expect = [&](Position cell, const std::string& glyph, ftxui::Color color)
        {
            EXPECT_EQ(output.PixelAt(cell.x, cell.y).character, glyph) << cell.x << ',' << cell.y;
            EXPECT_EQ(output.PixelAt(cell.x, cell.y).foreground_color, color) << cell.x << ',' << cell.y;
        };
        const auto expectFrameAndTrace = [&]
        {
            expect({arena.position.x, arena.position.y}, "+", ftxui::Color::GrayLight);
            expect({arena.position.x + 1, arena.position.y}, "-", ftxui::Color::GrayLight);
            expect({arena.position.x + 3, y}, "*", ftxui::Color::White);
        };
        expectFrameAndTrace();
        expect({p.x - 1, numberRow}, "-", ftxui::Color::White);
        if (!compact) // No sparks in compact mode.
            for (const int dx : {-2, 2})
                expect({p.x + dx, p.y}, "+", ftxui::Color::White);
        // Only the trace draws a white star.
        for (int row = arena.position.y; row < arena.position.y + arena.size.height; ++row)
            for (int x = arena.position.x; x < arena.position.x + arena.size.width; ++x)
                if (output.PixelAt(x, row).character == "*" &&
                    output.PixelAt(x, row).foreground_color == ftxui::Color::White)
                    EXPECT_EQ(row, y);

        view.onUpdate(0.57f, start + 620ms);
        output = render(view, size);
        expectFrameAndTrace();
        // The fading number is dark grey: its "-" differs from the light grey frame.
        expect({p.x - 1, numberRow - 1}, "-", ftxui::Color::GrayDark);
    }
}

TEST(Palette, ImpactSparksNeverOverwriteTheArenaFrame)
{
    const Size size{64, 30};
    Core::Game probe;
    Terminal::GameView projection{probe};
    render(projection, size);
    const auto arena = projection.getArenaBounds();
    for (const int column : {arena.position.x, arena.position.x + arena.size.width - 1})
    {
        SCOPED_TRACE(column);
        // A world position, possibly outside the arena, whose outer spark falls on the frame.
        const int side = column == arena.position.x ? -1 : 1;
        const int wanted = column - 2 * side;
        int worldX = Core::Arena::center.x;
        while (projection.toScreen({worldX, Core::Arena::center.y}).x != wanted && std::abs(worldX) < 1000)
            worldX += side;
        ASSERT_EQ(projection.toScreen({worldX, Core::Arena::center.y}).x, wanted);

        Core::Game game;
        auto& target = game.spawnMonster({worldX, Core::Arena::center.y});
        Terminal::GameView view{game};
        render(view, size);
        const auto p = view.monsterToScreen(target.getPosition());
        ASSERT_EQ(p.x + 2 * side, column);
        game.selectMonster(&target);
        mouse(view, {arena.position.x + 2, arena.position.y + 2}, true, 0ms);
        mouse(view, {arena.position.x + 2, arena.position.y + 2}, false, 10ms);
        ASSERT_LT(target.getLife(), target.getMaxLife());
        for (const float elapsed : {0.05f, 0.1f}) // Lit, then fading.
        {
            view.onUpdate(elapsed);
            const auto output = render(view, size);
            const auto& pixel = output.PixelAt(column, p.y);
            EXPECT_NE(pixel.character, "+");
            EXPECT_NE(pixel.character, ".");
        }
    }
}
