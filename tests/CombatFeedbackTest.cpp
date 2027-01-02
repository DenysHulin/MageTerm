// T16: combat feedback (docs/EFFECTS.md 5) at fixed instants.
#include "Game.hpp"
#include "spells/SpellCatalog.hpp"
#include "../src/core/Arena.hpp"
#include "../src/terminal/GameView.hpp"

#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <ftxui/screen/terminal.hpp>
#include <gtest/gtest.h>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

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

    struct PaletteGuard
    {
        ftxui::Terminal::Color previous = ftxui::Terminal::ColorSupport();
        PaletteGuard() { ftxui::Terminal::SetColorSupport(ftxui::Terminal::Color::Palette256); }
        ~PaletteGuard() { ftxui::Terminal::SetColorSupport(previous); }
    };

    // Holds the left button along the cells, releases, then lets recognition happen.
    void gesture(Terminal::GameView& view, const std::vector<Position>& cells)
    {
        static std::chrono::milliseconds time{0}; // Gestures never share an instant.
        const Input::LeftGestureInput::TimePoint start{};
        ftxui::Mouse event;
        event.button = ftxui::Mouse::Left;
        event.motion = ftxui::Mouse::Pressed;
        for (const auto cell : cells)
        {
            event.x = cell.x;
            event.y = cell.y;
            view.onMouse(event, start + (time += std::chrono::milliseconds{1}));
        }
        event.motion = ftxui::Mouse::Released;
        view.onMouse(event, start + time);
        time += std::chrono::milliseconds{500};
        view.onUpdate(0.f, start + time);
        ASSERT_TRUE(view.getLastRecognition());
        ASSERT_TRUE(view.getLastRecognition()->match);
    }

    void circle(Terminal::GameView& view, Position center, int radius)
    {
        std::vector<Position> cells;
        for (int i = 0; i <= 64; ++i)
        {
            const float angle = 2.f * std::numbers::pi_v<float> * i / 64.f;
            cells.push_back({center.x + int(std::lround(radius * std::cos(angle))),
                             center.y + int(std::lround(radius * std::sin(angle) / 2.f))});
        }
        gesture(view, cells);
    }

    void triangle(Terminal::GameView& view, Position center)
    {
        const Position left{center.x - 9, center.y + 4};
        gesture(view, {left, {center.x, center.y - 5}, {center.x + 9, center.y + 4}, left});
    }

    // The sign beside a hit target at a fixed instant after the impact.
    void expectSign(const ftxui::Screen& output, Position cell, int ms, const std::string& sign, ftxui::Color element)
    {
        SCOPED_TRACE(std::to_string(cell.x) + "," + std::to_string(cell.y));
        EXPECT_EQ(output.PixelAt(cell.x, cell.y).character, ms < 100 ? sign : ms < 200 ? "." : " ");
        if (ms < 200)
            EXPECT_EQ(color(output, cell), ms < 100 ? element : ftxui::Color(ftxui::Color::GrayDark));
    }

    // Removes the first wave so that only the test's monsters take up room.
    void clearWave(Core::Game& game)
    {
        for (const auto& monster : game.getMonsters())
            monster->onTakingDamage({1000.f, Core::Damage::Normal});
    }

    // Spawns a monster displayed at the requested free cell.
    Core::Monster& spawnAt(Core::Game& game, Terminal::GameView& view, Position cell)
    {
        const auto monolithe = game.getMonolithe().getPosition();
        const auto center = view.toScreen(monolithe);
        const auto scale = view.toScreen({monolithe.x + 100, monolithe.y + 100});
        const auto world = [](int cells, int perHundred) { return int(std::lround(cells * 100.f / perHundred)); };
        return game.spawnMonster({monolithe.x + world(cell.x - center.x, scale.x - center.x),
                                  monolithe.y + world(cell.y - center.y, scale.y - center.y)});
    }

    // Burn without any feedback from the view: pulses of 2 PV every second.
    void ignite(Core::Game& game, Core::Destructible& entity)
    {
        const auto& effect = *Core::prototypeCatalog().findSpell("fire.circle")->circleDamage;
        Core::Destructible* targets[] = {&entity};
        ASSERT_EQ(game.castAreaSpell(effect.makeSpell({}), targets), 1u);
    }
}

