#!/bin/bash
# Real map, road meshes at both distances and the guided LC300. Linux, C++20.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marsapaving.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/paving"; rmdir "$out"' EXIT
pids=()
for source in src/Roads.cpp src/Map.cpp src/Motion.cpp tests/MarsaPavingTest.cpp; do
  "${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Isrc -c "$source" -o "$out/${source##*/}.o" &
  pids+=($!)
done
failed=0
for pid in "${pids[@]}"; do wait "$pid" || failed=1; done
if ((failed)); then exit 1; fi
"${CXX:-c++}" "$out"/*.o -o "$out/paving"
"$out/paving"
