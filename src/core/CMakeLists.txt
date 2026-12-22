add_library(mageterm_core STATIC
    Game.cpp
    interfaces/Destructible.cpp
    monsters/Monster.cpp
    monolithe/Monolithe.cpp
    player/Player.cpp
    spells/Spell.cpp
    spells/SpellCatalog.cpp
    spells/SpellCollections.cpp
    spells/FusionSequence.cpp
    progression/ProgressionStore.cpp
    progression/Progression.cpp
)
target_include_directories(mageterm_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(mageterm_core PUBLIC cxx_std_23)
target_link_libraries(mageterm_core PUBLIC mageterm_input)
