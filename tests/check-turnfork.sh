#!/bin/bash
# Turn fork replay and decisions (docs/TurnFork.md). Needs src/ with the
# Motion hook and assets/pearl.map. With BASE=<dir> holding a pristine
# Motion.cpp, also replays the baseline, which must reproduce the hold.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-turnfork.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++26 -O2 -Wall -Wextra -fno-access-control)
"${CXX:-c++}" "${flags[@]}" -Isrc -c tests/TurnForkTest.cpp -o "$out/fix.o"
"${CXX:-c++}" "${flags[@]}" -Isrc "$out/fix.o" src/Map.cpp -o "$out/fix"
if [ -n "${BASE:-}" ]; then
  "${CXX:-c++}" "${flags[@]}" -I"$BASE" -Isrc -DTF_BASELINE -c tests/TurnForkTest.cpp -o "$out/base.o"
  "${CXX:-c++}" "${flags[@]}" -Isrc "$out/base.o" src/Map.cpp -o "$out/base"
  echo "baseline:"; "$out/base"
else
  echo "SKIPPED the baseline control: BASE is not set"
fi
echo "with hook:"; "$out/fix"
