add_library(mageterm_core STATIC
    Game.cpp
    interfaces/Destructible.cpp
    monsters/Monster.cpp
    monolithe/Monolithe.cpp
    player/Player.cpp
    spells/Spell.cpp
)
target_include_directories(mageterm_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(mageterm_core PUBLIC cxx_std_23)
