#include "Game.hpp"
#include "../src/terminal/GameView.hpp"

#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <ftxui/screen/terminal.hpp>
#include <gtest/gtest.h>
#include <cmath>
#include <functional>
#include <numbers>
#include <string>

using namespace std::chrono_literals;
namespace
{
    const Input::LeftGestureInput::TimePoint start{};

    ftxui::Screen render(Terminal::GameView& view, Size size = {80, 24})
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

    void drawCircle(Terminal::GameView& view, Position center, float radius)
    {
        for (int i = 0; i <= 64; ++i)
        {
            const float angle = 2.f * std::numbers::pi_v<float> * i / 64.f;
            const Position p{center.x + int(std::lround(radius * std::cos(angle))),
                             center.y + int(std::lround(radius * std::sin(angle) / 2.f))};
            mouse(view, p, true, std::chrono::milliseconds{i});
        }
        mouse(view, {center.x + int(radius), center.y}, false, 64ms);
        view.onUpdate(0.f, start + 564ms); // Recognition 500 ms after the release.
    }

    // Counts arena cells (frame excluded) that match a glyph and, optionally, a color.
    int count(const ftxui::Screen& output, Rect arena, const std::string& glyph,
              std::optional<ftxui::Color> color = std::nullopt)
    {
        int found = 0;
        for (int y = arena.position.y + 1; y < arena.position.y + arena.size.height - 1; ++y)
            for (int x = arena.position.x + 1; x < arena.position.x + arena.size.width - 1; ++x)
            {
                const auto& pixel = output.PixelAt(x, y);
                if (pixel.character == glyph && (!color || pixel.foreground_color == *color))
                    ++found;
            }
        return found;
    }

    int countColor(const ftxui::Screen& output, Rect arena, ftxui::Color color)
    {
        int found = 0;
        for (int y = arena.position.y + 1; y < arena.position.y + arena.size.height - 1; ++y)
            for (int x = arena.position.x + 1; x < arena.position.x + arena.size.width - 1; ++x)
            {
                const auto& pixel = output.PixelAt(x, y);
                if (pixel.character != " " && pixel.foreground_color == color)
                    ++found;
            }
        return found;
    }

    void expectStatus(const ftxui::Screen& output, const std::string& text, ftxui::Color color)
    {
        const int row = output.dimy() - 3;
        std::string line;
        for (int x = 1; x <= int(text.size()); ++x)
            line += output.PixelAt(x, row).character;
        EXPECT_EQ(line, text);
        EXPECT_EQ(output.PixelAt(1, row).foreground_color, color);
    }
}

TEST(Outcome, UnknownSymbolShowsStaticRedXThenDarkDot)
{
    Core::Game game;
    Terminal::GameView view{game};
    render(view);
    mouse(view, {32, 9}, true, 0ms);
    mouse(view, {44, 15}, true, 10ms);
    mouse(view, {44, 15}, false, 20ms);
    view.onUpdate(0.f, start + 520ms);
    ASSERT_TRUE(view.getLastRecognition());
    ASSERT_FALSE(view.getLastRecognition()->match);
    const auto arena = view.getArenaBounds();

    view.onUpdate(0.3f, start + 820ms);
    auto output = render(view);
    const int marks = count(output, arena, "x", ftxui::Color::RedLight);
    EXPECT_GT(marks, 0);
    EXPECT_EQ(count(output, arena, "*"), 0);
    expectStatus(output, "Symbole non reconnu. Dessine plus grand ou recommence.", ftxui::Color::Red);

    view.onUpdate(0.2f, start + 1020ms); // 500 ms
    output = render(view);
    EXPECT_EQ(count(output, arena, "x"), 0);
    EXPECT_EQ(count(output, arena, ".", ftxui::Color::GrayDark), marks);

    view.onUpdate(0.15f, start + 1170ms); // 650 ms
    output = render(view);
    EXPECT_EQ(count(output, arena, "."), 0);
}

