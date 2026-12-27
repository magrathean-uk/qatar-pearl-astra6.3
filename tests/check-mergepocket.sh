#!/bin/bash
# Merge pocket: stale pass behind a head-on stand (docs/MergePocket.md). Real map, 120 Hz replay.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-mergepocket.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
cxx=${CXX:-c++}
flags=(-std=c++26 -O2 -Wall -Wextra -Isrc)
"$cxx" "${flags[@]}" -fno-access-control -c tests/MergePocketTest.cpp -o "$out/probe.o"
"$cxx" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check"
"$out/check"