TEST(CombatFeedback, MonsterAttackFlashesTheMonolithShowsItsNumberAndAlertsTheFrame)
{
    for (const auto size : {sprites, compact})
    {
        SCOPED_TRACE(size.width);
        Core::Game game;
        game.spawnMonster({Core::Arena::center.x + 4, Core::Arena::center.y});
        Terminal::GameView view{game};
        auto output = render(view, size);
        const auto arena = view.getArenaBounds();
        const auto corner = arena.position;
        const auto c = view.toScreen(game.getMonolithe().getPosition());
        EXPECT_EQ(color(output, corner), ftxui::Color::GrayLight);

        game.onUpdate(.01f); // The monster is in range: 10 PV.
        view.onUpdate(.01f);
        ASSERT_FLOAT_EQ(game.getMonolithe().getLife(), 90.f);

        int elapsed = 0;
        for (const int ms : {0, 99, 100, 199, 200, 350, 600, 699, 700})
        {
            SCOPED_TRACE(ms);
            view.onUpdate((ms - elapsed) / 1000.f);
            elapsed = ms;
            output = render(view, size);
            EXPECT_EQ(color(output, {c.x - 1, c.y}),
                      ftxui::Color(ms < 100 ? ftxui::Color::White : ftxui::Color::Cyan));
            const ftxui::Color frame = ms < 200 ? ftxui::Color::RedLight : ftxui::Color::GrayLight;
            EXPECT_EQ(color(output, corner), frame);
            EXPECT_EQ(color(output, {corner.x + arena.size.width - 1, corner.y + arena.size.height - 1}), frame);
            const Position number{c.x - 1, ms < 350 ? c.y - 2 : c.y - 3};
            EXPECT_EQ(row(output, number, 3), ms < 700 ? "-10" : "   ");
            if (ms < 700)
                EXPECT_EQ(color(output, number),
                          ftxui::Color(ms < 600 ? ftxui::Color::RedLight : ftxui::Color::GrayDark));
        }
    }
}

TEST(CombatFeedback, DamagesWithinHalfASecondShareOneNumberFlashAndAlert)
{
    Core::Game game;
    Terminal::GameView view{game};
    render(view, sprites);
    const auto corner = view.getArenaBounds().position;
    const auto c = view.toScreen(game.getMonolithe().getPosition());
    const auto hit = [&](float amount)
    {
        game.getMonolithe().onTakingDamage({amount, Core::Damage::Normal});
        view.onUpdate(0.f);
    };
    const auto expect = [&](bool flash, bool alert, const std::string& number, Position at)
    {
        const auto output = render(view, sprites);
        EXPECT_EQ(color(output, {c.x - 1, c.y}), ftxui::Color(flash ? ftxui::Color::White : ftxui::Color::Cyan));
        EXPECT_EQ(color(output, corner), ftxui::Color(alert ? ftxui::Color::RedLight : ftxui::Color::GrayLight));
        EXPECT_EQ(row(output, at, 3), number);
    };
    const Position low{c.x - 1, c.y - 2}, high{c.x - 1, c.y - 3};

    hit(10.f);
    expect(true, true, "-10", low);
    view.onUpdate(.3f);
    hit(10.f); // One number with the total, its timing unchanged, no new flash or alert.
    expect(false, false, "-20", low);
    view.onUpdate(.1f); // 400 ms
    expect(false, false, "-20", high);
    view.onUpdate(.1f); // 500 ms: a new number, flash and alert.
    hit(5.f);
    expect(true, true, " -5", low);
    view.onUpdate(.25f);
    expect(false, false, " -5", low);
}

