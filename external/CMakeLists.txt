# ---------------------------------------------------------------------------
# external/CMakeLists.txt
# Each third-party library lives in its own subdirectory and exposes a
# CMake target that src/CMakeLists.txt can link against by name.
# ---------------------------------------------------------------------------
add_subdirectory(Jolt)
add_subdirectory(imgui)
add_subdirectory(fastgltf)

if(TARGET fastgltf_simdjson)
    target_compile_options(fastgltf_simdjson PRIVATE
        -Wno-undef
    )
endif()