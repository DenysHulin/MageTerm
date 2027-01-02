add_library(mageterm_terminal STATIC
    TerminalApp.cpp
    GameView.cpp
    GameViewGrimoire.cpp
    ArenaViewport.cpp
    EffectLayer.cpp
    ../rendering/RenderHelper.cpp
)

target_include_directories(mageterm_terminal
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(mageterm_terminal PRIVATE
    ftxui::screen
    ftxui::dom
    ftxui::component
    mageterm_core
    mageterm_input
)
