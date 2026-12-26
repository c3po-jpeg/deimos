cmake_minimum_required(VERSION 3.24)

project(Deimos LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# System dependencies
find_package(Vulkan REQUIRED)
find_package(SDL3 REQUIRED CONFIG)

# Download and configure third-party dependencies.
include(cmake/Dependencies.cmake)

# Project modules
add_subdirectory(math)
add_subdirectory(renderer)
add_subdirectory(animation)
add_subdirectory(src)