TEST(CombatFeedback, PulseSoonAfterAClickJoinsItsNumberAndAClickAlwaysReplacesIt)
{
    for (const auto size : {sprites, compact})
    {
        SCOPED_TRACE(size.width);
        Core::Game game;
        clearWave(game);
        auto& target = game.spawnMonster({Core::Arena::center.x + 25, Core::Arena::center.y});
        Terminal::GameView view{game};
        render(view, size);
        ignite(game, target); // 30 PV left.

        game.onUpdate(.9f);
        view.onUpdate(.9f);
        render(view, size);
        const auto p = view.monsterToScreen(target.getPosition()); // The monster walked.
        const Position number{p.x - 1, size.width == sprites.width ? p.y - 4 : p.y - 1};
        const auto glyph = size.width == sprites.width ? Position{p.x - 2, p.y - 1} : p;
        click(view, p); // 10 PV left.
        view.onUpdate(.15f);
        game.onUpdate(.1f); // Pulse.
        view.onUpdate(0.f);
        auto output = render(view, size);
        EXPECT_EQ(row(output, number, 3), "-22");
        EXPECT_EQ(color(output, glyph), ftxui::Color::Red);

        click(view, p); // Lethal click: its own number only.
        output = render(view, size);
        EXPECT_EQ(row(output, number, 3), " -8");
        EXPECT_EQ(color(output, glyph), ftxui::Color::White);
    }
}

TEST(CombatFeedback, LethalPulseSoonAfterAClickStillPlaysTheWholeDeath)
{
    Core::Game game;
    clearWave(game);
    auto& target = game.spawnMonster({Core::Arena::center.x + 25, Core::Arena::center.y});
    target.onTakingDamage({8.f, Core::Damage::Normal});
    Terminal::GameView view{game};
    render(view, sprites);
    ignite(game, target); // 22 PV left.
    game.onUpdate(.9f);
    view.onUpdate(.9f);
    render(view, sprites);
    const auto p = view.monsterToScreen(target.getPosition());
    click(view, p); // 2 PV left.
    view.onUpdate(.1f);
    game.onUpdate(.1f);
    view.onUpdate(0.f);
    ASSERT_FALSE(target.isAlive());

    int elapsed = 0;
    for (const auto& [ms, glyph] : {std::pair{0, "/"}, {100, "x"}, {250, "."}, {399, "."}, {401, " "}})
    {
        SCOPED_TRACE(ms);
        view.onUpdate((ms - elapsed) / 1000.f);
        elapsed = ms;
        const auto output = render(view, sprites);
        EXPECT_EQ(output.PixelAt(p.x - 2, p.y - 1).character, glyph);
        EXPECT_EQ(row(output, {p.x - 1, ms < 350 ? p.y - 4 : p.y - 5}, 3), "-22");
    }
}

TEST(CombatFeedback, AttackThatDestroysTheMonolithWaitsSixHundredMsForThePanel)
{
    Core::Game game;
    Terminal::GameView view{game};
    render(view, sprites);
    const auto corner = view.getArenaBounds().position;
    game.getMonolithe().onTakingDamage({90.f, Core::Damage::Normal});
    view.onUpdate(0.f);
    view.onUpdate(.3f);
    game.getMonolithe().onTakingDamage({10.f, Core::Damage::Normal});
    view.onUpdate(0.f);
    auto output = render(view, sprites);
    EXPECT_EQ(color(output, corner), ftxui::Color::GrayLight); // Alerted 300 ms ago.
    view.onUpdate(.599f);
    EXPECT_EQ(render(view, sprites).ToString().find("PARTIE TERMINEE"), std::string::npos);
    view.onUpdate(.002f);
    EXPECT_NE(render(view, sprites).ToString().find("PARTIE TERMINEE"), std::string::npos);
}

TEST(CombatFeedback, RestartDropsTheAlert)
{
    Core::Game game;
    Terminal::GameView view{game};
    render(view, sprites);
    game.getMonolithe().onTakingDamage({10.f, Core::Damage::Normal});
    view.onUpdate(0.f);
    view.restart();
    view.onUpdate(0.f);
    const auto output = render(view, sprites);
    EXPECT_EQ(color(output, view.getArenaBounds().position), ftxui::Color::GrayLight);
}

