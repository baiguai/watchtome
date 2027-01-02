#!/bin/bash

# Build Script for macOS
# Requires CMake, Python 3, and GLFW (for example: brew install cmake glfw).

set -e
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

if [ "$(uname -s)" != "Darwin" ]; then
    echo "Skipping macOS build: a native macOS build requires a macOS host and SDK."
    exit 0
fi

source ./config.sh
BUILD_TYPE="Debug"
if [ "$1" == "r" ]; then
    BUILD_TYPE="Release"
fi

SOURCE_LIST="$(printf '%s\n' "${SOURCES[@]}")"
LIBRARY_LIST="$(printf '%s\n' "${LIBS[@]}")"
export APP_NAME
export CMAKE_DEPS_FILE="$SCRIPT_DIR/cmake/deps.cmake"
export CM_SOURCES="$SOURCE_LIST"
export CM_LIBS="$LIBRARY_LIST"
python3 cmake/generate-cmake.py

CMAKE_ARGS=(
    -S .
    -B build-macos
    "-DCMAKE_BUILD_TYPE=$BUILD_TYPE"
    "-DCMAKE_OSX_ARCHITECTURES=${MACOS_ARCHS:-$(uname -m)}"
)
if [ -n "${MACOS_DEPLOYMENT_TARGET:-}" ]; then
    CMAKE_ARGS+=("-DCMAKE_OSX_DEPLOYMENT_TARGET=$MACOS_DEPLOYMENT_TARGET")
fi

cmake "${CMAKE_ARGS[@]}"
cmake --build build-macos --parallel

echo "-- macOS build successful --"
echo "Executable: $SCRIPT_DIR/build-macos/bin/$APP_NAME"
