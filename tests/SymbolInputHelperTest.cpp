#include "SymbolInputHelper.hpp"
#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

using namespace std::chrono_literals;
using namespace Input;

namespace
{
    const Drawing cross{{{0, 5}, {10, 5}}, {{5, 0}, {5, 10}}};
    const Drawing horizontal{{{0, 0}, {10, 0}}};
    const SymbolInputHelper::TimePoint start{};
}

TEST(SymbolInput, CombinesStrokesAndWaitsForLastRelease)
{
    SymbolInputHelper helper;
    helper.addSymbol("cross", cross);
    EXPECT_FALSE(helper.pointerDown({0, 5}, start));
    helper.pointerMove({4, 5}, start + 1s);
    EXPECT_FALSE(helper.update(start + 5s)); // Holding never completes.
    helper.pointerUp({10, 5}, start + 5s);
    EXPECT_FALSE(helper.update(start + 5400ms));
    EXPECT_FALSE(helper.pointerDown({5, 0}, start + 5400ms));
    helper.pointerUp({5, 10}, start + 5500ms);
    EXPECT_FALSE(helper.update(start + 5999ms));
    auto result = helper.update(start + 6s);
    ASSERT_TRUE(result);
    ASSERT_TRUE(result->match);
    EXPECT_EQ(result->match->name, "cross");
    EXPECT_EQ(result->drawing.size(), 2u);
    EXPECT_FALSE(helper.update(start + 7s));
}

TEST(SymbolInput, NewPressAfterDeadlineReturnsPreviousAndStartsNext)
{
    SymbolInputHelper helper;
    helper.addSymbol("line", horizontal);
    EXPECT_FALSE(helper.pointerDown({0, 0}, start));
    helper.pointerUp({10, 0}, start + 100ms);
    auto previous = helper.pointerDown({20, 0}, start + 600ms);
    ASSERT_TRUE(previous);
    ASSERT_TRUE(previous->match);
    EXPECT_EQ(previous->match->name, "line");
    EXPECT_TRUE(helper.isDrawing());
    ASSERT_EQ(helper.pendingDrawing().size(), 1u);
    EXPECT_FLOAT_EQ(helper.pendingDrawing()[0][0].x, 20);
    helper.pointerUp({30, 0}, start + 700ms);
    auto next = helper.update(start + 1200ms);
    ASSERT_TRUE(next);
    ASSERT_TRUE(next->match);
    EXPECT_EQ(previous->drawingDuration, 100ms);
    EXPECT_EQ(next->drawingDuration, 100ms);
}

TEST(SymbolInput, TimesOnlyInkIncludingInternalPauseButNotStationaryTailOrIsolatedTaps)
{
    SymbolInputHelper helper;
    helper.addSymbol("cross", cross);
    EXPECT_FALSE(helper.pointerDown({1, 1}, start));
    helper.pointerUp({1, 1}, start + 900ms);
    EXPECT_FALSE(helper.pointerDown({0, 5}, start + 1s));
    helper.pointerUp({10, 5}, start + 1300ms);
    EXPECT_FALSE(helper.pointerDown({5, 0}, start + 1500ms));
    helper.pointerMove({5, 10}, start + 2s);
    helper.pointerMove({5, 10}, start + 3s);
    helper.pointerUp({5, 10}, start + 4s);
    EXPECT_FALSE(helper.pointerDown({1, 1}, start + 4200ms));
    helper.pointerUp({1, 1}, start + 4300ms);
    EXPECT_FALSE(helper.update(start + 4799ms));
    auto result = helper.update(start + 4800ms);
    ASSERT_TRUE(result);
    ASSERT_TRUE(result->match);
    EXPECT_EQ(result->drawingDuration, 1s);
}

TEST(SymbolInput, IgnoresHoverAndDuplicateButtonEvents)
{
    SymbolInputHelper helper;
    helper.pointerMove({50, 50});
    helper.pointerUp({50, 50}, start);
    EXPECT_TRUE(helper.pendingDrawing().empty());
    EXPECT_FALSE(helper.pointerDown({0, 0}, start));
    EXPECT_FALSE(helper.pointerDown({0, 0}, start + 1ms));
    helper.pointerMove({0, 0});
    ASSERT_EQ(helper.pendingDrawing().size(), 1u);
    EXPECT_EQ(helper.pendingDrawing()[0].size(), 1u);
    helper.pointerUp({10, 0}, start + 2ms);
    helper.pointerUp({10, 0}, start + 400ms); // Does not postpone completion.
    EXPECT_TRUE(helper.update(start + 502ms));
}