TEST(CombatFeedback, NumberMovesAsideRatherThanCoverANeighboursSelection)
{
    for (const auto size : {sprites, compact})
    {
        SCOPED_TRACE(size.width);
        const bool full = size.width == sprites.width;
        Core::Game game;
        clearWave(game);
        Terminal::GameView view{game};
        render(view, size);
        const auto c = view.toScreen(game.getMonolithe().getPosition());
        const Position cell{c.x + (full ? 20 : 8), c.y + (full ? 5 : 2)};
        auto& target = spawnAt(game, view, cell);
        ignite(game, target);
        game.onUpdate(1.f); // The pulse waits for the view's next update.
        render(view, size);
        const auto p = view.monsterToScreen(target.getPosition());
        auto& neighbour = spawnAt(game, view, full ? Position{p.x + 3, p.y - 5} : Position{p.x + 2, p.y - 1});
        game.selectMonster(&neighbour);
        render(view, size);
        const auto q = view.monsterToScreen(neighbour.getPosition());
        ASSERT_EQ(q.x, p.x + (full ? 3 : 2));
        ASSERT_EQ(q.y, p.y - (full ? 5 : 1));
        view.onUpdate(0.f);
        const auto output = render(view, size);
        // The nominal spot starts at the target's column and crosses the selection.
        const Position side{full ? q.x - 3 : q.x - 1, full ? p.y - 4 : p.y - 1};
        EXPECT_EQ(side.x, p.x + (full ? 0 : 1));
        EXPECT_EQ(color(output, side), ftxui::Color::Yellow);
        EXPECT_NE(output.PixelAt(side.x, side.y).character, "-");
        EXPECT_EQ(row(output, {full ? p.x + 1 : p.x - 1, side.y}, 2), "-2");
    }
}

TEST(CombatFeedback, NumberNearAnArenaEdgeMovesInsideAndStaysWhole)
{
    for (const auto size : {sprites, compact})
    {
        for (const bool left : {true, false})
        {
            SCOPED_TRACE(std::to_string(size.width) + (left ? " left" : " right"));
            const bool full = size.width == sprites.width;
            Core::Game game;
            clearWave(game);
            Terminal::GameView view{game};
            render(view, size);
            const auto arena = view.getArenaBounds();
            const int edge = left ? arena.position.x + 1 : arena.position.x + arena.size.width - 2;
            auto& target = spawnAt(game, view, {edge, view.toScreen(game.getMonolithe().getPosition()).y + 5});
            render(view, size);
            const auto p = view.monsterToScreen(target.getPosition());
            ASSERT_EQ(p.x, edge);
            click(view, p);
            const auto output = render(view, size);
            // Centred, "-20" would put one glyph on the arena frame.
            const int y = full ? p.y - 4 : p.y - 1;
            EXPECT_EQ(row(output, {left ? edge : edge - 2, y}, 3), "-20");
            EXPECT_EQ(color(output, {left ? edge - 1 : edge + 1, y}), ftxui::Color::GrayLight);
        }
    }
}

TEST(CombatFeedback, FireCircleShowsItsSignBesideEachTargetWithinTheSelectionAndBar)
{
    PaletteGuard guard;
    Core::Game game;
    clearWave(game);
    Terminal::GameView view{game};
    render(view, sprites);
    const auto c = view.toScreen(game.getMonolithe().getPosition());
    auto& target = spawnAt(game, view, {c.x + 18, c.y});
    render(view, sprites);
    const auto p = view.monsterToScreen(target.getPosition());
    game.selectMonster(&target);

    circle(view, p, 8);
    ASSERT_LT(target.getLife(), 60.f);
    ASSERT_TRUE(target.isAlive());
    int elapsed = 0;
    for (const int ms : {0, 99, 100, 199, 200})
    {
        SCOPED_TRACE(ms);
        view.onUpdate((ms - elapsed) / 1000.f);
        elapsed = ms;
        const auto output = render(view, sprites);
        for (const int dx : {-2, 2})
            expectSign(output, {p.x + dx, p.y}, ms, "^", ftxui::Color::Palette256(208));
        for (const int x : {p.x - 3, p.x + 3})
            EXPECT_EQ(color(output, {x, p.y}), ftxui::Color::Yellow);
        EXPECT_EQ(output.PixelAt(p.x - 2, p.y - 3).background_color, ftxui::Color(ftxui::Color::Green));
    }
}

