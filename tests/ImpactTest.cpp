#include "Game.hpp"
#include "../src/terminal/GameView.hpp"
#include "../src/rendering/RenderHelper.hpp"

#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <gtest/gtest.h>
#include <string>

namespace
{
    constexpr Size sprites{120, 40};
    constexpr Size compact{80, 24};

    ftxui::Screen render(Terminal::GameView& view, Size size)
    {
        auto output = ftxui::Screen::Create(ftxui::Dimension::Fixed(size.width), ftxui::Dimension::Fixed(size.height));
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

    std::string row(const ftxui::Screen& output, Position start, int width)
    {
        std::string text;
        for (int x = start.x; x < start.x + width; ++x)
            text += output.PixelAt(x, start.y).character;
        return text;
    }

    ftxui::Color color(const ftxui::Screen& output, Position p)
    {
        return output.PixelAt(p.x, p.y).foreground_color;
    }

    struct Fixture
    {
        Core::Game game;
        Core::Monster& target;
        Terminal::GameView view;
        Position center;
        explicit Fixture(Size size, float life = 60.f)
            : target(game.spawnMonster({Core::Arena::center.x + 25, Core::Arena::center.y})), view(game)
        {
            target.onTakingDamage({60.f - life, Core::Damage::Normal});
            render(view, size);
            center = view.monsterToScreen(target.getPosition());
        }
    };
}

TEST(Impact, SpritesShowFlashSparksAndRisingNumberAtFixedInstants)
{
    Fixture f{sprites};
    const auto p = f.center;
    click(f.view, p);
    EXPECT_FLOAT_EQ(f.target.getLife(), 40.f);

    f.view.onUpdate(0.05f);
    auto output = render(f.view, sprites);
    EXPECT_EQ(row(output, {p.x - 2, p.y - 1}, 5), R"(/\_/\)");
    EXPECT_EQ(color(output, {p.x - 2, p.y - 1}), ftxui::Color::White);
    EXPECT_EQ(color(output, {p.x - 1, p.y}), ftxui::Color::White);
    for (const int dx : {-2, 2})
    {
        EXPECT_EQ(output.PixelAt(p.x + dx, p.y).character, "*");
        EXPECT_EQ(color(output, {p.x + dx, p.y}), ftxui::Color::White);
    }
    EXPECT_EQ(row(output, {p.x - 1, p.y - 4}, 3), "-20");
    EXPECT_EQ(color(output, {p.x - 1, p.y - 4}), ftxui::Color::White);

    f.view.onUpdate(0.1f); // 150 ms
    output = render(f.view, sprites);
    EXPECT_EQ(color(output, {p.x - 2, p.y - 1}), ftxui::Color::Yellow);
    for (const int dx : {-2, 2})
    {
        EXPECT_EQ(output.PixelAt(p.x + dx, p.y).character, ".");
        EXPECT_EQ(color(output, {p.x + dx, p.y}), ftxui::Color::GrayDark);
    }
    EXPECT_EQ(row(output, {p.x - 1, p.y - 4}, 3), "-20");

    f.view.onUpdate(0.1f); // 250 ms
    output = render(f.view, sprites);
    EXPECT_EQ(row(output, {p.x - 2, p.y}, 5), " o o "); // sparks are over
    EXPECT_EQ(row(output, {p.x - 1, p.y - 4}, 3), "-20");

    f.view.onUpdate(0.2f); // 450 ms: one cell higher
    output = render(f.view, sprites);
    EXPECT_EQ(row(output, {p.x - 1, p.y - 4}, 3), "   ");
    EXPECT_EQ(row(output, {p.x - 1, p.y - 5}, 3), "-20");
    EXPECT_EQ(color(output, {p.x - 1, p.y - 5}), ftxui::Color::White);

    f.view.onUpdate(0.2f); // 650 ms: fading
    output = render(f.view, sprites);
    EXPECT_EQ(row(output, {p.x - 1, p.y - 5}, 3), "-20");
    EXPECT_EQ(color(output, {p.x - 1, p.y - 5}), ftxui::Color::GrayLight);

    f.view.onUpdate(0.1f); // 750 ms: gone
    output = render(f.view, sprites);
    EXPECT_EQ(row(output, {p.x - 1, p.y - 5}, 3), "   ");
    EXPECT_FLOAT_EQ(f.target.getLife(), 40.f);
}

TEST(Impact, ValidClickChangesOnlyTargetSparksAndNumber)
{
    for (const auto size : {sprites, compact})
    {
        Fixture f{size};
        f.game.selectMonster(&f.target);
        const auto before = render(f.view, size);
        click(f.view, f.center);
        const auto after = render(f.view, size);
        const auto arena = f.view.getArenaBounds();
        const auto p = f.center;
        // Sprite, health bar, selection frame and the low number row; compact glyph and number row.
        const Rect allowed = size.width == sprites.width
            ? Rect{{p.x - 3, p.y - 4}, {7, 7}} : Rect{{p.x - 1, p.y - 1}, {3, 2}};
        int changed = 0;
        for (int y = arena.position.y; y < arena.position.y + arena.size.height; ++y)
            for (int x = arena.position.x; x < arena.position.x + arena.size.width; ++x)
            {
                const auto& a = before.PixelAt(x, y);
                const auto& b = after.PixelAt(x, y);
                if (a.character == b.character && a.foreground_color == b.foreground_color &&
                    a.background_color == b.background_color)
                    continue;
                ++changed;
                EXPECT_TRUE(Render::contains(allowed, {x, y})) << size.width << ": " << x << "," << y;
            }
        EXPECT_GT(changed, 0);
    }
}

TEST(Impact, KilledTargetFlashesThenFadesAtItsLastPosition)
{
    for (const auto size : {sprites, compact})
    {
        Fixture f{size, 20.f};
        const auto p = f.center;
        click(f.view, p);
        ASSERT_FALSE(f.target.isAlive());
        const Position glyph = size.width == sprites.width ? Position{p.x - 2, p.y - 1} : p;
        const int numberRow = size.width == sprites.width ? p.y - 4 : p.y - 1;
        // The basic spell sparks run in parallel with the death effect, in sprite mode only.
        const auto expectSparks = [&](const ftxui::Screen& output, const char* glyph, ftxui::Color expected)
        {
            if (size.width != sprites.width)
                return;
            for (const int dx : {-2, 2})
            {
                EXPECT_EQ(output.PixelAt(p.x + dx, p.y).character, glyph);
                if (std::string(glyph) != " ")
                    EXPECT_EQ(color(output, {p.x + dx, p.y}), expected);
            }
        };

        f.view.onUpdate(0.05f);
        auto output = render(f.view, size);
        EXPECT_EQ(output.PixelAt(glyph.x, glyph.y).character, size.width == sprites.width ? "/" : "m");
        EXPECT_EQ(color(output, glyph), ftxui::Color::White);
        EXPECT_EQ(row(output, {p.x - 1, numberRow}, 3), "-20");
        expectSparks(output, "*", ftxui::Color::White);

        f.view.onUpdate(0.1f); // 150 ms
        output = render(f.view, size);
        EXPECT_EQ(output.PixelAt(glyph.x, glyph.y).character, "x");
        EXPECT_EQ(color(output, glyph), ftxui::Color::GrayLight);
        expectSparks(output, ".", ftxui::Color::GrayDark);

        f.view.onUpdate(0.15f); // 300 ms
        output = render(f.view, size);
        EXPECT_EQ(output.PixelAt(glyph.x, glyph.y).character, ".");
        EXPECT_EQ(color(output, glyph), ftxui::Color::GrayDark);
        expectSparks(output, " ", ftxui::Color::Default);

        f.view.onUpdate(0.15f); // 450 ms: the number still rises, the body is gone
        output = render(f.view, size);
        EXPECT_EQ(output.PixelAt(glyph.x, glyph.y).character, " ");
        EXPECT_EQ(row(output, {p.x - 1, numberRow - 1}, 3), "-20");
    }
}

TEST(Impact, EmptyCellClickHitsSelectedTargetWherever)
{
    Fixture f{sprites};
    f.game.selectMonster(&f.target);
    const auto arena = f.view.getArenaBounds();
    const Position empty{arena.position.x + 2, arena.position.y + arena.size.height - 3};
    const auto before = render(f.view, sprites);
    click(f.view, empty);
    EXPECT_FLOAT_EQ(f.target.getLife(), 40.f);
    const auto output = render(f.view, sprites);
    EXPECT_EQ(output.PixelAt(empty.x, empty.y).character, before.PixelAt(empty.x, empty.y).character);
    EXPECT_EQ(color(output, {f.center.x - 2, f.center.y - 1}), ftxui::Color::White);
    EXPECT_EQ(output.PixelAt(f.center.x - 2, f.center.y).character, "*");
    EXPECT_EQ(row(output, {f.center.x - 1, f.center.y - 4}, 3), "-20");
}

TEST(Impact, RapidClicksRestartFlashAndReplaceNumber)
{
    Fixture f{sprites};
    const auto p = f.center;
    click(f.view, p);
    f.view.onUpdate(0.4f); // first number is high
    click(f.view, p);
    EXPECT_FLOAT_EQ(f.target.getLife(), 20.f);
    f.view.onUpdate(0.05f);
    const auto output = render(f.view, sprites);
    EXPECT_EQ(color(output, {p.x - 2, p.y - 1}), ftxui::Color::White);
    EXPECT_EQ(output.PixelAt(p.x + 2, p.y).character, "*");
    EXPECT_EQ(row(output, {p.x - 1, p.y - 4}, 3), "-20");
    EXPECT_EQ(row(output, {p.x - 1, p.y - 5}, 3), "   ");
}

TEST(Impact, NumberShowsLifeActuallyRemoved)
{
    {
        Fixture f{compact};
        f.target.setResistance(Core::Damage::Normal, 50.f);
        click(f.view, f.center);
        const auto output = render(f.view, compact);
        EXPECT_EQ(row(output, {f.center.x - 1, f.center.y - 1}, 3), "-10");
    }
    {
        Fixture f{compact, 5.f};
        click(f.view, f.center);
        const auto output = render(f.view, compact);
        EXPECT_EQ(row(output, {f.center.x - 1, f.center.y - 1}, 3), " -5");
    }
}

TEST(Impact, BannerAnnouncesTheLifeTheArenaNumberShows)
{
    struct Case { float life; float resistance; std::string number; };
    // Normal hit, killing blow capped by remaining life, 50% resistance, fractional life rounded.
    for (const auto& c : {Case{60.f, 0.f, "-20"}, Case{5.f, 0.f, "-5"}, Case{60.f, 50.f, "-10"},
                          Case{2.4f, 0.f, "-2"}})
    {
        Fixture f{sprites, c.life};
        f.target.setResistance(Core::Damage::Normal, c.resistance);
        const auto p = f.center;
        click(f.view, p);
        f.view.onUpdate(0.05f);
        const auto output = render(f.view, sprites);
        const Position start{p.x - int(c.number.size() - 1) / 2, p.y - 4};
        EXPECT_EQ(row(output, start, int(c.number.size())), c.number) << c.life;
        EXPECT_NE(output.ToString().find("Sort de base : " + c.number + " PV sur la cible."), std::string::npos)
            << c.life << " PV, " << c.resistance << "%";
    }
}

TEST(Impact, ImmuneTargetBannerAnnouncesNoLoss)
{
    Fixture f{sprites};
    f.target.setResistance(Core::Damage::Normal, 100.f);
    const auto p = f.center;
    click(f.view, p);
    EXPECT_FLOAT_EQ(f.target.getLife(), 60.f);
    f.view.onUpdate(0.05f);
    const auto output = render(f.view, sprites);
    EXPECT_EQ(row(output, {p.x - 1, p.y - 4}, 3), "   ");
    EXPECT_NE(output.ToString().find("Sort de base : aucun PV retire."), std::string::npos);
    EXPECT_EQ(output.ToString().find(" PV sur la cible."), std::string::npos);
}
