#!/bin/bash

# Build Script

set -e
cd "$(dirname "${BASH_SOURCE[0]}")"
source ./config.sh

# Generate the dev docs.
./docsgen/gendocs.sh

BUILD_TYPE="Debug"
if [ "$1" == "r" ]; then
    BUILD_TYPE="Release"
    echo "Performing RELEASE build."
else
    echo "Performing DEBUG build (default)."
fi

HOST_OS="$(uname -s)"
if [ "$HOST_OS" == "Darwin" ]; then
    ./build-macos.sh "$1"
    exit $?
fi

if [ "$HOST_OS" == "Linux" ]; then
    echo "Building Windows EXE..."
    ./build-windows.sh "$1" || echo "Warning: Windows build failed, continuing with native build..."
fi

SOURCE_LIST="$(printf '%s\n' "${SOURCES[@]}")"
LIBRARY_LIST="$(printf '%s\n' "${LIBS[@]}")"
export APP_NAME
export CMAKE_DEPS_FILE="$PWD/cmake/deps.cmake"
export CM_SOURCES="$SOURCE_LIST"
export CM_LIBS="$LIBRARY_LIST"
python3 cmake/generate-cmake.py

cmake -S . -B build -DCMAKE_BUILD_TYPE="$BUILD_TYPE"
cmake --build build --parallel

if [ "$HOST_OS" != "Darwin" ]; then
    ./build-macos.sh "$1"
fi

if [ -f "build/bin/$APP_NAME" ]; then
    echo "-- Build successful --"
    echo "Executable: $PWD/build/bin/$APP_NAME"
    echo
    echo "To run $APP_NAME:"
    echo "  ./build/bin/$APP_NAME"
else
    echo "! failed !"
    exit 1
fi
