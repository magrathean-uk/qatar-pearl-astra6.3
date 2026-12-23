#!/bin/bash
# Only the portable terrain layer and the film's actual Qanat camera keys.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-canalarch.XXXXXX")
trap 'rm -f "$out/guard" "$out/track"; rmdir "$out"' EXIT
awk '/^cat > 05-bridge.txt/ {take=1; next} /^TRACK$/ {take=0} take' tools/film/render.sh > "$out/track"
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Isrc tests/CanalArchTest.cpp \
  src/Terrain.cpp src/Roads.cpp src/Map.cpp -o "$out/guard"
"$out/guard" "$out/track"
