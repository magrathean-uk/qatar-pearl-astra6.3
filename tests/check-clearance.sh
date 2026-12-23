#!/bin/bash
# Route clearance (docs/RouteClearance.md): steering reserve, and quiet-road hands-free drives from all ten starts
# checked against the Roads layer's real paved footprint. Optional argument: seconds per start (default 300).
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-clearance.XXXXXX")
trap 'rm -rf "$out"' EXIT
CXX="${CXX:-c++}"
pids=()
for s in src/Motion.cpp src/Map.cpp src/Roads.cpp tests/RouteClearanceTest.cpp; do
  "$CXX" -std=c++23 -O2 -Wall -Wextra -Isrc -c "$s" -o "$out/${s##*/}.o" & pids+=($!)
done
for p in "${pids[@]}"; do wait "$p"; done
"$CXX" "$out"/*.o -o "$out/route-clearance"
"$out/route-clearance" "$@"
