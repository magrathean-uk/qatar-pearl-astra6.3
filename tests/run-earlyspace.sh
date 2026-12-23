#!/bin/bash
# EarlySpace trace (docs/EarlySpace.md), a manual diagnostic outside the suite. Portable C++20; Linux.
# Traces one driver of the start 7 / 3201 incident drive with the coarse corridor beside the full evalDrv.
# Usage: tests/run-earlyspace.sh [car-id t0 t1]. Reuses objects in ${EARLYSPACE_OBJ:-a temp dir}.
set -euo pipefail
cd "$(dirname "$0")/.."
obj=${EARLYSPACE_OBJ:-}
if [[ -z $obj ]]; then obj=$(mktemp -d "${TMPDIR:-/tmp}/pearl-earlyspace.XXXXXXXX"); trap 'rm -rf "$obj"' EXIT; fi
mkdir -p "$obj/lib"
jobs=${HOSTMAN_JOBS:-3}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
export obj CXX=${CXX:-c++}
for f in src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp; do
  [[ -f "$obj/lib/$(basename "$f").o" && "$obj/lib/$(basename "$f").o" -nt "$f" ]] || echo "$f"
done | xargs -r -n 1 -P "$jobs" bash -ec '"$CXX" -std=c++23 -O3 -Isrc -DPEARL_WORLD_MEASURE -c "$1" -o "$obj/lib/$(basename "$1").o"' _
"$CXX" -std=c++23 -O3 -Isrc -Itests -DPEARL_WORLD_MEASURE -fno-access-control ${EARLYSPACE_FLAGS:-} -c tests/EarlySpaceTest.cpp -o "$obj/probe.o"
"$CXX" "$obj"/lib/*.o "$obj/probe.o" -o "$obj/probe"
"$obj/probe" "$@"
