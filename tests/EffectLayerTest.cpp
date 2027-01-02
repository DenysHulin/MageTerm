// T14: timed effect layer (docs/VISUALS.md R4 and layer order of section 5).
#include "Game.hpp"
#include "../src/core/Arena.hpp"
#include "../src/rendering/RenderHelper.hpp"
#include "../src/terminal/EffectLayer.hpp"
#include "../src/terminal/GameView.hpp"

#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <gtest/gtest.h>
#include <cmath>
#include <cstdlib>
#include <string>

namespace
{
    ftxui::Screen blank(Size size)
    {
        return ftxui::Screen::Create(ftxui::Dimension::Fixed(size.width), ftxui::Dimension::Fixed(size.height));
    }

    ftxui::Screen render(Terminal::GameView& view, Size size)
    {
        auto output = blank(size);
        view.render(output);
        return output;
    }

    void click(Terminal::GameView& view, Position position)
    {
        ftxui::Mouse event;
        event.button = ftxui::Mouse::Left;
        event.motion = ftxui::Mouse::Pressed;
        event.x = position.x;
        event.y = position.y;
        view.onMouse(event);
        event.motion = ftxui::Mouse::Released;
        view.onMouse(event);
    }

    Terminal::EffectLayer::Draw glyph(char character)
    {
        return [character](ftxui::Screen& screen, float) { Render::drawChar(screen, {0, 0}, character); };
    }
}

TEST(EffectLayer, EffectIsAFunctionOfElapsedTimeUntilItsDurationEnds)
{
    for (const int milliseconds : {0, 100, 250, 399, 400})
    {
        Terminal::EffectLayer effects;
        effects.add(Terminal::Plane::Point, 0.4f, [](ftxui::Screen& screen, float age)
        {
            Render::drawChar(screen, {0, 0}, age < 0.1f ? '+' : age < 0.25f ? 'x' : '.');
        });
        effects.advance(milliseconds / 1000.f);
        const char expected = milliseconds < 100 ? '+' : milliseconds < 250 ? 'x' : milliseconds < 400 ? '.' : ' ';
        // Drawing twice gives the same frame: drawing changes nothing.
        for (int frame = 0; frame < 2; ++frame)
        {
            auto output = blank({1, 1});
            effects.draw(output, Terminal::Plane::Point);
            EXPECT_EQ(output.PixelAt(0, 0).character, std::string(1, expected)) << milliseconds;
        }
    }
}

TEST(EffectLayer, DrawsOnlyTheRequestedPlaneAndTheNewestEffectWins)
{
    Terminal::EffectLayer effects;
    effects.add(Terminal::Plane::Point, 1.f, glyph('a'));
    effects.add(Terminal::Plane::Point, 1.f, glyph('b'));
    effects.add(Terminal::Plane::Zone, 1.f, glyph('z'));
    auto output = blank({1, 1});
    effects.draw(output, Terminal::Plane::Point);
    EXPECT_EQ(output.PixelAt(0, 0).character, "b");
    // An owner's new effect replaces its previous one.
    const int owner = 0;
    effects.add(Terminal::Plane::Point, 1.f, glyph('c'), &owner);
    effects.add(Terminal::Plane::Point, 1.f, glyph('d'), &owner);
    effects.remove(&owner);
    output = blank({1, 1});
    effects.draw(output, Terminal::Plane::Point);
    EXPECT_EQ(output.PixelAt(0, 0).character, "b");
    effects.clear();
    output = blank({1, 1});
    effects.draw(output, Terminal::Plane::Point);
    EXPECT_EQ(output.PixelAt(0, 0).character, " ");
}

