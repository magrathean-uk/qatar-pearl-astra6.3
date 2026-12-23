#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-podium.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
flags=(-std=c++23 -O1 -Wall -Wextra -Werror -Isrc)
if [ -n "${PODIUM_VIEW_DIR:-}" ]; then
    mkdir -p "$PODIUM_VIEW_DIR"
    flags+=(-DPODIUM_ROADS src/Roads.cpp)
fi
"${CXX:-c++}" "${flags[@]}" tests/AbrajPodiumTest.cpp src/Districts.cpp src/Landmarks.cpp src/Map.cpp -o "$out/check"
"$out/check"
