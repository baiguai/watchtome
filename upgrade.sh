#!/bin/bash
#
# upgrade.sh - check or bump the Dear ImGui dependency.
#

set -euo pipefail

#
#   ./upgrade.sh              switch to the latest Dear ImGui docking branch
#   ./upgrade.sh <tag|branch> pin a specific tag or branch
#
# What it does:
#   - reads the current pin from CMakeLists.txt.in (the template build.sh uses)
#   - updates it to the chosen tag/branch
#   - clears the cached FetchContent checkouts so the new ref is actually used
#   - runs a configure pass to fetch the new ref; on failure it rolls the
#     template back to the previous pin

REPO="https://github.com/ocornut/imgui.git"
TEMPLATE="CMakeLists.txt.in"

command -v git >/dev/null 2>&1 || { echo "ERROR: git is required."; exit 1; }
[ -f "$TEMPLATE" ] || { echo "ERROR: $TEMPLATE not found. Run from the repo root."; exit 1; }

CURRENT=$(grep -oP '^  GIT_TAG\s+\K\S+' "$TEMPLATE")
echo "Dear ImGui currently pinned at: $CURRENT"

if [ $# -ge 1 ]; then
    TARGET="$1"
    echo "Using requested ref: $TARGET"
    git ls-remote "$REPO" | grep -qE "refs/(heads|tags)/$TARGET\$" \
        || { echo "ERROR: ref '$TARGET' not found in $REPO."; exit 1; }
else
    TARGET="docking"
fi

if [ "$TARGET" = "$CURRENT" ]; then
    echo "Dear ImGui is already at $TARGET - nothing to do."
    exit 0
fi

echo ""
echo "Upgrading Dear ImGui: $CURRENT -> $TARGET"

sed -i "s|^  GIT_TAG .*|  GIT_TAG $TARGET|" "$TEMPLATE"

for dep in build/_deps/imgui-src build/_deps/imgui-build \
           build-windows/_deps/imgui-src build-windows/_deps/imgui-build; do
    if [ -e "$dep" ]; then
        rm -rf "$dep"
        echo "Removed cached: $dep"
    fi
done

echo ""
echo "Verifying Dear ImGui $TARGET fetches..."
source ./config.sh
cp "$TEMPLATE" CMakeLists.txt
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
if ! cmake -S . -B build; then
    echo ""
    echo "ERROR: configure failed for Dear ImGui $TARGET."
    echo "  Check the CMake output above for changes required by the new release."
    echo ""
    echo "  Rolling back the pin to $CURRENT..."
    sed -i "s|^  GIT_TAG .*|  GIT_TAG $CURRENT|" "$TEMPLATE"
    rm -rf build/_deps/imgui-src build/_deps/imgui-build
    echo "Rolled back. Nothing was changed."
    exit 1
fi

echo ""
echo "Done: Dear ImGui pinned to $TARGET ($TEMPLATE)."
echo "Run ./build.sh to rebuild with the new Dear ImGui."

