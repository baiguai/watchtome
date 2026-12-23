#!/bin/bash
#
# app setup - checks prerequisites and prepares the Dear ImGui dependency.
#
# Safe to run at any time; it does NOT assume a blank/fresh project and never
# creates scaffolding. Optional flag:
#   ./setup.sh --prefetch   download the dependency now so the first ./build.sh
#                           works even without network access.
#
# Requirements covered here:
#   - cmake 3.16+            (FetchContent needs it; build.sh uses cmake+make)
#   - a C++20 compiler        (g++ or clang++)
#   - make                    (build.sh compiles with 'make')
#   - mingw-w64               (optional, only for ./build-windows.sh)

set -e

PREFETCH=0
case "${1:-}" in
    "" ) ;;
    --prefetch|-p) PREFETCH=1 ;;
    * ) echo "usage: ./setup.sh [--prefetch]"; exit 2 ;;
esac

echo "=== app setup ==="

# --- cmake -----------------------------------------------------------------
command -v cmake >/dev/null 2>&1 || { echo "ERROR: cmake is required (3.16+). Install it and try again."; exit 1; }
CMAKE_VER=$(cmake --version | head -1 | grep -oP '\d+\.\d+')
if [ "$(printf '%s\n3.16\n' "$CMAKE_VER" | sort -V | head -1)" != "3.16" ]; then
    echo "ERROR: cmake 3.16+ required (found $CMAKE_VER)"
    exit 1
fi
echo "[OK] cmake $CMAKE_VER"

# --- compiler --------------------------------------------------------------
if command -v g++ >/dev/null 2>&1; then
    echo "[OK] g++ $(g++ -dumpversion)"
elif command -v clang++ >/dev/null 2>&1; then
    echo "[OK] clang++ ($(clang++ --version | head -1))"
else
    echo "ERROR: no C++20 compiler found (g++ or clang++)"
    exit 1
fi

# --- make (build.sh compiles with 'make') ----------------------------------
command -v make >/dev/null 2>&1 || { echo "ERROR: make is required (build.sh runs 'make')."; exit 1; }
echo "[OK] make $(make --version | head -1 | sed 's/^GNU Make //')"

# --- git (Dear ImGui is fetched from GitHub) --------------------------------
command -v git >/dev/null 2>&1 || { echo "ERROR: git is required (Dear ImGui is fetched from GitHub)."; exit 1; }
echo "[OK] git $(git --version | cut -d' ' -f3)"

# --- GLFW and OpenGL --------------------------------------------------------
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists glfw3; then
    echo "[OK] glfw3 $(pkg-config --modversion glfw3)"
else
    echo "ERROR: glfw3 development package not found."
    echo "  Install it with:  sudo apt install -y libglfw3-dev"
    exit 1
fi

# --- Dear ImGui dependency --------------------------------------------------
IMGUI_SRC="build/_deps/imgui-src"

imgui_present() {
    [ -f "$IMGUI_SRC/imgui.h" ]
}

imgui_version() {
    if [ -e "$IMGUI_SRC/.git" ] || [ -f "$IMGUI_SRC/.git" ]; then
        git -C "$IMGUI_SRC" describe --tags --always 2>/dev/null || echo "cached"
    else
        echo "cached"
    fi
}

if imgui_present; then
    echo "[OK] Dear ImGui $(imgui_version) (cached in $IMGUI_SRC)"
else
    echo "Dear ImGui not fetched yet - it will be downloaded on first ./build.sh (needs network)."
    echo "  To fetch it now:  ./setup.sh --prefetch"
fi


# --- optional prefetch ------------------------------------------------------
if [ "$PREFETCH" -eq 1 ] && ! imgui_present; then
    echo "Prefetching Dear ImGui dependency (fetch only, no compile)..."
    # Regenerate CMakeLists.txt from the template, exactly like build.sh does
    # (keep this block in sync with build.sh / build-windows.sh).
    source ./config.sh
    cp CMakeLists.txt.in CMakeLists.txt
    sed -i "s/<<TARGET_NAME>>/$APP_NAME/g" CMakeLists.txt
    SOURCES_TMP=$(mktemp)
    for s in "${SOURCES[@]}"; do
        echo "    $s" >> "$SOURCES_TMP"
    done
    sed -i "/^<<SOURCES>>$/{
        r $SOURCES_TMP
        d
    }" CMakeLists.txt
    rm -f "$SOURCES_TMP"
    for lib in "${LIBS[@]}"; do
        if [[ "$lib" == *::* || "$lib" != */* ]]; then
            echo "target_link_libraries($APP_NAME PRIVATE $lib)" >> CMakeLists.txt
        else
            echo "target_link_libraries($APP_NAME PRIVATE \${CMAKE_SOURCE_DIR}/$lib)" >> CMakeLists.txt
        fi
    done
    mkdir -p build
    rm -rf "$IMGUI_SRC"
    cmake -S . -B build
    if imgui_present; then
        echo "[OK] Dear ImGui $(imgui_version) fetched into $IMGUI_SRC"
    else
        echo "WARNING: Dear ImGui fetch did not produce $IMGUI_SRC - check network and rerun."
    fi
fi


# --- Windows cross-build (optional) ----------------------------------------
if command -v x86_64-w64-mingw32-gcc >/dev/null 2>&1; then
    echo "[OK] MinGW-w64 cross-compiler (Windows builds supported)"
else
    echo "MinGW-w64 not found - Windows builds (./build-windows.sh) will fail."
    echo "  Install it with:  sudo apt install -y mingw-w64"
fi

echo ""
echo "=== Setup complete ==="
echo "Run ./build.sh to build."
    