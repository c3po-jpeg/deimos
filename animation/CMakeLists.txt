# ---------------------------------------------------------------------------
# animation/CMakeLists.txt
# Builds your custom animation library as a static library target: deimos_animation
# ---------------------------------------------------------------------------

# Glob is convenient here because you control this directory and will re-run
# CMake when you add new files.  For larger projects prefer explicit lists.
file(GLOB ANIMATION_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/*.cxx")
file(GLOB ANIMATION_HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/headers/*.hxx")

add_library(deimos_animation STATIC ${ANIMATION_SOURCES} ${ANIMATION_HEADERS})

# PUBLIC: anything that links deimos_animation automatically gets this include
# path, so they can write #include "vec3.hxx" without extra setup.
target_include_directories(deimos_animation
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/headers
)

target_compile_features(deimos_animation PUBLIC cxx_std_17)