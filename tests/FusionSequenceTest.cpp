#include "spells/FusionSequence.hpp"
#include "spells/SpellCollections.hpp"
#include <gtest/gtest.h>
#include <stdexcept>

using namespace std::chrono_literals;
namespace
{
    Core::CatalogData definitions()
    {
        Core::CatalogData data;
        for (const auto* id : {"a", "b", "c", "ab", "abc", "abb"})
            data.spells.push_back({id, id, std::nullopt});
        data.recipes.push_back({"r.ab", {"a", "b"}, "ab"});
        data.recipes.push_back({"r.abc", {"a", "b", "c"}, "abc"});
        data.recipes.push_back({"r.nested", {"ab", "c"}, "abc"});
        data.recipes.push_back({"r.repeated", {"a", "b", "b"}, "abb"});
        return data;
    }
    const Core::FusionSequence::TimePoint start{};
    using Kind = Core::FusionKind;
    using Order = Core::FusionOrder;
}

TEST(FusionSequence, ValidatesConfiguration)
{
    const Core::SpellCatalog catalog{definitions()};
    EXPECT_THROW((Core::FusionSequence{catalog, 0ms, Order::Ordered}), std::invalid_argument);
    EXPECT_THROW((Core::FusionSequence{catalog, -1ms, Order::Ordered}), std::invalid_argument);
    EXPECT_THROW((Core::FusionSequence{catalog, 1s, Order::Ordered, 0}), std::invalid_argument);
}

TEST(FusionSequence, SingleSpellResolvesAtDeadlineOnlyOnce)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::FusionSequence sequence(catalog, 1s, Order::Ordered);
    EXPECT_FALSE(sequence.push("a", start));
    EXPECT_FALSE(sequence.update(start + 999ms));
    const auto result = sequence.update(start + 1s);
    ASSERT_TRUE(result);
    EXPECT_EQ(result->kind, Kind::SingleSpell);
    EXPECT_EQ(result->result, "a");
    EXPECT_FALSE(result->recipe);
    EXPECT_FALSE(sequence.update(start + 2s));
    EXPECT_TRUE(sequence.pending().empty());
}

TEST(FusionSequence, EachNewComponentRestartsQuietDeadline)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::FusionSequence sequence(catalog, 1s, Order::Ordered);
    EXPECT_FALSE(sequence.push("a", start));
    EXPECT_FALSE(sequence.push("b", start + 900ms));
    EXPECT_FALSE(sequence.update(start + 1899ms));
    const auto result = sequence.update(start + 1900ms);
    ASSERT_TRUE(result);
    EXPECT_EQ(result->kind, Kind::Recipe);
    EXPECT_EQ(result->recipe, "r.ab");
    EXPECT_EQ(result->result, "ab");
}

TEST(FusionSequence, NewInputSuspendsDeadlineUntilRecognitionFinishes)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::FusionSequence sequence(catalog, 1s, Order::Ordered);
    EXPECT_FALSE(sequence.push("a", start));
    EXPECT_FALSE(sequence.beginInput(start + 900ms));
    EXPECT_FALSE(sequence.update(start + 10s));
    EXPECT_TRUE(sequence.isInputActive());
    EXPECT_FALSE(sequence.push("b", start + 10s));
    sequence.endInput(start + 10100ms);
    EXPECT_FALSE(sequence.update(start + 11099ms));
    const auto result = sequence.update(start + 11100ms);
    ASSERT_TRUE(result);
    EXPECT_EQ(result->result, "ab");
}

TEST(FusionSequence, InputAfterDeadlineReturnsPreviousBeforeBeginningCapture)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::FusionSequence sequence(catalog, 1s, Order::Ordered);
    EXPECT_FALSE(sequence.push("a", start));
    const auto result = sequence.beginInput(start + 1s);
    ASSERT_TRUE(result);
    EXPECT_EQ(result->result, "a");
    EXPECT_TRUE(sequence.isInputActive());
    EXPECT_TRUE(sequence.pending().empty());
}

TEST(FusionSequence, LatePushKeepsNewSpellAfterReturningPreviousSequence)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::FusionSequence sequence(catalog, 1s, Order::Ordered);
    EXPECT_FALSE(sequence.push("a", start));
    const auto previous = sequence.push("b", start + 1s);
    ASSERT_TRUE(previous);
    EXPECT_EQ(previous->result, "a");
    ASSERT_EQ(sequence.pending().size(), 1u);
    EXPECT_EQ(sequence.pending().front(), "b");
    const auto next = sequence.update(start + 2s);
    ASSERT_TRUE(next);
    EXPECT_EQ(next->result, "b");
}

