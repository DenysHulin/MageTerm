#include "Game.hpp"
#include "../src/terminal/GameView.hpp"
#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <gtest/gtest.h>

using namespace std::chrono_literals;
namespace
{
    const Input::LeftGestureInput::TimePoint start{};
    auto screen(int width = 80, int height = 24)
    {
        return ftxui::Screen::Create(ftxui::Dimension::Fixed(width), ftxui::Dimension::Fixed(height));
    }
    void mouse(Terminal::GameView& view, Position p, bool down, int milliseconds)
    {
        ftxui::Mouse event;
        event.button = ftxui::Mouse::Left;
        event.motion = down ? ftxui::Mouse::Pressed : ftxui::Mouse::Released;
        event.x = p.x;
        event.y = p.y;
        view.onMouse(event, start + std::chrono::milliseconds(milliseconds));
    }
}

TEST(GestureView, DrawingAtSelectedEnemyDoesNotCauseBasicDamage)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    auto* target = game.getMonsters().front().get();
    game.selectMonster(target);
    const auto p = view.monsterToScreen(target->getPosition());
    mouse(view, p, true, 0);
    mouse(view, {p.x + 6, p.y}, true, 10);
    mouse(view, {p.x + 6, p.y}, false, 20);
    EXPECT_FLOAT_EQ(target->getLife(), 20);
    view.onUpdate(0.1f, start + 520ms);
    ASSERT_TRUE(view.getLastRecognition());
    ASSERT_TRUE(view.getLastRecognition()->match);
    EXPECT_EQ(view.getLastRecognition()->match->name, "trait");
    EXPECT_FLOAT_EQ(target->getLife(), 20);
}

TEST(GestureView, PhysicalAspectAndTwoStrokesRecognizeCrossAndShowFeedback)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    mouse(view, {32, 12}, true, 0);
    mouse(view, {44, 12}, true, 10);
    output.Clear();
    view.render(output);
    EXPECT_EQ(output.PixelAt(35, 12).character, "*");
    mouse(view, {44, 12}, false, 20);
    mouse(view, {38, 9}, true, 100);
    mouse(view, {38, 15}, true, 110);
    mouse(view, {38, 15}, false, 120);
    view.onUpdate(0.1f, start + 619ms);
    EXPECT_FALSE(view.getLastRecognition());
    view.onUpdate(0.1f, start + 620ms);
    ASSERT_TRUE(view.getLastRecognition());
    ASSERT_TRUE(view.getLastRecognition()->match);
    EXPECT_EQ(view.getLastRecognition()->match->name, "croix");
    EXPECT_EQ(view.getLastRecognition()->drawing.size(), 2u);
    output.Clear();
    view.render(output);
    EXPECT_NE(output.ToString().find("Symbole reconnu : croix"), std::string::npos);
    for (const auto& monster : game.getMonsters())
        EXPECT_FLOAT_EQ(monster->getLife(), 20);
}

TEST(GestureView, RightClickCancelsWithoutLateCastOrRecognition)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    mouse(view, {32, 12}, true, 0);
    mouse(view, {44, 12}, true, 10);
    ftxui::Mouse cancel;
    cancel.button = ftxui::Mouse::Right;
    cancel.motion = ftxui::Mouse::Pressed;
    EXPECT_TRUE(view.onMouse(cancel, start + 20ms));
    mouse(view, {44, 12}, true, 30); // Drag must not become a fresh press.
    mouse(view, {44, 12}, false, 40);
    view.onUpdate(0.1f, start + 1s);
    EXPECT_FALSE(view.getLastRecognition());
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
}

TEST(GestureView, FocusLossCancelsAndNextRealClickStillWorks)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    const auto p = view.monsterToScreen(game.getMonsters().front()->getPosition());
    mouse(view, p, true, 0);
    view.setFocused(false);
    mouse(view, p, false, 10);
    view.onUpdate(0.1f, start + 1s);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 20);
    EXPECT_FALSE(view.getLastRecognition());
    view.setFocused(true);
    mouse(view, p, true, 1010);
    mouse(view, p, false, 1020);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 0);
}

TEST(GestureView, LeavingArenaCancelsAndUnknownDrawingShowsFailure)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    mouse(view, {32, 12}, true, 0);
    mouse(view, {1, 1}, true, 10);
    mouse(view, {1, 1}, false, 20);
    view.onUpdate(0.1f, start + 1s);
    EXPECT_FALSE(view.getLastRecognition());
    mouse(view, {32, 9}, true, 1010);
    mouse(view, {44, 15}, true, 1020);
    mouse(view, {44, 15}, false, 1030);
    view.onUpdate(0.1f, start + 1530ms);
    ASSERT_TRUE(view.getLastRecognition());
    EXPECT_FALSE(view.getLastRecognition()->match);
    output.Clear();
    view.render(output);
    EXPECT_NE(output.ToString().find("Symbole non reconnu"), std::string::npos);
}

TEST(GestureView, CancelledHoldAndRejectedDrawingDoNotBoostNextClick)
{
    Core::Game game;
    auto& enemy = game.spawnMonster({60, 35});
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    mouse(view, {32, 9}, true, 0);
    mouse(view, {44, 15}, false, 2000);
    view.onUpdate(.1f, start + 2500ms);
    ASSERT_TRUE(view.getLastRecognition());
    EXPECT_FALSE(view.getLastRecognition()->match);
    const auto p = view.monsterToScreen(enemy.getPosition());
    mouse(view, p, true, 2600);
    view.onUpdate(.1f, start + 2900ms);
    ASSERT_TRUE(view.cancelGesture());
    mouse(view, p, false, 2900);
    EXPECT_EQ(game.getCastAttempts(), 0u);
    mouse(view, p, true, 3000);
    mouse(view, p, false, 3100);
    EXPECT_EQ(game.getCastAttempts(), 1u);
    EXPECT_FLOAT_EQ(enemy.getLife(), 40);
}

TEST(GestureView, RestartWhileHeldDiscardsOldPress)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto output = screen();
    view.render(output);
    const auto p = view.monsterToScreen(game.getMonsters().front()->getPosition());
    mouse(view, p, true, 0);
    view.restart();
    mouse(view, p, true, 10);
    mouse(view, p, false, 20);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 20);
    mouse(view, p, true, 30);
    mouse(view, p, false, 40);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 0);
}
