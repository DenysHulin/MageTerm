#include "Game.hpp"
#include "spells/SpellCatalog.hpp"
#include "../src/terminal/GameView.hpp"

#include <ftxui/screen/screen.hpp>
#include <ftxui/screen/terminal.hpp>
#include <gtest/gtest.h>
#include <string>
#include <tuple>

namespace
{
    constexpr Size sprites{120, 40};
    constexpr Size compact{80, 24};

    // FTXUI degrades 256-colour indices when the terminal reports 16 colours.
    struct ColorSupportGuard
    {
        ftxui::Terminal::Color previous = ftxui::Terminal::ColorSupport();
        explicit ColorSupportGuard(ftxui::Terminal::Color support) { ftxui::Terminal::SetColorSupport(support); }
        ~ColorSupportGuard() { ftxui::Terminal::SetColorSupport(previous); }
    };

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

    int countMarks(const ftxui::Screen& output, Rect arena)
    {
        int found = 0;
        for (int y = arena.position.y + 1; y < arena.position.y + arena.size.height - 1; ++y)
            for (int x = arena.position.x + 1; x < arena.position.x + arena.size.width - 1; ++x)
                found += output.PixelAt(x, y).character == "^";
        return found;
    }

    struct Fixture
    {
        Size size;
        Core::Game game;
        Core::Monster& target;
        Terminal::GameView view;
        explicit Fixture(Size screen, float life = 60.f)
            : size(screen), target(game.spawnMonster({Core::Arena::center.x + 25, Core::Arena::center.y})), view(game)
        {
            target.onTakingDamage({60.f - life, Core::Damage::Normal});
            render();
        }

        ftxui::Screen render()
        {
            auto output = ftxui::Screen::Create(ftxui::Dimension::Fixed(size.width), ftxui::Dimension::Fixed(size.height));
            view.render(output);
            return output;
        }

        // Same order as the terminal loop: simulation first, then display.
        void step(float seconds)
        {
            game.onUpdate(seconds);
            view.onUpdate(seconds);
        }

        // Lights the fire circle burn without drawing: no outline, no impact feedback.
        void ignite(Core::Destructible& entity)
        {
            const auto& effect = *Core::prototypeCatalog().findSpell("fire.circle")->circleDamage;
            Core::Destructible* targets[] = {&entity};
            ASSERT_EQ(game.castAreaSpell(effect.makeSpell({}), targets), 1u);
            ASSERT_TRUE(entity.isBurning());
            // The view shows any monolith damage it discovers: let that expire.
            view.onUpdate(0.f);
            view.onUpdate(1.f);
        }

        [[nodiscard]] bool isSprites() const { return size.width == sprites.width; }
        [[nodiscard]] Position center() const { return view.monsterToScreen(target.getPosition()); }
        // Right of the health bar in sprite mode, right of [m] in compact mode.
        [[nodiscard]] Position mark() const
        {
            const auto p = center();
            return isSprites() ? Position{p.x + 3, p.y - 3} : Position{p.x + 2, p.y};
        }
        [[nodiscard]] Position glyph() const
        {
            const auto p = center();
            return isSprites() ? Position{p.x - 2, p.y - 1} : p;
        }
        [[nodiscard]] int numberRow() const { return isSprites() ? center().y - 4 : center().y - 1; }
    };
}