TEST(CombatFeedback, FireCircleShowsItsSignBesideTheMonolithAndOverADyingMonster)
{
    PaletteGuard guard;
    Core::Game game;
    clearWave(game);
    Terminal::GameView view{game};
    render(view, sprites);
    const auto c = view.toScreen(game.getMonolithe().getPosition());
    auto& weak = spawnAt(game, view, {c.x + 12, c.y});
    weak.onTakingDamage({50.f, Core::Damage::Normal});
    render(view, sprites);
    const auto p = view.monsterToScreen(weak.getPosition());

    circle(view, {c.x + 6, c.y}, 12);
    ASSERT_FALSE(weak.isAlive());
    ASSERT_LT(game.getMonolithe().getLife(), 100.f);
    const auto output = render(view, sprites);
    // The monolith sprite covers its left sign.
    expectSign(output, {c.x + 2, c.y}, 0, "^", ftxui::Color::Palette256(208));
    EXPECT_EQ(row(output, {c.x - 2, c.y}, 4), "[##]");
    for (const int dx : {-2, 2})
        expectSign(output, {p.x + dx, p.y}, 0, "^", ftxui::Color::Palette256(208));
}

TEST(CombatFeedback, WaterTriangleShowsItsSignOnFirstTouchOnly)
{
    Core::Game game;
    Terminal::GameView view{game};
    render(view, sprites);
    clearWave(game);
    game.onUpdate(.01f);
    view.onUpdate(0.f); // The first cleared wave grants Water Support.
    game.onUpdate(Core::Game::waveDelay);
    clearWave(game);
    render(view, sprites);
    const auto c = view.toScreen(game.getMonolithe().getPosition());
    auto& target = spawnAt(game, view, {c.x + 18, c.y});
    render(view, sprites);
    const auto p = view.monsterToScreen(target.getPosition());

    triangle(view, p);
    ASSERT_FLOAT_EQ(target.getLife(), 50.f);
    int elapsed = 0;
    for (const int ms : {0, 99, 100, 199, 200})
    {
        SCOPED_TRACE(ms);
        view.onUpdate((ms - elapsed) / 1000.f);
        elapsed = ms;
        const auto output = render(view, sprites);
        for (const int dx : {-2, 2})
            expectSign(output, {p.x + dx, p.y}, ms, "o", ftxui::Color::BlueLight);
    }
    view.onUpdate(.4f);
    triangle(view, p); // Still frozen: renewed, no damage, no sign.
    ASSERT_FLOAT_EQ(target.getLife(), 50.f);
    const auto output = render(view, sprites);
    for (const int dx : {-2, 2})
        EXPECT_EQ(output.PixelAt(p.x + dx, p.y).character, " ");
}

TEST(CombatFeedback, CompactModeShowsNoSign)
{
    Core::Game game;
    clearWave(game);
    Terminal::GameView view{game};
    render(view, compact);
    const auto c = view.toScreen(game.getMonolithe().getPosition());
    auto& target = spawnAt(game, view, {c.x + 8, c.y});
    render(view, compact);
    const auto p = view.monsterToScreen(target.getPosition());
    circle(view, p, 6);
    ASSERT_LT(target.getLife(), 60.f);
    const auto output = render(view, compact);
    // On the right of [m], ^ is the burn mark (6.3), not an impact sign.
    EXPECT_EQ(output.PixelAt(p.x - 2, p.y).character, " ");
}

TEST(CombatFeedback, DestroyedMonolithTurnsItsHashesIntoXFrom100To600Ms)
{
    for (const auto size : {sprites, compact})
    {
        SCOPED_TRACE(size.width);
        Core::Game game;
        Terminal::GameView view{game};
        render(view, size);
        const auto c = view.toScreen(game.getMonolithe().getPosition());
        game.getMonolithe().onTakingDamage({100.f, Core::Damage::Normal});
        view.onUpdate(0.f);
        int elapsed = 0;
        for (const int ms : {0, 99, 101, 350, 599})
        {
            SCOPED_TRACE(ms);
            view.onUpdate((ms - elapsed) / 1000.f);
            elapsed = ms;
            const auto output = render(view, size);
            for (const int y : {c.y, c.y + 1})
            {
                EXPECT_EQ(row(output, {c.x - 2, y}, 4), ms < 100 ? "[##]" : "[xx]");
                EXPECT_EQ(color(output, {c.x - 1, y}),
                          ftxui::Color(ms < 100 ? ftxui::Color::White : ftxui::Color::GrayDark));
            }
        }
        view.onUpdate(.002f); // 601 ms
        EXPECT_NE(render(view, size).ToString().find("PARTIE TERMINEE"), std::string::npos);
    }
}
