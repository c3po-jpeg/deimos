# Deimos

Deimos is a C++20 Vulkan renderer and playground built with SDL3, CMake, ImGui, fastgltf, and Jolt Physics. It supports mesh rendering, shadows, model loading, animation(comming soon), and a physics-driven scene. This is a simple learning project at the moment since i don't have a concrete idea on what the end goal is.

![Deimos renderer](samples/model.png)

## Setup

Install a C++20 compiler, CMake, Ninja, Vulkan, SDL3, and `glslc`.

For Debian or Ubuntu:

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build libvulkan-dev vulkan-tools glslang-tools libsdl3-dev
```

For Fedora:

```bash
sudo dnf install gcc-c++ cmake ninja-build vulkan-loader-devel vulkan-tools shaderc SDL3-devel
```

For Arch Linux:

```bash
sudo pacman -S base-devel cmake ninja vulkan-devel vulkan-tools shaderc sdl3
```

Then clone and build:

```bash
git clone https://github.com/c3po-jpeg/deimos.git
cd deimos
./build.sh --run
```

The build script creates the executable at `build/src/deimos`. To build manually:

```bash
cmake -S . -B build -G Ninja
cmake --build build
./build/src/deimos
```
