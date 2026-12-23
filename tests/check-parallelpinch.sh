#!/bin/bash
# Parallel pinch replay (key 8, seed 12345, 494 s), real map, 120 Hz Cruiser. See docs/ParallelPinch.md.
# Needs the ParallelPinch hook in src/Motion.cpp. Builds the replay twice: -DPP_BASELINE (the hook returns at once,
# stock behaviour; its checks pass only if the recorded mutual hold reproduces) and with the hook.
# -fno-access-control: the scene is placed through Motion's private state.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-parallelpinch.XXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++23 -O2 -Wall -Wextra -Isrc)
build() {
  "${CXX:-c++}" "${flags[@]}" -fno-access-control "${@:2}" -c tests/ParallelPinchTest.cpp -o "$out/$1.o"
  "${CXX:-c++}" "${flags[@]}" "$out/$1.o" src/Map.cpp -o "$out/$1"
}
build base -DPP_BASELINE &
build fix
wait $!
echo "== baseline (hook off)"; "$out/base"
echo "== with hook"; "$out/fix"
