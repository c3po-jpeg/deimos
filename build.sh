#!/usr/bin/env bash
set -euo pipefail

BUILD_TYPE=Debug
RUN=false
for arg in "$@"; do
    case "$arg" in
        --run)     
        RUN=true ;;

        --release) 
        BUILD_TYPE=Release ;;
        
        *)
        echo "Unknown argument: $arg"
        exit 1
        ;;
    esac
done

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE="$BUILD_TYPE"
cmake --build build --parallel

mkdir -p build/shaders
for f in shaders/*.vert shaders/*.frag; do
    glslc "$f" -o "build/shaders/$(basename "$f").spv"
done

if $RUN; then ./build/src/deimos; fi