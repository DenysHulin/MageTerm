#include "spells/SpellCatalog.hpp"
#include "spells/SpellCollections.hpp"
#include "../src/terminal/GameView.hpp"

#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <gtest/gtest.h>
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace
{
    Core::CatalogData definitions()
    {
        const Input::Drawing line{{{0, 0}, {10, 0}}};
        return {
            {{"line", "Line", {line}}},
            {{"a", "A", "line"}, {"b", "B", std::nullopt},
             {"ab", "AB", std::nullopt}, {"abb", "ABB", std::nullopt}},
            {{"a_b", {"a", "b"}, "ab"}, {"ab_b", {"ab", "b"}, "abb"}}
        };
    }

    bool hasError(const Core::CatalogData& data, const std::string& fragment)
    {
        const auto errors = Core::validateCatalog(data);
        return std::any_of(errors.begin(), errors.end(), [&](const auto& error)
        {
            return error.find(fragment) != std::string::npos;
        });
    }
}

TEST(SpellCatalog, PrototypeRetainsBasicSpellAndDiagnosticGestures)
{
    const auto& catalog = Core::prototypeCatalog();
    ASSERT_NE(catalog.findSpell("basic"), nullptr);
    EXPECT_FALSE(catalog.findSpell("basic")->symbol);
    EXPECT_NE(catalog.findSymbol("trait"), nullptr);
    EXPECT_NE(catalog.findSymbol("croix"), nullptr);
    EXPECT_TRUE(catalog.recipes().empty());
    EXPECT_EQ(catalog.findSymbol("missing"), nullptr);
    EXPECT_EQ(catalog.findSpell("missing"), nullptr);
    EXPECT_EQ(catalog.findRecipe("missing"), nullptr);
}

TEST(SpellCatalog, RejectsDuplicateSymbolsSpellsAndRecipes)
{
    auto data = definitions();
    data.symbols.push_back(data.symbols.front());
    EXPECT_TRUE(hasError(data, "Duplicate symbol id: 'line'"));
    EXPECT_THROW(Core::SpellCatalog{data}, std::invalid_argument);
    data = definitions();
    data.spells.push_back(data.spells.front());
    EXPECT_TRUE(hasError(data, "Duplicate spell id: 'a'"));
    EXPECT_THROW(Core::SpellCatalog{data}, std::invalid_argument);
    data = definitions();
    data.recipes.push_back(data.recipes.front());
    EXPECT_TRUE(hasError(data, "Duplicate recipe id: 'a_b'"));
    EXPECT_THROW(Core::SpellCatalog{data}, std::invalid_argument);
}

TEST(SpellCatalog, ReportsAllMissingReferencesBeforeUse)
{
    auto data = definitions();
    data.spells.front().symbol = "unknown_symbol";
    data.recipes.front().components.front() = "unknown_component";
    data.recipes.front().result = "unknown_result";
    EXPECT_TRUE(hasError(data, "unknown_symbol"));
    EXPECT_TRUE(hasError(data, "unknown_component"));
    EXPECT_TRUE(hasError(data, "unknown_result"));
    EXPECT_THROW(Core::SpellCatalog{data}, std::invalid_argument);
}

TEST(SpellCatalog, RejectsEmptyIdsAndWhitespaceWithoutUsingLabelsAsIdentity)
{
    auto data = definitions();
    data.spells.front().id.clear();
    EXPECT_THROW(Core::SpellCatalog{data}, std::invalid_argument);
    data = definitions();
    data.symbols.front().id = "has space";
    EXPECT_THROW(Core::SpellCatalog{data}, std::invalid_argument);
    data = definitions();
    data.spells.front().label = "Renamed for display";
    const Core::SpellCatalog catalog{data};
    ASSERT_NE(catalog.findSpell("a"), nullptr);
    EXPECT_EQ(catalog.findSpell("a")->label, "Renamed for display");
    EXPECT_EQ(catalog.findSpell("Renamed for display"), nullptr);
}

TEST(SpellCatalog, RejectsMissingOrInvalidGestureExamples)
{
    auto data = definitions();
    data.symbols.front().examples.clear();
    EXPECT_THROW(Core::SpellCatalog{data}, std::invalid_argument);
    data = definitions();
    data.symbols.front().examples.push_back({{{1, 1}}});
    EXPECT_TRUE(hasError(data, "Invalid geometry"));
    EXPECT_THROW(Core::SpellCatalog{data}, std::invalid_argument);
    data = definitions();
    data.symbols.front().examples.push_back({{{0, 0}, {std::numeric_limits<float>::infinity(), 1}}});
    EXPECT_THROW(Core::SpellCatalog{data}, std::invalid_argument);
}

