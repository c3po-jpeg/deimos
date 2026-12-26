include(FetchContent)

# Keep dependency downloads in the build tree, not in the source repository.
set(FETCHCONTENT_QUIET FALSE)

# ---------------------------------------------------------------------------
# Jolt Physics
# --------------------------------------------------------------------------------------

# Deimos only needs Jolt's physics library, not its optional compute backends,
# samples, viewer, or installation rules.
set(ENABLE_ALL_WARNINGS OFF CACHE BOOL "Disable warnings-as-errors in Jolt" FORCE)
set(ENABLE_INSTALL OFF CACHE BOOL "Disable Jolt install rules" FORCE)
set(JPH_BUILD_SHARED_LIBS OFF CACHE BOOL "Build Jolt as a static library" FORCE)
set(JPH_USE_DX12 OFF CACHE BOOL "Disable Jolt DirectX compute backend" FORCE)
set(JPH_USE_VK OFF CACHE BOOL "Disable Jolt Vulkan compute backend" FORCE)
set(JPH_USE_MTL OFF CACHE BOOL "Disable Jolt Metal compute backend" FORCE)
set(JPH_USE_CPU_COMPUTE ON CACHE BOOL "Enable Jolt CPU compute backend" FORCE)

FetchContent_Declare(
    JoltPhysics
    GIT_REPOSITORY https://github.com/jrouwe/JoltPhysics.git
    GIT_TAG        v5.7.0
    GIT_SHALLOW    TRUE
    SOURCE_SUBDIR  Build
)

FetchContent_MakeAvailable(JoltPhysics)

# Jolt's upstream build currently provides the Jolt target and its Jolt::Jolt
# alias. Keep a fallback for versions that expose only the plain target.
if(TARGET Jolt AND NOT TARGET Jolt::Jolt)
    add_library(Jolt::Jolt ALIAS Jolt)
endif()

# ---------------------------------------------------------------------------
# Dear ImGui
# ---------------------------------------------------------------------------

# Dear ImGui does not provide an upstream CMakeLists.txt. Fetch its source and
# define the exact static-library target needed by Deimos.
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.91.9b
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(imgui)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp

    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
)

target_include_directories(imgui
    PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(imgui
    PUBLIC
        SDL3::SDL3
        Vulkan::Vulkan
)

target_compile_features(imgui PUBLIC cxx_std_17)

# ---------------------------------------------------------------------------
# fastgltf
# ---------------------------------------------------------------------------

# Keep fastgltf's optional tests, examples, docs and C++ module target disabled.
# fastgltf manages its own SIMD dependencies during configuration.
set(FASTGLTF_ENABLE_CPP_MODULES OFF CACHE BOOL "" FORCE)
set(FASTGLTF_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
set(FASTGLTF_ENABLE_EXAMPLES OFF CACHE BOOL "" FORCE)
set(FASTGLTF_ENABLE_DOCS OFF CACHE BOOL "" FORCE)
set(FASTGLTF_ENABLE_FUZZING OFF CACHE BOOL "" FORCE)
set(FASTGLTF_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(FASTGLTF_DOWNLOAD_SIMDJSON ON CACHE BOOL "" FORCE)
set(FASTGLTF_DOWNLOAD_SIMDUTF ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    fastgltf
    GIT_REPOSITORY https://github.com/spnda/fastgltf.git
    GIT_TAG        v1.0.1
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(fastgltf)

# The bundled simdjson target may trigger -Wundef warnings with some compilers.
if(TARGET fastgltf_simdjson
   AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(fastgltf_simdjson PRIVATE -Wno-undef)
endif()
# ---------------------------------------------------------------------------
# stb_image
# ---------------------------------------------------------------------------
FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 6b5799bae8a1fe3792691ef4b72ae26434c3e799
    GIT_SHALLOW FALSE
)

FetchContent_MakeAvailable(stb)

add_library(stb_image INTERFACE)

target_include_directories(stb_image
    SYSTEM INTERFACE
        ${stb_SOURCE_DIR}
)