TEST(Outcome, TriangleBeforeAcquisitionIsRefusedWithXAndNeverGreen)
{
    Core::Game game;
    Terminal::GameView view{game};
    view.setCellAspect(1.f);
    const Size size{140, 134};
    render(view, size);
    auto* selected = game.getMonsters().front().get();
    game.selectMonster(selected);
    int time = 0;
    for (const Position p : {Position{40, 40}, {60, 10}, {80, 40}, {40, 40}})
    {
        mouse(view, view.toScreen(p), true, std::chrono::milliseconds{time});
        time += 20;
    }
    mouse(view, view.toScreen({40, 40}), false, std::chrono::milliseconds{time});
    view.onUpdate(0.f, start + std::chrono::milliseconds{time + 500});
    ASSERT_TRUE(view.getLastRecognition());
    ASSERT_TRUE(view.getLastRecognition()->match);
    ASSERT_EQ(view.getLastRecognition()->match->name, "triangle");
    const auto arena = view.getArenaBounds();
    const auto corner = view.toScreen({60, 10});

    view.onUpdate(0.1f);
    auto output = render(view, size);
    EXPECT_EQ(output.PixelAt(corner.x, corner.y).character, "x");
    EXPECT_EQ(output.PixelAt(corner.x, corner.y).foreground_color, ftxui::Color::RedLight);
    EXPECT_EQ(countColor(output, arena, ftxui::Color::Green), 0);
    EXPECT_EQ(count(output, arena, "*"), 0);
    expectStatus(output, "Sort indisponible.", ftxui::Color::Red);

    view.onUpdate(0.4f); // 500 ms
    output = render(view, size);
    EXPECT_EQ(output.PixelAt(corner.x, corner.y).character, ".");
    EXPECT_EQ(output.PixelAt(corner.x, corner.y).foreground_color, ftxui::Color::GrayDark);
    EXPECT_EQ(countColor(output, arena, ftxui::Color::Green), 0);

    view.onUpdate(0.15f); // 650 ms
    output = render(view, size);
    EXPECT_EQ(output.PixelAt(corner.x, corner.y).character, " ");
    // The refusal keeps the selection and casts nothing.
    EXPECT_EQ(game.getSelectedMonster(), selected);
    EXPECT_EQ(game.getCastAttempts(), 0u);
    for (const auto& monster : game.getMonsters())
        EXPECT_FALSE(monster->isSlowed());
}

TEST(Outcome, ValidCircleWithoutTargetShowsOnlyItsOutlineBriefly)
{
    Core::Game game;
    Terminal::GameView view{game};
    render(view);
    drawCircle(view, view.toScreen({35, 35}), 4.f);
    ASSERT_TRUE(view.getLastRecognition());
    ASSERT_TRUE(view.getLastRecognition()->match);
    ASSERT_EQ(view.getLastRecognition()->match->name, "cercle");
    const auto arena = view.getArenaBounds();

    view.onUpdate(0.3f);
    auto output = render(view);
    EXPECT_GT(count(output, arena, "*", ftxui::Color::DarkOrange), 0);
    EXPECT_EQ(count(output, arena, "-"), 0); // No damage number.
    EXPECT_EQ(countColor(output, arena, ftxui::Color::White), 0); // No flash.
    expectStatus(output, "Cercle de feu : aucune cible.", ftxui::Color::Yellow);

    view.onUpdate(0.2f); // 500 ms
    output = render(view);
    EXPECT_EQ(count(output, arena, "*"), 0);
    EXPECT_EQ(count(output, arena, "."), 0);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100.f);
    for (const auto& monster : game.getMonsters())
        EXPECT_FLOAT_EQ(monster->getLife(), monster->getMaxLife());
}