TEST(FusionSequence, OrderedMatchingRejectsWrongOrderWithoutFallbackCasting)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::FusionSequence sequence(catalog, 1s, Order::Ordered);
    EXPECT_FALSE(sequence.push("b", start));
    EXPECT_FALSE(sequence.push("a", start));
    const auto result = sequence.update(start + 1s);
    ASSERT_TRUE(result);
    EXPECT_EQ(result->kind, Kind::NoRecipe);
    EXPECT_FALSE(result->result);
    EXPECT_EQ(result->components, (std::vector<Core::SpellId>{"b", "a"}));
}

TEST(FusionSequence, UnorderedMatchingPreservesIngredientMultiplicity)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::FusionSequence sequence(catalog, 1s, Order::Unordered);
    EXPECT_FALSE(sequence.push("b", start));
    EXPECT_FALSE(sequence.push("a", start));
    EXPECT_FALSE(sequence.push("b", start));
    const auto result = sequence.update(start + 1s);
    ASSERT_TRUE(result);
    EXPECT_EQ(result->result, "abb");
    EXPECT_EQ(result->components, (std::vector<Core::SpellId>{"b", "a", "b"}));
    EXPECT_FALSE(sequence.push("a", start + 2s));
    EXPECT_FALSE(sequence.push("a", start + 2s));
    EXPECT_FALSE(sequence.push("b", start + 2s));
    const auto missing = sequence.update(start + 3s);
    ASSERT_TRUE(missing);
    EXPECT_EQ(missing->kind, Kind::NoRecipe);
}

TEST(FusionSequence, DuplicateMatchingRecipesReportAmbiguity)
{
    auto data = definitions();
    data.recipes.push_back({"r.other", {"b", "a"}, "abc"});
    const Core::SpellCatalog catalog{data};
    Core::FusionSequence sequence(catalog, 1s, Order::Unordered);
    EXPECT_FALSE(sequence.push("a", start));
    EXPECT_FALSE(sequence.push("b", start));
    const auto result = sequence.update(start + 1s);
    ASSERT_TRUE(result);
    EXPECT_EQ(result->kind, Kind::Ambiguous);
    EXPECT_FALSE(result->result);
    EXPECT_FALSE(result->recipe);
}

TEST(FusionSequence, UnknownInputCannotModifyExistingSequence)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::FusionSequence sequence(catalog, 1s, Order::Ordered);
    EXPECT_FALSE(sequence.push("a", start));
    EXPECT_THROW((void)sequence.push("unknown", start + 2s), std::invalid_argument);
    ASSERT_EQ(sequence.pending().size(), 1u);
    EXPECT_EQ(sequence.pending().front(), "a");
}

TEST(FusionSequence, LimitFailureKeepsPendingDataAndCancellationClearsEverything)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::FusionSequence sequence(catalog, 1s, Order::Ordered, 2);
    EXPECT_FALSE(sequence.push("a", start));
    EXPECT_FALSE(sequence.push("b", start));
    EXPECT_THROW((void)sequence.push("c", start), std::length_error);
    EXPECT_EQ(sequence.pending().size(), 2u);
    EXPECT_FALSE(sequence.beginInput(start));
    EXPECT_TRUE(sequence.cancel());
    EXPECT_FALSE(sequence.isInputActive());
    EXPECT_TRUE(sequence.pending().empty());
    EXPECT_FALSE(sequence.update(start + 10s));
}

TEST(FusionSequence, UnknownRecipeKnowledgeDoesNotGateMatchingOrGrantResults)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::SpellDiscoveries knowledge;
    Core::RunSpellbook run;
    Core::FusionSequence sequence(catalog, 1s, Order::Ordered);
    EXPECT_FALSE(sequence.push("a", start));
    EXPECT_FALSE(sequence.push("b", start));
    const auto result = sequence.update(start + 1s);
    ASSERT_TRUE(result);
    EXPECT_EQ(result->kind, Kind::Recipe);
    EXPECT_TRUE(knowledge.recipes().empty());
    EXPECT_TRUE(run.spells().empty());
}

TEST(FusionSequence, FusionResultCanBeUsedInAnotherRecipe)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::FusionSequence sequence(catalog, 1s, Order::Ordered);
    EXPECT_FALSE(sequence.push("ab", start));
    EXPECT_FALSE(sequence.push("c", start));
    const auto result = sequence.update(start + 1s);
    ASSERT_TRUE(result);
    EXPECT_EQ(result->recipe, "r.nested");
    EXPECT_EQ(result->result, "abc");
}

TEST(FusionSequence, ValidPrefixDoesNotResolveBeforeQuietDeadline)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::FusionSequence sequence(catalog, 1s, Order::Ordered);
    EXPECT_FALSE(sequence.push("a", start));
    EXPECT_FALSE(sequence.push("b", start + 100ms));
    EXPECT_FALSE(sequence.update(start + 1s));
    EXPECT_FALSE(sequence.push("c", start + 1050ms));
    const auto result = sequence.update(start + 2050ms);
    ASSERT_TRUE(result);
    EXPECT_EQ(result->result, "abc");
}
