FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.2
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(googletest)

add_executable(symbol_input_tests SymbolInputHelperTest.cpp LeftGestureTest.cpp)
target_link_libraries(symbol_input_tests PRIVATE mageterm_input GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(symbol_input_tests)

add_executable(gameplay_tests GameplayTest.cpp BurnTest.cpp BurnViewTest.cpp WaveTest.cpp ViewportTest.cpp GestureViewTest.cpp ImpactTest.cpp OutcomeTest.cpp SpellCatalogTest.cpp FireCircleTest.cpp MenuTest.cpp GrimoireTest.cpp PaletteTest.cpp EffectLayerTest.cpp CombatFeedbackTest.cpp)
target_link_libraries(gameplay_tests PRIVATE
    mageterm_core mageterm_terminal ftxui::component GTest::gtest_main
)
gtest_discover_tests(gameplay_tests)

add_executable(progression_tests ProgressionTest.cpp)
target_link_libraries(progression_tests PRIVATE mageterm_core GTest::gtest_main)
gtest_discover_tests(progression_tests)

add_executable(fusion_tests FusionSequenceTest.cpp)
target_link_libraries(fusion_tests PRIVATE mageterm_core GTest::gtest_main)
gtest_discover_tests(fusion_tests)

add_executable(water_support_tests WaterSupportTest.cpp)
target_link_libraries(water_support_tests PRIVATE mageterm_core GTest::gtest_main)
gtest_discover_tests(water_support_tests)
