#!/bin/bash
# Map and Districts supply the scene. Motion and Vehicles supply the real parked tyre contacts.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-garagekit.XXXXXX")
trap 'rm -f "$out"/*.o "$out/check" && rmdir "$out"' EXIT
pids=()
for unit in tests/GarageKitTest.cpp src/Districts.cpp src/Map.cpp src/Motion.cpp src/Vehicles.cpp; do
    "${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc -c "$unit" -o "$out/$(basename "$unit").o" &
    pids+=("$!")
done
status=0
for pid in "${pids[@]}"; do wait "$pid" || status=1; done
if [ "$status" != 0 ]; then exit "$status"; fi
"${CXX:-c++}" "$out"/*.o -o "$out/check"
"$out/check"