TEST(BurnView, GameRecordsEachPulseWithTheLifeItRemoved)
{
    Core::Game game;
    auto& resistant = game.spawnMonster({60, 30});
    resistant.setResistance(Core::Damage::Fire, 50.f);
    const auto& effect = *Core::prototypeCatalog().findSpell("fire.circle")->circleDamage;
    Core::Destructible* targets[] = {&resistant, &game.getMonolithe()};
    ASSERT_EQ(game.castAreaSpell(effect.makeSpell({}), targets), 2u);
    EXPECT_TRUE(game.takeBurnPulses().empty());
    EXPECT_DOUBLE_EQ(resistant.getBurnAge(), 0.);
    game.onUpdate(.5f);
    EXPECT_NEAR(resistant.getBurnAge(), .5, 1e-6);
    EXPECT_TRUE(game.takeBurnPulses().empty());
    game.onUpdate(.5f);
    const auto pulses = game.takeBurnPulses();
    ASSERT_EQ(pulses.size(), 2u);
    EXPECT_EQ(pulses[0].target, &game.getMonolithe());
    EXPECT_FLOAT_EQ(pulses[0].damage, 2.f);
    EXPECT_EQ(pulses[1].target, &resistant);
    EXPECT_FLOAT_EQ(pulses[1].damage, 1.f);
    EXPECT_TRUE(game.takeBurnPulses().empty()); // Drained once.
    EXPECT_NEAR(resistant.getBurnAge(), 1., 1e-6);
    game.onUpdate(2.f);
    EXPECT_EQ(game.takeBurnPulses().size(), 4u);
    EXPECT_FALSE(resistant.isBurning());
    EXPECT_DOUBLE_EQ(resistant.getBurnAge(), 0.);
    game.reset();
    EXPECT_TRUE(game.takeBurnPulses().empty());
}

TEST(BurnView, MarkFlickersBetween208And214Every250MsForTheWholeBurn)
{
    ColorSupportGuard guard{ftxui::Terminal::Color::Palette256};
    const ftxui::Color orange = ftxui::Color::Palette256(208);
    const ftxui::Color light = ftxui::Color::Palette256(214);
    for (const auto size : {sprites, compact})
    {
        SCOPED_TRACE(size.width);
        Fixture f{size};
        auto output = f.render();
        EXPECT_EQ(countMarks(output, f.view.getArenaBounds()), 0); // Nothing burns yet.
        f.ignite(f.target);
        float elapsed = 0.f;
        // Burn age in ms and expected phase: 208 on even 250 ms slots, 214 on odd ones.
        for (const auto& [ms, lightPhase] : std::initializer_list<std::pair<int, bool>>{
                 {0, false}, {100, false}, {300, true}, {450, true}, {600, false}, {800, true},
                 {1300, true}, {1600, false}, {2100, false}, {2900, true}})
        {
            SCOPED_TRACE(ms);
            f.step(ms / 1000.f - elapsed);
            elapsed = ms / 1000.f;
            output = f.render();
            const auto mark = f.mark();
            EXPECT_EQ(output.PixelAt(mark.x, mark.y).character, "^");
            EXPECT_EQ(color(output, mark), lightPhase ? light : orange);
            EXPECT_EQ(countMarks(output, f.view.getArenaBounds()), 1);
        }
        f.step(.15f); // 3050 ms: the third pulse ended the burn.
        output = f.render();
        EXPECT_FALSE(f.target.isBurning());
        EXPECT_EQ(countMarks(output, f.view.getArenaBounds()), 0);
        EXPECT_FLOAT_EQ(f.target.getLife(), 24.f);
    }
}

TEST(BurnView, SixteenColourMarkIsBrightYellowNeverRed)
{
    ColorSupportGuard guard{ftxui::Terminal::Color::Palette16};
    for (const auto size : {sprites, compact})
    {
        SCOPED_TRACE(size.width);
        Fixture f{size};
        f.ignite(f.target);
        for (const float seconds : {0.1f, 0.2f}) // 100 ms then 300 ms: both phases.
        {
            f.step(seconds);
            const auto output = f.render();
            const auto mark = f.mark();
            EXPECT_EQ(output.PixelAt(mark.x, mark.y).character, "^");
            EXPECT_EQ(color(output, mark), ftxui::Color(ftxui::Color::YellowLight));
            EXPECT_NE(color(output, mark), ftxui::Color(ftxui::Color::Red));
            EXPECT_NE(color(output, mark), ftxui::Color(ftxui::Color::RedLight));
            EXPECT_NE(color(output, mark), color(output, f.glyph())); // The monster stays red.
        }
    }
}