TEST(Outcome, ValidCircleWithTargetShowsOutlineFlashAndNumber)
{
    Core::Game game;
    auto& target = game.spawnMonster({35, 35});
    Terminal::GameView view{game};
    render(view);
    const auto p = view.monsterToScreen(target.getPosition());
    drawCircle(view, p, 4.f);
    ASSERT_LT(target.getLife(), 30.f);
    const auto arena = view.getArenaBounds();

    view.onUpdate(0.05f);
    auto output = render(view);
    EXPECT_GT(count(output, arena, "*", ftxui::Color::DarkOrange), 0);
    // Success is orange: no red star that could read as the failure signature.
    EXPECT_EQ(count(output, arena, "*", ftxui::Color::Red), 0);
    EXPECT_EQ(count(output, arena, "x", ftxui::Color::RedLight), 0);
    EXPECT_EQ(output.PixelAt(p.x, p.y).character, "m");
    EXPECT_EQ(output.PixelAt(p.x, p.y).foreground_color, ftxui::Color::White);
    const std::string number = "-" + std::to_string(int(std::lround(60.f - target.getLife())));
    std::string above;
    for (int x = p.x - 1; x < p.x + 2; ++x)
        above += output.PixelAt(x, p.y - 1).character;
    EXPECT_EQ(above, number);
    expectStatus(output, "Cercle de feu : 1 cible.", ftxui::Color::Green);

    view.onUpdate(0.1f); // 150 ms: flash over, outline and number remain
    output = render(view);
    EXPECT_EQ(output.PixelAt(p.x, p.y).foreground_color, ftxui::Color::Red);
    EXPECT_GT(count(output, arena, "*", ftxui::Color::Orange1), 0); // 150 ms: flicker phase 214.
    EXPECT_EQ(output.PixelAt(p.x - 1, p.y - 1).character, "-");
    // Compact mode keeps the outline only: no ember next to the target.
    // The cell right of the target holds its burn mark (docs/EFFECTS.md 6.3).
    EXPECT_EQ(count(output, arena, ".", ftxui::Color::DarkOrange), 0);
    EXPECT_EQ(output.PixelAt(p.x + 2, p.y).character, "^");
}

namespace
{
    // Copy of the prototype catalog with a paid fire circle (#19).
    Core::SpellCatalog paidFireCatalog(float cost)
    {
        const auto& prototype = Core::prototypeCatalog();
        Core::CatalogData data;
        data.symbols.assign(prototype.symbols().begin(), prototype.symbols().end());
        data.spells.assign(prototype.spells().begin(), prototype.spells().end());
        data.recipes.assign(prototype.recipes().begin(), prototype.recipes().end());
        for (auto& spell : data.spells)
            if (spell.id == "fire.circle")
                spell.circleDamage->manaCost = cost;
        return Core::SpellCatalog{std::move(data)};
    }
}

TEST(Outcome, PaidCircleWithTargetAndTooLittleManaIsRefusedForLackOfMana)
{
    const auto catalog = paidFireCatalog(1.f);
    Core::Game game;
    auto& target = game.spawnMonster({35, 35});
    Terminal::GameView view{game, catalog};
    render(view);
    const auto p = view.monsterToScreen(target.getPosition());
    drawCircle(view, p, 4.f);
    ASSERT_TRUE(view.getLastRecognition() && view.getLastRecognition()->match);
    ASSERT_EQ(view.getLastRecognition()->match->name, "cercle");
    EXPECT_FLOAT_EQ(target.getLife(), target.getMaxLife());
    EXPECT_FLOAT_EQ(game.getPlayer().getMana(), 0.f);
    const auto arena = view.getArenaBounds();

    view.onUpdate(0.05f);
    const auto output = render(view);
    expectStatus(output, "Cercle de feu : mana insuffisant.", ftxui::Color::Red);
    // A refusal: static x, no fire outline, no number.
    EXPECT_GT(count(output, arena, "x", ftxui::Color::RedLight), 0);
    EXPECT_EQ(count(output, arena, "*", ftxui::Color::DarkOrange), 0);
    EXPECT_EQ(count(output, arena, "-"), 0);
}

TEST(Outcome, PaidCircleKeepsNoTargetAndSucceedsWithTheExactBalance)
{
    const auto catalog = paidFireCatalog(1.f);
    {
        Core::Game game;
        Terminal::GameView view{game, catalog};
        render(view);
        drawCircle(view, view.toScreen({35, 35}), 4.f);
        view.onUpdate(0.05f);
        expectStatus(render(view), "Cercle de feu : aucune cible.", ftxui::Color::Yellow);
    }
    {
        Core::Game game{1.f};
        auto& target = game.spawnMonster({35, 35});
        Terminal::GameView view{game, catalog};
        render(view);
        drawCircle(view, view.monsterToScreen(target.getPosition()), 4.f);
        EXPECT_LT(target.getLife(), target.getMaxLife());
        EXPECT_FLOAT_EQ(game.getPlayer().getMana(), 0.f);
        view.onUpdate(0.05f);
        expectStatus(render(view), "Cercle de feu : 1 cible.", ftxui::Color::Green);
    }
}

