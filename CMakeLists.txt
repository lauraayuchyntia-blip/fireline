cmake_minimum_required(VERSION 3.16)
project(fireline CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2 SDL2_image SDL2_ttf)

add_executable(fireline src/main.cpp)
target_include_directories(fireline PRIVATE ${SDL2_INCLUDE_DIRS})
target_link_libraries(fireline PRIVATE ${SDL2_LIBRARIES})

# run from the project root so "assets/" is found:  ./build/fireline