TEST(EffectLayer, DeathShowsItsPhasesUnderASelectionFrameAndAHealthBar)
{
    constexpr Size size{120, 40};
    for (const int milliseconds : {0, 100, 250, 399, 400})
    {
        Core::Game game;
        auto& target = game.spawnMonster({Core::Arena::center.x + 25, Core::Arena::center.y});
        target.onTakingDamage({50.f, Core::Damage::Normal});
        Terminal::GameView view{game};
        render(view, size);
        const auto p = view.monsterToScreen(target.getPosition());
        click(view, p);
        ASSERT_FALSE(target.isAlive());
        view.onUpdate(milliseconds / 1000.f);

        auto output = render(view, size);
        const auto sprite = [&](int x, int y) { return output.PixelAt(p.x + x, p.y + y); };
        const std::string expected = milliseconds < 100 ? "/" : milliseconds < 250 ? "x" : milliseconds < 400 ? "." : " ";
        EXPECT_EQ(sprite(-2, -1).character, expected) << milliseconds;
        if (milliseconds == 400)
            continue;
        EXPECT_EQ(sprite(-2, -1).foreground_color, ftxui::Color(milliseconds < 100 ? ftxui::Color::White
            : milliseconds < 250 ? ftxui::Color::GrayLight : ftxui::Color::GrayDark));

        // A newcomer takes the freed spot: its health bar and selection frame
        // cross the dying sprite and stay whole.
        const auto monolithe = game.getMonolithe().getPosition();
        const auto center = view.toScreen(monolithe);
        const auto scale = view.toScreen({monolithe.x + 100, monolithe.y + 100});
        const auto world = [](int cells, int perHundred) { return int(std::lround(cells * 100.f / perHundred)); };
        auto& newcomer = game.spawnMonster({monolithe.x + world(p.x + 3 - center.x, scale.x - center.x),
                                            monolithe.y + world(3, scale.y - center.y)});
        game.selectMonster(&newcomer);
        output = render(view, size);
        const auto q = view.monsterToScreen(newcomer.getPosition());
        // The bar row and the frame's left side both fall on dying sprite rows.
        ASSERT_LE(std::abs(q.y - 3 - p.y), 1);
        ASSERT_LE(std::abs(q.x - 3 - p.x), 2);
        for (int x = q.x - 2; x <= q.x + 2; ++x)
            EXPECT_EQ(output.PixelAt(x, q.y - 3).background_color, ftxui::Color(ftxui::Color::Green))
                << milliseconds << ": " << x;
        for (int y = q.y - 2; y <= q.y + 2; ++y)
            for (const int x : {q.x - 3, q.x + 3})
                EXPECT_EQ(output.PixelAt(x, y).foreground_color, ftxui::Color(ftxui::Color::Yellow))
                    << milliseconds << ": " << x << "," << y;
    }
}

TEST(EffectLayer, LaterDeathIsDrawnOverTheSparksOfAnEarlierOne)
{
    constexpr Size size{120, 40};
    Core::Game game;
    Terminal::GameView view{game};
    render(view, size);
    // Kills a newcomer displayed at the requested cell.
    const auto killAt = [&](Position cell)
    {
        const auto monolithe = game.getMonolithe().getPosition();
        const auto center = view.toScreen(monolithe);
        const auto scale = view.toScreen({monolithe.x + 100, monolithe.y + 100});
        const auto world = [](int cells, int perHundred) { return int(std::lround(cells * 100.f / perHundred)); };
        auto& monster = game.spawnMonster({monolithe.x + world(cell.x - center.x, scale.x - center.x),
                                           monolithe.y + world(cell.y - center.y, scale.y - center.y)});
        monster.onTakingDamage({50.f, Core::Damage::Normal});
        render(view, size);
        const auto shown = view.monsterToScreen(monster.getPosition());
        EXPECT_EQ(shown.x, cell.x);
        EXPECT_EQ(shown.y, cell.y);
        click(view, shown);
        EXPECT_FALSE(monster.isAlive());
    };
    killAt({70, 15});
    view.onUpdate(0.05f);
    killAt({71, 15});
    const auto output = render(view, size);
    // (72,15) holds the first spark and the second monster's right eye.
    EXPECT_EQ(output.PixelAt(72, 15).character, "o");
}
