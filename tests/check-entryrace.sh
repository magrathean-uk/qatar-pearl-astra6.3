#!/bin/bash
# Viva Bahriya entry race replay (docs/EntryRace.md). Needs src/ with the
# hook and assets/pearl.map. With a pristine Motion.cpp in srcbase/ it
# also builds the baseline and requires it to reproduce the hold.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-entryrace.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++20 -O2 -Wall -Wextra)
grep -q 'circleEntrySpawn(c);' src/Motion.cpp || { echo "hook missing: circleEntrySpawn(c) in fitSpawnSpeed"; exit 1; }
if [ -f srcbase/Motion.cpp ]; then
  "${CXX:-c++}" "${flags[@]}" -DER_BASELINE -Isrcbase -Isrc -fno-access-control -c tests/EntryRaceTest.cpp -o "$out/base.o"
  "${CXX:-c++}" "${flags[@]}" -Isrc "$out/base.o" src/Map.cpp -o "$out/base"
  echo "baseline:"; "$out/base"
else
  echo "SKIPPED the baseline control: srcbase/Motion.cpp is missing"
fi
"${CXX:-c++}" "${flags[@]}" -Isrc -fno-access-control -c tests/EntryRaceTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" -Isrc "$out/probe.o" src/Map.cpp -o "$out/check"
"$out/check"
