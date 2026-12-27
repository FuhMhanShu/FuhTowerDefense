cmake_minimum_required(VERSION 3.20)
project(FuhTowerDefense LANGUAGES CXX)

set(FUHGAME_ENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../FuhGameEngine" CACHE PATH "FuhGameEngine-Quellen")
add_subdirectory("${FUHGAME_ENGINE_DIR}" engine)

add_executable(fuh_tower_defense main.cpp)
target_compile_features(fuh_tower_defense PRIVATE cxx_std_17)
target_link_libraries(fuh_tower_defense PRIVATE FuhGameEngine::fuhgame_hosts)

# Prüfen die Spielwerte aus balance.json, Aufruf im Projektordner: cmake --build build --target towers_test sections_test
foreach(test towers_test sections_test growth_test journey_test story_test)
    add_executable(${test} EXCLUDE_FROM_ALL tests/${test}.cpp)
    target_compile_features(${test} PRIVATE cxx_std_17)
    target_link_libraries(${test} PRIVATE FuhGameEngine::fuhgame_hosts)
endforeach()

# Prüft die CSG-Modelle ohne Fenster: cmake --build build --target models_test
add_executable(models_test EXCLUDE_FROM_ALL tests/models_test.cpp)
target_compile_features(models_test PRIVATE cxx_std_17)
target_link_libraries(models_test PRIVATE FuhGameEngine::fuhgame_hosts)

# Spiel mit Entwurfsmodellen für die Konzeptgrafiken: tools/make_konzept_held.py
add_executable(fuh_konzept EXCLUDE_FROM_ALL main.cpp)
target_compile_features(fuh_konzept PRIVATE cxx_std_17)
target_compile_definitions(fuh_konzept PRIVATE TD_KONZEPT)
target_link_libraries(fuh_konzept PRIVATE FuhGameEngine::fuhgame_hosts)