TEST(Outcome, CancelFadesStrokeToDarkDotsWithoutX)
{
    Core::Game game;
    Terminal::GameView view{game};
    render(view);
    mouse(view, {32, 12}, true, 0ms);
    mouse(view, {44, 12}, true, 10ms);
    ftxui::Mouse cancel;
    cancel.button = ftxui::Mouse::Right;
    cancel.motion = ftxui::Mouse::Pressed;
    ASSERT_TRUE(view.onMouse(cancel, start + 20ms));
    const auto arena = view.getArenaBounds();

    auto output = render(view);
    const int dots = count(output, arena, ".", ftxui::Color::GrayDark);
    EXPECT_GE(dots, 13);
    EXPECT_EQ(count(output, arena, "x"), 0);
    EXPECT_EQ(count(output, arena, "*"), 0);
    expectStatus(output, "Geste annule.", ftxui::Color::GrayLight);

    view.onUpdate(0.25f, start + 270ms);
    output = render(view);
    EXPECT_EQ(count(output, arena, ".", ftxui::Color::GrayDark), dots);

    view.onUpdate(0.1f, start + 370ms); // 350 ms
    output = render(view);
    EXPECT_EQ(count(output, arena, "."), 0);
    EXPECT_FALSE(view.getLastRecognition());
}

TEST(Outcome, ClickWithoutLivingTargetMarksClickedCellOnly)
{
    Core::Game game;
    Terminal::GameView view{game};
    const auto before = render(view);
    const auto arena = view.getArenaBounds();
    const Position cell{arena.position.x + 3, arena.position.y + 3};
    ASSERT_EQ(before.PixelAt(cell.x, cell.y).character, " ");
    mouse(view, cell, true, 0ms);
    mouse(view, cell, false, 10ms);

    view.onUpdate(0.1f, start + 110ms);
    auto output = render(view);
    EXPECT_EQ(output.PixelAt(cell.x, cell.y).character, "x");
    EXPECT_EQ(output.PixelAt(cell.x, cell.y).foreground_color, ftxui::Color::RedLight);
    EXPECT_EQ(count(output, arena, "x"), 1);
    EXPECT_EQ(count(output, arena, "*"), 0); // No line.
    EXPECT_EQ(count(output, arena, "-"), 0); // No number.
    expectStatus(output, "Aucune cible vivante selectionnee.", ftxui::Color::Red);

    view.onUpdate(0.4f, start + 510ms); // 500 ms
    output = render(view);
    EXPECT_EQ(output.PixelAt(cell.x, cell.y).character, ".");
    EXPECT_EQ(output.PixelAt(cell.x, cell.y).foreground_color, ftxui::Color::GrayDark);

    view.onUpdate(0.15f, start + 660ms); // 650 ms
    output = render(view);
    EXPECT_EQ(output.PixelAt(cell.x, cell.y).character, " ");
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    for (const auto& monster : game.getMonsters())
        EXPECT_FLOAT_EQ(monster->getLife(), monster->getMaxLife());
}

TEST(Outcome, DiagnosticSymbolIsGrayThenFadesWithoutGreen)
{
    Core::Game game;
    Terminal::GameView view{game};
    render(view);
    mouse(view, {32, 12}, true, 0ms);
    mouse(view, {44, 12}, true, 10ms);
    mouse(view, {44, 12}, false, 20ms);
    view.onUpdate(0.f, start + 520ms);
    ASSERT_TRUE(view.getLastRecognition());
    ASSERT_TRUE(view.getLastRecognition()->match);
    ASSERT_EQ(view.getLastRecognition()->match->name, "trait");
    const auto arena = view.getArenaBounds();

    view.onUpdate(0.5f);
    auto output = render(view);
    const int stars = count(output, arena, "*", ftxui::Color::GrayLight);
    EXPECT_GE(stars, 13);
    EXPECT_EQ(countColor(output, arena, ftxui::Color::Green), 0);

    view.onUpdate(0.5f); // 1000 ms
    output = render(view);
    EXPECT_EQ(count(output, arena, "*"), 0);
    EXPECT_EQ(count(output, arena, ".", ftxui::Color::GrayDark), stars);

    view.onUpdate(0.25f); // 1250 ms
    output = render(view);
    EXPECT_EQ(count(output, arena, "."), 0);
}

