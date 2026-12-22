cmake_minimum_required(VERSION 3.20)
project(FuhTowerDefense LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(FuhGameEngine CONFIG REQUIRED)

add_executable(fuh_tower_defense main.cpp)
target_link_libraries(fuh_tower_defense PRIVATE FuhGameEngine::fuhgameengine)
