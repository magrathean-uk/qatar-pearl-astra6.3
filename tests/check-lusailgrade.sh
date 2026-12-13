#!/bin/bash
# Portable Linux check of the real mainland approaches, with player ground queries.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-lusail.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
pids=()
for source in tests/LusailGradeTest.cpp src/Map.cpp src/Motion.cpp src/Roads.cpp; do
  "${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Isrc -c "$source" -o "$out/${source##*/}.o" &
  pids+=($!)
done
failed=0
for pid in "${pids[@]}"; do wait "$pid" || failed=1; done
if ((failed)); then exit 1; fi
"${CXX:-c++}" "$out"/*.o -o "$out/check"
"$out/check"