TEST(Outcome, AcquiredTriangleShowsWaterStrokeAndNumbersOrNoTarget)
{
    Core::Game game;
    const auto& catalog = Core::prototypeCatalog();
    Core::Progression progress{catalog, std::nullopt, {"water.triangle", {}}};
    Terminal::GameView view{game, catalog, &progress};
    view.setCellAspect(1.f);
    const Size size{140, 134};
    for (const auto& monster : game.getMonsters())
        while (monster->isAlive())
        {
            game.selectMonster(monster.get());
            ASSERT_TRUE(game.castBasicSpell());
        }
    view.onUpdate(0.f, start);
    game.onUpdate(Core::Game::waveDelay);
    ASSERT_TRUE(progress.runSpells().contains("water.triangle"));
    render(view, size);
    int time = 0;
    const auto triangle = [&]
    {
        time += 1000;
        for (const Position p : {Position{40, 40}, {60, 10}, {80, 40}, {40, 40}})
        {
            mouse(view, view.toScreen(p), true, std::chrono::milliseconds{time});
            time += 20;
        }
        mouse(view, view.toScreen({40, 40}), false, std::chrono::milliseconds{time});
        time += 500;
        view.onUpdate(0.f, start + std::chrono::milliseconds{time});
        ASSERT_TRUE(view.getLastRecognition());
        ASSERT_TRUE(view.getLastRecognition()->match);
        ASSERT_EQ(view.getLastRecognition()->match->name, "triangle");
    };
    const auto arena = view.getArenaBounds();
    const auto corner = view.toScreen({60, 10});

    triangle();
    view.onUpdate(0.3f);
    auto output = render(view, size);
    EXPECT_EQ(output.PixelAt(corner.x, corner.y).character, "*");
    EXPECT_EQ(output.PixelAt(corner.x, corner.y).foreground_color, ftxui::Color::BlueLight);
    EXPECT_EQ(count(output, arena, "-"), 0);
    expectStatus(output, "Soutien Eau : aucune cible.", ftxui::Color::Yellow);
    view.onUpdate(0.2f); // 500 ms
    output = render(view, size);
    EXPECT_EQ(count(output, arena, "*", ftxui::Color::BlueLight), 0);

    auto& target = game.spawnMonster({60, 35});
    render(view, size);
    triangle();
    EXPECT_FLOAT_EQ(target.getLife(), 50.f);
    view.onUpdate(0.05f);
    output = render(view, size);
    const auto p = view.monsterToScreen(target.getPosition());
    EXPECT_EQ(output.PixelAt(corner.x, corner.y).foreground_color, ftxui::Color::BlueLight);
    EXPECT_EQ(output.PixelAt(p.x - 2, p.y - 1).foreground_color, ftxui::Color::White);
    std::string number;
    for (int x = p.x - 1; x < p.x + 2; ++x)
        number += output.PixelAt(x, p.y - 4).character;
    EXPECT_EQ(number, "-10");
    expectStatus(output, "Soutien Eau : 1 monstre(s) gele(s), 1 touche(s).", ftxui::Color::Green);
    view.onUpdate(0.95f); // 1000 ms
    output = render(view, size);
    EXPECT_EQ(output.PixelAt(corner.x, corner.y).foreground_color, ftxui::Color::BlueLight);
}

