
cmake_minimum_required(VERSION 3.20)

project(Deimos LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Dependencies
find_package(Vulkan REQUIRED)
find_package(SDL3 REQUIRED CONFIG)

# Project modules
add_subdirectory(external)
add_subdirectory(math)
add_subdirectory(renderer)
add_subdirectory(animation)
add_subdirectory(src)