TEST(BurnView, EachPulseFlashesTheMonsterAndShowsItsDamage)
{
    for (const auto size : {sprites, compact})
    {
        SCOPED_TRACE(size.width);
        Fixture f{size};
        f.ignite(f.target);
        f.step(.99f);
        auto output = f.render();
        EXPECT_EQ(color(output, f.glyph()), ftxui::Color::Red);
        EXPECT_EQ(row(output, {f.center().x - 1, f.numberRow()}, 3), "   ");
        for (int pulse = 1; pulse <= 3; ++pulse)
        {
            SCOPED_TRACE(pulse);
            f.step(.01f); // The pulse instant.
            EXPECT_FLOAT_EQ(f.target.getLife(), 30.f - 2.f * float(pulse));
            f.step(.05f);
            output = f.render();
            EXPECT_EQ(color(output, f.glyph()), ftxui::Color::White);
            EXPECT_EQ(row(output, {f.center().x, f.numberRow()}, 2), "-2");
            EXPECT_EQ(color(output, {f.center().x, f.numberRow()}), ftxui::Color::White);
            f.step(.1f); // 150 ms: the flash is over, the number stays.
            output = f.render();
            EXPECT_EQ(color(output, f.glyph()), ftxui::Color::Red);
            EXPECT_EQ(row(output, {f.center().x, f.numberRow()}, 2), "-2");
            if (pulse < 3)
                f.step(.84f);
        }
        f.step(1.f); // No fourth pulse.
        output = f.render();
        EXPECT_FLOAT_EQ(f.target.getLife(), 24.f);
        EXPECT_EQ(color(output, f.glyph()), ftxui::Color::Red);
        EXPECT_EQ(row(output, {f.center().x - 1, f.numberRow()}, 4), "    ");
    }
}

TEST(BurnView, LethalPulsePlaysTheDeathAtTheLastDisplayedPosition)
{
    for (const auto size : {sprites, compact})
    {
        SCOPED_TRACE(size.width);
        Fixture f{size, 32.f}; // The impact leaves 2 PV, the first pulse kills.
        f.ignite(f.target);
        ASSERT_FLOAT_EQ(f.target.getLife(), 2.f);
        f.step(.99f);
        f.render();
        const auto glyph = f.glyph();
        const auto center = f.center();
        const int numberRow = f.numberRow();
        f.step(.01f);
        ASSERT_FALSE(f.target.isAlive());

        f.view.onUpdate(.05f);
        auto output = f.render();
        EXPECT_EQ(output.PixelAt(glyph.x, glyph.y).character, f.isSprites() ? "/" : "m");
        EXPECT_EQ(color(output, glyph), ftxui::Color::White);
        EXPECT_EQ(row(output, {center.x, numberRow}, 2), "-2");
        EXPECT_EQ(countMarks(output, f.view.getArenaBounds()), 0);

        f.view.onUpdate(.1f); // 150 ms
        output = f.render();
        EXPECT_EQ(output.PixelAt(glyph.x, glyph.y).character, "x");
        EXPECT_EQ(color(output, glyph), ftxui::Color::GrayLight);

        f.view.onUpdate(.15f); // 300 ms
        output = f.render();
        EXPECT_EQ(output.PixelAt(glyph.x, glyph.y).character, ".");
        EXPECT_EQ(color(output, glyph), ftxui::Color::GrayDark);

        f.view.onUpdate(.15f); // 450 ms: the body is gone
        output = f.render();
        EXPECT_EQ(output.PixelAt(glyph.x, glyph.y).character, " ");
    }
}

