cmake_minimum_required(VERSION 3.20)
# Ein Paket soll ohne weitere Installation laufen: Laufzeitbibliotheken kommen mit ins Programm.
option(TD_PAKET "Für die Auslieferung bauen" OFF)
if(TD_PAKET)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
project(FuhTowerDefense VERSION 0.9.0 LANGUAGES C CXX)
if(MSVC)
    add_compile_options(/utf-8 /bigobj)
endif()

set(FUHGAME_ENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../FuhGameEngine" CACHE PATH "FuhGameEngine-Quellen")
add_subdirectory("${FUHGAME_ENGINE_DIR}" engine)

# Native startup presentation; PL_MPEG is compiled into this one target.
add_library(td_startup STATIC startup/splash.cpp startup/movie.cpp)
target_compile_features(td_startup PRIVATE cxx_std_17)
target_link_libraries(td_startup PUBLIC FuhGameEngine::fuhgameengine)
# Read the actual engine compile definitions, not merely requested options:
# the audio headers can be absent, in which case the engine uses fallbacks.
get_target_property(td_engine_defs fuhgameengine COMPILE_DEFINITIONS)
foreach(feature BULLET MINIAUDIO STB_VORBIS)
    if("FUHGAME_HAS_${feature}=1" IN_LIST td_engine_defs)
        set(td_has_${feature} 1)
    else()
        set(td_has_${feature} 0)
    endif()
endforeach()
target_compile_definitions(td_startup PRIVATE
    TD_STARTUP_BULLET=${td_has_BULLET}
    TD_STARTUP_MINIAUDIO=${td_has_MINIAUDIO}
    TD_STARTUP_VORBIS=${td_has_STB_VORBIS})

add_executable(fuh_tower_defense main.cpp)
target_compile_features(fuh_tower_defense PRIVATE cxx_std_17)
target_link_libraries(fuh_tower_defense PRIVATE FuhGameEngine::fuhgame_hosts td_startup)
include(cmake/paket.cmake)

# Prüfen die Spielwerte aus balance.json, Aufruf im Projektordner: cmake --build build --target towers_test sections_test
foreach(test animation_test enemy_animation_test towers_test sections_test growth_test journey_test land_test story_test sturm_test audio_test ki_test bau_test)
    add_executable(${test} EXCLUDE_FROM_ALL tests/${test}.cpp)
    target_compile_features(${test} PRIVATE cxx_std_17)
    target_link_libraries(${test} PRIVATE FuhGameEngine::fuhgame_hosts)
endforeach()

# Prüft die CSG-Modelle ohne Fenster: cmake --build build --target models_test
add_executable(models_test EXCLUDE_FROM_ALL tests/models_test.cpp)
target_compile_features(models_test PRIVATE cxx_std_17)
target_link_libraries(models_test PRIVATE FuhGameEngine::fuhgame_hosts)

# Belagerungsgeräte: kleine CPU-Prüfung aller Modelle und Aktionsbilder.
add_executable(siegemodels_test EXCLUDE_FROM_ALL tests/siegemodels_test.cpp)
target_compile_features(siegemodels_test PRIVATE cxx_std_17)
target_link_libraries(siegemodels_test PRIVATE FuhGameEngine::fuhgame_hosts)

# S6.4: Quell- und Zielposen plus Meshes/Haltepunkte der Übergänge.
add_executable(npc_transition_test EXCLUDE_FROM_ALL tests/npc_transition_test.cpp)
target_compile_features(npc_transition_test PRIVATE cxx_std_17)
target_link_libraries(npc_transition_test PRIVATE FuhGameEngine::fuhgame_hosts)

# Spiel mit Entwurfsmodellen für die Konzeptgrafiken: tools/make_konzept_held.py
add_executable(fuh_konzept EXCLUDE_FROM_ALL main.cpp)
target_compile_features(fuh_konzept PRIVATE cxx_std_17)
target_compile_definitions(fuh_konzept PRIVATE TD_KONZEPT)
target_link_libraries(fuh_konzept PRIVATE FuhGameEngine::fuhgame_hosts)

# CPU-only state machine and complete decoding test.
enable_testing()
add_executable(startup_test tests/startup_test.cpp startup/movie.cpp)
target_compile_features(startup_test PRIVATE cxx_std_17)
add_test(NAME startup_sequence COMMAND startup_test "${CMAKE_CURRENT_SOURCE_DIR}/assets/startup")
add_executable(startup_preview EXCLUDE_FROM_ALL tests/startup_preview.cpp)
target_compile_features(startup_preview PRIVATE cxx_std_17)
target_link_libraries(startup_preview PRIVATE td_startup)

# QE-03B.2b.3 und QE-16: die Quests des Spiels ohne Fenster.
foreach(test quest_reference_test quests_test)
    add_executable(${test} EXCLUDE_FROM_ALL tests/${test}.cpp)
    target_compile_features(${test} PRIVATE cxx_std_17)
    target_link_libraries(${test} PRIVATE FuhGameEngine::fuhgame_hosts)
endforeach()