namespace
{
    // Orange embers strictly inside a circle drawn with drawCircle (center and radius in cells).
    int embersInside(const ftxui::Screen& output, Position center, float radius)
    {
        int found = 0;
        for (int y = center.y - int(radius); y <= center.y + int(radius); ++y)
            for (int x = center.x - int(radius); x <= center.x + int(radius); ++x)
            {
                const float dx = (x - center.x) / radius;
                const float dy = (y - center.y) / (radius / 2.f);
                const auto& pixel = output.PixelAt(x, y);
                if (dx * dx + dy * dy < 0.6f && (pixel.character == "*" || pixel.character == ".") &&
                    pixel.foreground_color == ftxui::Color::DarkOrange)
                    ++found;
            }
        return found;
    }
}

TEST(Outcome, SpriteCircleFillsItsInteriorOnlyWhenItHitsTargets)
{
    const Size size{120, 40};
    {
        Core::Game game;
        Terminal::GameView view{game};
        render(view, size);
        const auto center = view.toScreen({35, 35});
        drawCircle(view, center, 12.f);
        ASSERT_TRUE(view.getLastRecognition() && view.getLastRecognition()->match);
        view.onUpdate(0.3f);
        const auto output = render(view, size);
        expectStatus(output, "Cercle de feu : aucune cible.", ftxui::Color::Yellow);
        EXPECT_EQ(output.PixelAt(center.x, center.y).character, " ");
        EXPECT_EQ(embersInside(output, center, 12.f), 0);
    }
    {
        Core::Game game;
        auto& target = game.spawnMonster({35, 35});
        Terminal::GameView view{game};
        render(view, size);
        const auto center = view.monsterToScreen(target.getPosition());
        drawCircle(view, center, 12.f);
        ASSERT_TRUE(target.isAlive());
        ASSERT_LT(target.getLife(), 60.f);
        view.onUpdate(0.3f);
        auto output = render(view, size);
        expectStatus(output, "Cercle de feu : 1 cible.", ftxui::Color::Green);
        const int embers = embersInside(output, center, 12.f);
        EXPECT_GT(embers, 0);
        EXPECT_LE(embers, 8);
        // Embers stay below the entity: the sprite is drawn on top.
        EXPECT_EQ(output.PixelAt(center.x - 2, center.y - 1).character, "/");
        // A new gesture hides the effect: embers follow the outline.
        mouse(view, {center.x - 20, center.y}, true, 1000ms);
        mouse(view, {center.x - 20, center.y + 6}, true, 1010ms);
        ASSERT_TRUE(view.hasHeldInput());
        output = render(view, size);
        EXPECT_EQ(count(output, view.getArenaBounds(), "*", ftxui::Color::DarkOrange), 0);
        EXPECT_EQ(count(output, view.getArenaBounds(), "*", ftxui::Color::Orange1), 0);
        EXPECT_EQ(embersInside(output, center, 12.f), 0);
        view.cancelGesture();
        view.onUpdate(1.f); // 1300 ms: the effect is over
        output = render(view, size);
        EXPECT_EQ(embersInside(output, center, 12.f), 0);
    }
}

TEST(Outcome, CircleEndingWaveKeepsItsResultAboveTheCountdown)
{
    Core::Game game;
    for (const auto& monster : game.getMonsters())
        monster->onTakingDamage({1000.f, Core::Damage::Normal});
    auto& last = game.spawnMonster({35, 35});
    last.onTakingDamage({40.f, Core::Damage::Normal});
    Terminal::GameView view{game};
    render(view);
    drawCircle(view, view.monsterToScreen(last.getPosition()), 4.f);
    ASSERT_FALSE(last.isAlive());
    ASSERT_TRUE(game.isWaveCleared());

    auto output = render(view);
    expectStatus(output, "Cercle de feu : 1 cible.", ftxui::Color::Green);
    std::string next;
    for (int x = 1; x <= 36; ++x)
        next += output.PixelAt(x, output.dimy() - 2).character;
    EXPECT_EQ(next, "Vague terminee ! Prochaine dans 4 s.");
    EXPECT_EQ(output.PixelAt(1, output.dimy() - 2).foreground_color, ftxui::Color::Green);

    view.onUpdate(1.3f); // The circle effect is over: the countdown takes the status row back.
    output = render(view);
    expectStatus(output, "Vague terminee ! Prochaine dans 4 s.", ftxui::Color::Green);
}