TEST(SpellCatalog, SupportsFusionOutputsAsIngredientsWithoutDiscoveryGate)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::SpellDiscoveries knowledge;
    EXPECT_FALSE(knowledge.knowsRecipe("a_b"));
    EXPECT_FALSE(knowledge.knowsRecipe("ab_b"));
    const auto* fusion = catalog.findRecipe("ab_b");
    ASSERT_NE(fusion, nullptr);
    EXPECT_EQ(fusion->components.front(), "ab");
    EXPECT_EQ(catalog.findRecipe("a_b")->result, "ab");
    EXPECT_NE(catalog.findSpell(fusion->result), nullptr);
}

TEST(SpellCatalog, RetainsRepeatedIngredientsAndAuthoredOrder)
{
    auto data = definitions();
    data.recipes.push_back({"repeated", {"b", "a", "b"}, "abb"});
    const Core::SpellCatalog catalog{data};
    const auto* recipe = catalog.findRecipe("repeated");
    ASSERT_NE(recipe, nullptr);
    EXPECT_EQ(recipe->components, (std::vector<Core::SpellId>{"b", "a", "b"}));
    data.recipes.front().components.resize(1);
    EXPECT_THROW(Core::SpellCatalog{data}, std::invalid_argument);
}

TEST(SpellCatalog, AllExamplesOfOneSymbolAreRegisteredUnderStableId)
{
    auto data = definitions();
    data.symbols.front().examples.push_back({{{0, 0}, {0, 10}}});
    const Core::SpellCatalog catalog{data};
    Input::LeftGestureInput input;
    catalog.registerSymbols(input);
    const Input::LeftGestureInput::TimePoint start{};
    EXPECT_FALSE(input.pointerDown({0, 0}, start));
    input.pointerMove({0, 10}, start);
    EXPECT_FALSE(input.pointerUp({0, 10}, start));
    auto action = input.update(start + std::chrono::milliseconds{500});
    ASSERT_TRUE(action);
    const auto* result = std::get_if<Input::SymbolResult>(&*action);
    ASSERT_NE(result, nullptr);
    ASSERT_TRUE(result->match);
    EXPECT_EQ(result->match->name, "line");
}

TEST(SpellCollections, DiscoveriesAndRunAvailabilityAreIndependent)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::SpellDiscoveries knowledge;
    Core::RunSpellbook run;
    EXPECT_TRUE(knowledge.discoverRecipe(catalog, "a_b"));
    EXPECT_FALSE(knowledge.discoverRecipe(catalog, "a_b"));
    EXPECT_FALSE(run.contains("ab"));
    EXPECT_TRUE(knowledge.discoverSpell(catalog, "a"));
    EXPECT_FALSE(knowledge.discoverSpell(catalog, "a"));
    EXPECT_FALSE(run.contains("a"));
    EXPECT_TRUE(run.grant(catalog, "b"));
    EXPECT_FALSE(run.grant(catalog, "b"));
    EXPECT_FALSE(knowledge.knowsSpell("b"));
    run.clear();
    EXPECT_TRUE(knowledge.knowsRecipe("a_b"));
    EXPECT_TRUE(knowledge.knowsSpell("a"));
    EXPECT_FALSE(run.contains("b"));
}

TEST(SpellCollections, InvalidReferencesCannotEnterKnowledgeOrRunState)
{
    const Core::SpellCatalog catalog{definitions()};
    Core::SpellDiscoveries knowledge;
    Core::RunSpellbook run;
    EXPECT_THROW(knowledge.discoverSpell(catalog, "unknown"), std::invalid_argument);
    EXPECT_THROW(knowledge.discoverRecipe(catalog, "unknown"), std::invalid_argument);
    EXPECT_THROW(run.grant(catalog, "unknown"), std::invalid_argument);
    EXPECT_TRUE(knowledge.spells().empty());
    EXPECT_TRUE(knowledge.recipes().empty());
    EXPECT_TRUE(run.spells().empty());
}

TEST(CatalogView, RecognitionUsesCatalogIdAndDisplayLabel)
{
    const Input::Drawing line{{{0, 0}, {10, 0}}};
    const Core::SpellCatalog catalog{Core::CatalogData{
        {{"rune.custom", "Rune personnalisee", {line}}}, {}, {}}};
    Core::Game game;
    Terminal::GameView view{game, catalog};
    auto output = ftxui::Screen::Create(ftxui::Dimension::Fixed(80), ftxui::Dimension::Fixed(24));
    view.render(output);
    const Input::LeftGestureInput::TimePoint start{};
    ftxui::Mouse event;
    event.button = ftxui::Mouse::Left;
    event.motion = ftxui::Mouse::Pressed;
    event.x = 32;
    event.y = 12;
    view.onMouse(event, start);
    event.x = 44;
    view.onMouse(event, start);
    event.motion = ftxui::Mouse::Released;
    view.onMouse(event, start);
    view.onUpdate(0.1f, start + std::chrono::milliseconds{500});
    ASSERT_TRUE(view.getLastRecognition());
    ASSERT_TRUE(view.getLastRecognition()->match);
    EXPECT_EQ(view.getLastRecognition()->match->name, "rune.custom");
    output.Clear();
    view.render(output);
    EXPECT_NE(output.ToString().find("Rune personnalisee"), std::string::npos);
}
