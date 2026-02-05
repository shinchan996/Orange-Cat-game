cmake_minimum_required(VERSION 3.16)

project(CatPlatformer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

add_executable(CatPlatformer
  src/main.cpp
  src/game/Assets.cpp
  src/game/Audio.cpp
  src/game/Game.cpp
  src/game/Level.cpp
  src/game/Systems.cpp
)

target_include_directories(CatPlatformer PRIVATE src ${SDL2_INCLUDE_DIRS})
target_link_libraries(CatPlatformer PRIVATE ${SDL2_LIBRARIES})
target_compile_definitions(CatPlatformer PRIVATE SDL_MAIN_HANDLED)
