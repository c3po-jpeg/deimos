# Deimos

Deimos is a C++20 Vulkan renderer and playground built with SDL3, Dear ImGui, fastgltf, and Jolt Physics.

It currently supports mesh rendering, shadow mapping, model loading, and a physics-driven scene. Animation support is planned.

This is primarily a learning project focused on exploring real-time rendering, graphics programming, and physics simulation.

![Deimos renderer](samples/model.png)

## Setup

### Requirements

- C++20 compiler
- CMake 3.24 or newer
- Ninja
- Vulkan development files and loader
- SDL3 development files
- `glslc` (GLSL-to-SPIR-V compiler)
- Git

CMake FetchContent automatically downloads and configures the following third-party libraries during the first configuration:

- Dear ImGui
- fastgltf
- Jolt Physics

You do not need to clone or install these libraries manually.

SDL3 and Vulkan remain system dependencies and must be installed separately.

### Linux dependencies

#### Fedora

```bash
sudo dnf install \
    gcc-c++ \
    cmake \
    ninja-build \
    vulkan-loader-devel \
    vulkan-tools \
    vulkan-validation-layers \
    glslc \
    SDL3-devel
```

#### Debian / Ubuntu

```bash
sudo apt update

sudo apt install \
    build-essential \
    cmake \
    ninja-build \
    libvulkan-dev \
    vulkan-tools \
    vulkan-validationlayers \
    glslc \
    libsdl3-dev
```

On Ubuntu, ensure the Universe repository is enabled. SDL3 development packages are not available in every older Debian/Ubuntu release; use a release that packages SDL3 or install SDL3 separately.

#### Arch Linux

```bash
sudo pacman -S \
    base-devel \
    cmake \
    ninja \
    vulkan-headers \
    vulkan-icd-loader \
    vulkan-tools \
    vulkan-validation-layers \
    shaderc \
    sdl3
```

**Note about shaderc and glslc:** `glslc` is the executable used to compile the project's shaders. It is part of the shaderc project. Package names differ between distributions: Fedora and Debian/Ubuntu provide a `glslc` package, while Arch provides it through `shaderc`.

The Vulkan validation layers are useful during development but are not required to compile the project.

### Clone and build

```bash
git clone https://github.com/c3po-jpeg/deimos.git
cd deimos

./build.sh --run
```

The first CMake configuration downloads the pinned third-party dependencies into the build directory. Subsequent configurations reuse those downloads.

The build script configures the project with CMake/Ninja, builds the executable, compiles the GLSL shaders to SPIR-V, and optionally launches the application.

The executable is generated at:

```text
build/src/deimos
```

### Build options

```bash
./build.sh                 # Debug build
./build.sh --release       # Release build
./build.sh --run           # Build and run
./build.sh --release --run # Release build and run
```

### Manual build

Configure and build:

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

Compile shaders:

```bash
mkdir -p build/shaders

for f in shaders/*.vert shaders/*.frag; do
    glslc --target-env=vulkan1.3 \
        "$f" \
        -o "build/shaders/$(basename "$f").spv"
done
```

The target environment should match the Vulkan API version required by the renderer.

Run:

```bash
./build/src/deimos
```

### Dependencies

| Library | Purpose | How it is handled |
|---|---|---|
| [Dear ImGui](https://github.com/ocornut/imgui) | Immediate-mode graphical user interface | Fetched and built through CMake FetchContent |
| [fastgltf](https://github.com/spnda/fastgltf) | glTF model loading | Fetched and configured through CMake FetchContent |
| [Jolt Physics](https://github.com/jrouwe/JoltPhysics) | Physics simulation | Fetched and built through CMake FetchContent |
| [SDL3](https://github.com/libsdl-org/SDL) | Windowing and input | System dependency, discovered through `find_package` |
| [Vulkan](https://www.vulkan.org/) | Graphics API | System SDK/loader, discovered through `find_package` |
| [shaderc](https://github.com/google/shaderc) / `glslc` | GLSL-to-SPIR-V shader compilation | System-installed compiler executable |

fastgltf also uses simdjson and simdutf internally. Its CMake configuration handles these dependencies, so they do not need to be installed separately for this project.

The three GitHub dependencies are pinned to specific tags in `cmake/Dependencies.cmake`:

| Library | Version |
|---|---|
| Dear ImGui | `v1.91.9b` |
| fastgltf | `v1.0.1` |
| Jolt Physics | `v5.7.0` |

Pinning dependency versions helps keep builds reproducible. To update a library, change its `GIT_TAG` in `cmake/Dependencies.cmake`.

## License

See the individual third-party libraries for their respective licenses.