TEST(BurnView, BurningMonolithCarriesTheMarkRightOfItsSpriteAndFlashesOnEachPulse)
{
    ColorSupportGuard guard{ftxui::Terminal::Color::Palette256};
    for (const auto size : {sprites, compact})
    {
        SCOPED_TRACE(size.width);
        Fixture f{size};
        auto& monolithe = f.game.getMonolithe();
        f.ignite(monolithe);
        const auto c = f.view.toScreen(monolithe.getPosition());
        auto output = f.render();
        EXPECT_EQ(output.PixelAt(c.x + 2, c.y - 1).character, "^");
        EXPECT_EQ(color(output, {c.x + 2, c.y - 1}), ftxui::Color::Palette256(208));
        EXPECT_EQ(color(output, {c.x - 1, c.y}), ftxui::Color::Cyan);

        f.step(1.f);
        f.step(.05f);
        output = f.render();
        EXPECT_FLOAT_EQ(monolithe.getLife(), 68.f);
        EXPECT_EQ(color(output, {c.x - 1, c.y}), ftxui::Color::White);
        EXPECT_EQ(row(output, {c.x, c.y - 2}, 2), "-2");
        EXPECT_EQ(color(output, {c.x, c.y - 2}), ftxui::Color::RedLight);
        EXPECT_EQ(output.PixelAt(c.x + 2, c.y - 1).character, "^");
    }
}

TEST(BurnView, PulseThatDestroysTheMonolithFlashesAndShowsItsNumberBeforeThePanel)
{
    for (const auto size : {sprites, compact})
    {
        SCOPED_TRACE(size.width);
        Fixture f{size};
        auto& monolithe = f.game.getMonolithe();
        monolithe.onTakingDamage({68.f, Core::Damage::Normal}); // 32 PV: the impact leaves 2.
        f.ignite(monolithe);
        ASSERT_FLOAT_EQ(monolithe.getLife(), 2.f);
        const auto c = f.view.toScreen(monolithe.getPosition());
        f.step(.99f);
        f.render();
        f.step(.01f);
        ASSERT_TRUE(f.game.isLost());

        f.view.onUpdate(.05f);
        auto output = f.render();
        EXPECT_EQ(output.ToString().find("PARTIE TERMINEE"), std::string::npos);
        EXPECT_EQ(color(output, {c.x - 1, c.y}), ftxui::Color::White);
        EXPECT_EQ(row(output, {c.x, c.y - 2}, 2), "-2");
        EXPECT_EQ(color(output, {c.x, c.y - 2}), ftxui::Color::RedLight);
        EXPECT_EQ(output.PixelAt(c.x + 2, c.y - 1).character, " "); // The burn is over.

        f.view.onUpdate(.25f); // 300 ms: destroyed sprite, number still shown, no panel yet.
        output = f.render();
        EXPECT_EQ(output.ToString().find("PARTIE TERMINEE"), std::string::npos);
        EXPECT_EQ(color(output, {c.x - 1, c.y}), ftxui::Color::GrayDark);
        EXPECT_EQ(row(output, {c.x, c.y - 2}, 2), "-2");

        f.view.onUpdate(.3f); // 600 ms: the end-of-game panel takes over.
        output = f.render();
        EXPECT_NE(output.ToString().find("PARTIE TERMINEE"), std::string::npos);
    }
}

TEST(BurnView, FractionalPulseDamageIsRoundedLikeSpellNumbers)
{
    for (const auto size : {sprites, compact})
    {
        for (const auto& [resistance, life, number] : std::initializer_list<std::tuple<float, float, const char*>>{
                 {25.f, 36.f, "-2"},  // 1.5 removed, shown -2.
                 {50.f, 44.f, "-1"}}) // 1 removed.
        {
            SCOPED_TRACE(std::to_string(size.width) + " / " + std::to_string(resistance));
            Fixture f{size};
            f.target.setResistance(Core::Damage::Fire, resistance);
            f.ignite(f.target);
            f.step(.99f);
            f.render();
            f.step(.01f);
            f.step(.05f);
            const auto output = f.render();
            EXPECT_FLOAT_EQ(f.target.getLife(), life);
            EXPECT_EQ(row(output, {f.center().x, f.numberRow()}, 2), number);
        }
    }
}