TEST(Outcome, FireSuccessOrangeStaysDistinctFromRedOnSixteenColourTerminals)
{
    const auto previous = ftxui::Terminal::ColorSupport();
    ftxui::Terminal::SetColorSupport(ftxui::Terminal::Color::Palette16);
    const ftxui::Color fire = ftxui::Color::Palette256(208);
    const ftxui::Color flicker = ftxui::Color::Palette256(214);
    ftxui::Terminal::SetColorSupport(previous);
    // Both phases become bright yellow: no visible flicker, never red.
    for (const auto& color : {fire, flicker})
    {
        EXPECT_EQ(color, ftxui::Color(ftxui::Color::YellowLight));
        EXPECT_NE(color, ftxui::Color(ftxui::Color::Red));
        EXPECT_NE(color, ftxui::Color(ftxui::Color::RedLight));
    }
}

TEST(Outcome, FireSuccessOutlineFlickersBetween208And214Every125Ms)
{
    // FTXUI degrades 256-colour indices when the terminal reports 16 colours,
    // which would make both phases equal: test the 256-colour rendering.
    struct ColorSupportGuard
    {
        ftxui::Terminal::Color previous = ftxui::Terminal::ColorSupport();
        ~ColorSupportGuard() { ftxui::Terminal::SetColorSupport(previous); }
    } guard;
    ftxui::Terminal::SetColorSupport(ftxui::Terminal::Color::Palette256);
    const ftxui::Color orange = ftxui::Color::Palette256(208);
    const ftxui::Color light = ftxui::Color::Palette256(214);
    {
        // Compact 80x24: outline only, no embers.
        Core::Game game;
        auto& target = game.spawnMonster({35, 35});
        Terminal::GameView view{game};
        render(view);
        drawCircle(view, view.monsterToScreen(target.getPosition()), 4.f);
        ASSERT_LT(target.getLife(), 30.f);
        const auto arena = view.getArenaBounds();
        float elapsed = 0.f;
        // Instants in ms and expected phase: 208 on even 125 ms slots, 214 on odd ones.
        for (const auto& [ms, lightPhase] : std::initializer_list<std::pair<int, bool>>{
                 {0, false}, {100, false}, {130, true}, {240, true}, {260, false},
                 {380, true}, {600, false}, {640, true}, {760, false}, {1190, true}})
        {
            SCOPED_TRACE(ms);
            view.onUpdate(ms / 1000.f - elapsed);
            elapsed = ms / 1000.f;
            const auto output = render(view);
            EXPECT_GT(count(output, arena, "*", lightPhase ? light : orange), 0);
            EXPECT_EQ(count(output, arena, "*", lightPhase ? orange : light), 0);
            EXPECT_EQ(count(output, arena, "*", ftxui::Color::Red), 0);
            EXPECT_EQ(count(output, arena, "*", ftxui::Color::RedLight), 0);
        }
        view.onUpdate(0.02f); // 1210 ms: the outline is over.
        const auto output = render(view);
        EXPECT_EQ(count(output, arena, "*", orange) + count(output, arena, "*", light), 0);
    }
    {
        // Sprite mode: embers stay 208 while the outline is in its 214 phase.
        const Size size{120, 40};
        Core::Game game;
        auto& target = game.spawnMonster({35, 35});
        Terminal::GameView view{game};
        render(view, size);
        const auto center = view.monsterToScreen(target.getPosition());
        drawCircle(view, center, 12.f);
        view.onUpdate(0.15f);
        const auto output = render(view, size);
        EXPECT_GT(count(output, view.getArenaBounds(), "*", light), 0);
        EXPECT_GT(embersInside(output, center, 12.f), 0);
    }
    {
        // A valid circle without target flickers too during its 450 ms.
        Core::Game game;
        Terminal::GameView view{game};
        render(view);
        drawCircle(view, view.toScreen({35, 35}), 4.f);
        view.onUpdate(0.15f);
        const auto output = render(view);
        EXPECT_GT(count(output, view.getArenaBounds(), "*", light), 0);
        EXPECT_EQ(count(output, view.getArenaBounds(), "*", orange), 0);
    }
}
