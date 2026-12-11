cmake_minimum_required(VERSION 3.16)
project(Deimos)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)
find_package(SDL3 REQUIRED CONFIG)

add_subdirectory(external)
add_subdirectory(math)
add_subdirectory(renderer)
add_subdirectory(geometry)
add_subdirectory(animation)
add_subdirectory(src)
