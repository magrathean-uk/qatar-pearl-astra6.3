#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-landmarks.XXXXXX")
trap 'rm -f "$out/check" "$out/view" "$out/model.o" "$out/map.o" && rmdir "$out"' EXIT
flags=(-std=c++26 -O1 -Wall -Wextra -Werror -Isrc)
"${CXX:-c++}" "${flags[@]}" -c src/Landmarks.cpp -o "$out/model.o"
"${CXX:-c++}" "${flags[@]}" -c src/Map.cpp -o "$out/map.o"
"${CXX:-c++}" "${flags[@]}" tests/LandmarksTest.cpp "$out/model.o" "$out/map.o" -o "$out/check"
"$out/check"
if [ -n "${LANDMARK_VIEW_DIR:-}" ]; then
    mkdir -p "$LANDMARK_VIEW_DIR"
    "${CXX:-c++}" -std=c++26 -O1 -Isrc tests/LandmarksView.cpp src/Roads.cpp "$out/model.o" "$out/map.o" -o "$out/view"
    "$out/view" "$LANDMARK_VIEW_DIR"
fi
