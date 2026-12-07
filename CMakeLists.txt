cmake_minimum_required(VERSION 3.25)

project(
    MageTerm
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

FetchContent_Declare(
    ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
    GIT_TAG v5.0.0
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(ftxui)

add_subdirectory(src/input)
add_subdirectory(src/core)
add_subdirectory(src/terminal)

add_executable(MageTerm src/main.cpp)

target_link_libraries(MageTerm PRIVATE
    mageterm_core
    mageterm_terminal
)

include(CTest)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
