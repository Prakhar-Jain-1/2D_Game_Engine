cmake_minimum_required(VERSION 3.10)
project(SimpleEngine CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SRC
    src/main.cpp
    src/Engine.cpp
    src/Player.cpp
    src/TileMap.cpp
    src/MapLoader.cpp
)

add_executable(SimpleEngine ${SRC})

target_include_directories(SimpleEngine PRIVATE src)

find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)
target_link_libraries(SimpleEngine PRIVATE sfml-graphics sfml-window sfml-system)
