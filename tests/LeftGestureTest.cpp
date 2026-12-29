#include "LeftGestureInput.hpp"
#include <gtest/gtest.h>
#include <stdexcept>

using namespace std::chrono_literals;
using namespace Input;

namespace { const LeftGestureInput::TimePoint start{}; }

TEST(LeftGesture, ShortClickEmitsOnlyOnRelease)
{
    LeftGestureInput input;
    EXPECT_FALSE(input.pointerDown({0, 0}, start));
    auto action = input.pointerUp({1, 0}, start + 50ms);
    ASSERT_TRUE(action);
    ASSERT_TRUE(std::holds_alternative<Click>(*action));
    EXPECT_FLOAT_EQ(std::get<Click>(*action).position.x, 0);
    EXPECT_FALSE(input.update(start + 1s));
    EXPECT_FALSE(input.pointerUp({0, 0}, start + 2s));
}

TEST(LeftGesture, MovingQuicklyIsDrawingAndNeverClickEvenWhenReturningToStart)
{
    LeftGestureInput input;
    EXPECT_FALSE(input.pointerDown({0, 0}, start));
    input.pointerMove({10, 0}, start + 4ms);
    input.pointerMove({0, 0}, start + 8ms);
    EXPECT_TRUE(input.hasGesture());
    EXPECT_FALSE(input.pointerUp({0, 0}, start + 10ms));
    auto action = input.update(start + 510ms);
    ASSERT_TRUE(action);
    EXPECT_TRUE(std::holds_alternative<SymbolResult>(*action));
    EXPECT_FALSE(input.update(start + 1s));
}

TEST(LeftGesture, StationaryLongHoldNeverFiresBasicClick)
{
    LeftGestureInput input;
    EXPECT_FALSE(input.pointerDown({0, 0}, start));
    EXPECT_FALSE(input.update(start + 250ms));
    EXPECT_TRUE(input.hasGesture());
    EXPECT_FALSE(input.pointerUp({0, 0}, start + 300ms));
    auto action = input.update(start + 800ms);
    ASSERT_TRUE(action);
    ASSERT_TRUE(std::holds_alternative<SymbolResult>(*action));
    EXPECT_FALSE(std::get<SymbolResult>(*action).match);
}

TEST(LeftGesture, MultipleStrokesWaitForLastReleaseAndRecognizeTogether)
{
    LeftGestureInput input;
    input.addSymbol("cross", {{{0, 5}, {10, 5}}, {{5, 0}, {5, 10}}});
    EXPECT_FALSE(input.pointerDown({0, 5}, start));
    input.pointerMove({10, 5}, start + 40ms);
    EXPECT_FALSE(input.pointerUp({10, 5}, start + 50ms));
    EXPECT_FALSE(input.pointerDown({5, 0}, start + 100ms));
    input.pointerMove({5, 10}, start + 145ms);
    EXPECT_FALSE(input.pointerUp({5, 10}, start + 150ms));
    EXPECT_FALSE(input.update(start + 649ms));
    auto action = input.update(start + 650ms);
    ASSERT_TRUE(action);
    auto* symbol = std::get_if<SymbolResult>(&*action);
    ASSERT_NE(symbol, nullptr);
    ASSERT_TRUE(symbol->match);
    EXPECT_EQ(symbol->match->name, "cross");
    EXPECT_EQ(symbol->drawing.size(), 2u);
    EXPECT_EQ(symbol->drawingDuration, 145ms);
}

TEST(LeftGesture, ShortSecondStrokeDuringGestureCannotCast)
{
    LeftGestureInput input;
    EXPECT_FALSE(input.pointerDown({0, 0}, start));
    input.pointerMove({10, 0}, start + 8ms);
    EXPECT_FALSE(input.pointerUp({10, 0}, start + 10ms));
    EXPECT_FALSE(input.pointerDown({5, 5}, start + 100ms));
    EXPECT_FALSE(input.pointerUp({5, 5}, start + 120ms));
    auto action = input.update(start + 620ms);
    ASSERT_TRUE(action);
    EXPECT_TRUE(std::holds_alternative<SymbolResult>(*action));
}

TEST(LeftGesture, PressAfterTimeoutFinishesPreviousDrawingAndKeepsNewClick)
{
    LeftGestureInput input;
    EXPECT_FALSE(input.pointerDown({0, 0}, start));
    input.pointerMove({10, 0}, start + 8ms);
    EXPECT_FALSE(input.pointerUp({10, 0}, start + 10ms));
    auto previous = input.pointerDown({20, 20}, start + 510ms);
    ASSERT_TRUE(previous);
    EXPECT_TRUE(std::holds_alternative<SymbolResult>(*previous));
    auto next = input.pointerUp({20, 20}, start + 520ms);
    ASSERT_TRUE(next);
    EXPECT_TRUE(std::holds_alternative<Click>(*next));
}

TEST(LeftGesture, CancelBlocksDragUntilReleaseAndResetAllowsNewPress)
{
    LeftGestureInput input;
    EXPECT_FALSE(input.pointerDown({0, 0}, start));
    input.pointerMove({10, 0}, start + 8ms);
    EXPECT_TRUE(input.cancel());
    EXPECT_FALSE(input.pointerDown({10, 0}, start + 20ms));
    EXPECT_FALSE(input.pointerUp({10, 0}, start + 30ms));
    EXPECT_FALSE(input.update(start + 1s));
    EXPECT_FALSE(input.pointerDown({20, 20}, start + 2s));
    input.reset();
    EXPECT_FALSE(input.pointerDown({0, 0}, start + 3s));
    auto click = input.pointerUp({0, 0}, start + 3010ms);
    ASSERT_TRUE(click);
    EXPECT_TRUE(std::holds_alternative<Click>(*click));
}

TEST(LeftGesture, ValidatesThresholds)
{
    EXPECT_THROW((LeftGestureInput{500ms, -1ms}), std::invalid_argument);
    EXPECT_THROW((LeftGestureInput{500ms, 250ms, 0}), std::invalid_argument);
}