TEST(SymbolInput, TranslationScaleStrokeOrderAndDirectionDoNotMatter)
{
    SymbolInputHelper helper;
    helper.addSymbol("cross", cross);
    const Drawing transformed{{{110, 220}, {110, 200}},
                              {{120, 210}, {100, 210}}};
    auto match = helper.recognize(transformed);
    ASSERT_TRUE(match);
    EXPECT_EQ(match->name, "cross");
    EXPECT_NEAR(match->distance, 0, 0.001f);
}

TEST(SymbolInput, HandlesUnevenSamplingRepeatedPointsAndSplitLines)
{
    SymbolInputHelper helper;
    helper.addSymbol("cross", cross);
    const Drawing drawing{{{0, 5}, {0, 5}, {1, 5}, {3, 5}, {5, 5}},
                          {{5, 5}, {10, 5}}, {{5, 0}, {5, 1}, {5, 10}}};
    ASSERT_TRUE(helper.recognize(drawing));
}

TEST(SymbolInput, SelectsClosestSymbolAndRejectsOtherShapes)
{
    SymbolInputHelper helper;
    helper.addSymbol("cross", cross);
    helper.addSymbol("line", horizontal);
    auto match = helper.recognize(horizontal);
    ASSERT_TRUE(match);
    EXPECT_EQ(match->name, "line");
    EXPECT_FALSE(helper.recognize({{{0, 0}, {0, 10}}}));
    EXPECT_FALSE(helper.recognize({{{0, 0}, {10, 10}}}));
}

TEST(SymbolInput, DoesNotDrawConnectionsAcrossPenLifts)
{
    SymbolInputHelper helper;
    helper.addSymbol("diagonal", {{{0, 0}, {10, 10}}});
    EXPECT_FALSE(helper.recognize({{{0, 0}, {1, 0}}, {{9, 10}, {10, 10}}}));
}

TEST(SymbolInput, ClicksEmptyDrawingsAndMissingReferencesAreUnrecognized)
{
    SymbolInputHelper helper;
    EXPECT_FALSE(helper.recognize(horizontal));
    helper.addSymbol("line", horizontal);
    EXPECT_FALSE(helper.recognize({}));
    EXPECT_FALSE(helper.recognize({{}, {{2, 2}, {2, 2}}}));
    EXPECT_FALSE(helper.pointerDown({2, 2}, start));
    helper.pointerUp({2, 2}, start);
    auto result = helper.update(start + 500ms);
    ASSERT_TRUE(result);
    EXPECT_FALSE(result->match);
}

TEST(SymbolInput, CancelDiscardsPendingDrawingAndKeepsReferences)
{
    SymbolInputHelper helper;
    helper.addSymbol("line", horizontal);
    EXPECT_FALSE(helper.pointerDown({0, 0}, start));
    helper.cancel();
    EXPECT_FALSE(helper.isDrawing());
    EXPECT_TRUE(helper.pendingDrawing().empty());
    EXPECT_FALSE(helper.update(start + 1s));
    EXPECT_TRUE(helper.recognize(horizontal));
}

TEST(SymbolInput, SupportsCustomTimeoutAndZeroTimeout)
{
    SymbolInputHelper helper{100ms};
    EXPECT_FALSE(helper.pointerDown({0, 0}, start));
    helper.pointerUp({1, 0}, start);
    EXPECT_FALSE(helper.update(start + 99ms));
    EXPECT_TRUE(helper.update(start + 100ms));
    SymbolInputHelper immediate{0ms};
    EXPECT_FALSE(immediate.pointerDown({0, 0}, start));
    immediate.pointerUp({1, 0}, start);
    EXPECT_TRUE(immediate.update(start));
}

TEST(SymbolInput, ValidatesConfigurationAndReferenceGeometry)
{
    EXPECT_THROW(SymbolInputHelper{-1ms}, std::invalid_argument);
    EXPECT_THROW((SymbolInputHelper{500ms, -1}), std::invalid_argument);
    SymbolInputHelper helper;
    EXPECT_THROW(helper.addSymbol("", horizontal), std::invalid_argument);
    EXPECT_THROW(helper.addSymbol("empty", {}), std::invalid_argument);
    EXPECT_THROW(helper.addSymbol("click", {{{1, 1}}}), std::invalid_argument);
    EXPECT_THROW(helper.recognize({{{std::numeric_limits<float>::infinity(), 0}}}),
                 std::invalid_argument);
}

TEST(SymbolInput, MultipleExamplesCanUseSameName)
{
    SymbolInputHelper helper;
    helper.addSymbol("stroke", horizontal);
    helper.addSymbol("stroke", {{{0, 0}, {0, 10}}});
    auto match = helper.recognize({{{0, 0}, {0, 10}}});
    ASSERT_TRUE(match);
    EXPECT_EQ(match->name, "stroke");
}
