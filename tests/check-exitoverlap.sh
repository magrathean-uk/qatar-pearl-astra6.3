#!/bin/bash
# Adjacent exits at one node (docs/ExitOverlap.md). Replays the stopped pair
# on the shipped lane graph. Needs the ExitOverlap hook in src/Motion.cpp.
set -euo pipefail
cd "$(dirname "$0")/.."
if ! grep -q '#include "ExitOverlap.inl"' src/Motion.cpp; then
  echo "exitoverlap: hook not applied to src/Motion.cpp" >&2
  exit 3
fi
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-exitoverlap.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
cxx=${CXX:-c++}
flags=(-std=c++20 -O2 -Wall -Wextra -Isrc)
"$cxx" "${flags[@]}" -fno-access-control -c tests/ExitOverlapTest.cpp -o "$out/probe.o"
"$cxx" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check"
"$out/check"
