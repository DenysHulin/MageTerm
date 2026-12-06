FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.2
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(googletest)

add_executable(symbol_input_tests SymbolInputHelperTest.cpp)
target_link_libraries(symbol_input_tests PRIVATE mageterm_input GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(symbol_input_tests)
