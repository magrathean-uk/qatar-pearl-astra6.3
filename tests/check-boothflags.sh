#!/bin/bash
# BoothFlags (docs/BoothFlags.md), Linux lane; needs the flag hook in src/Signs.cpp. With BOOTHFLAGS_BASE=<dir holding the
# pre-hook src/Signs.cpp> it also proves every other placement unchanged (same digest).
set -euo pipefail; cd "$(dirname "$0")/.."
grep -qF 'contiguous 618291767 -> 615999327' src/Signs.cpp || { echo "BoothFlags hook missing from src/Signs.cpp" >&2; exit 2; }
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-boothflags.XXXXXXXX"); trap 'rm -rf "$out"' EXIT; export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Terrain,Roads,Motion,Signs,SignsModels}.cpp src/Landscape*.cpp tests/BoothFlagsTest.cpp |
  xargs -P 3 -n 1 bash -ec '"$CXX" -std=c++26 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/test"; "$out/test" assets/pearl.map | tee "$out/log"
[ -z "${BOOTHFLAGS_BASE:-}" ] && exit 0
"$CXX" -std=c++26 -O1 -Isrc -c "$BOOTHFLAGS_BASE/src/Signs.cpp" -o "$out/Signs.cpp.o"; "$CXX" "$out"/*.o -o "$out/base"
base=$("$out/base" assets/pearl.map --digest); [ "$base" = "$(grep '^digest' "$out/log")" ] || { echo "FAIL other placements moved: $base" >&2; exit 1; }
echo "BoothFlags: other placements unchanged ($base)"
