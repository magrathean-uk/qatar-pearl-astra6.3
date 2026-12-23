#!/bin/bash
# Roundabout exit hold (docs/RingGhost.md). Builds RingGhostTest.cpp against
# src/Motion.cpp with the pilotLeaves hook removed (it must reproduce the
# hold) and with the hook (added to a temporary copy if the tree lacks it).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-ringghost.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
mkdir -p "$out/base" "$out/fix"
flags=(-std=c++23 -O2 -Wall -Wextra)
export INC='#include "TurnStand.inl"'
export GAP='      float gap = c.speed > 1.0f ? std::min(mergingGap(c, u), crossApproachGap(c)) : pilotContact(mkObb(c.p, c.yaw, c.hl, c.hw), c.h, 0.15f);'
export HOOK='      if (pilotLeaves(c, gap)) continue;  // RingGhost.inl'
grep -qF "$GAP" src/Motion.cpp || { echo "gap anchor missing in brakeForTraffic"; exit 1; }
grep -qF "$INC" src/Motion.cpp || { echo "include anchor missing"; exit 1; }
perl -ne 'print unless /^\Q$ENV{HOOK}\E$/ || /^#include "RingGhost\.inl"$/' src/Motion.cpp > "$out/base/Motion.cpp"
perl -pe 's/^(\Q$ENV{INC}\E)$/$1\n#include "RingGhost.inl"/; s/^(\Q$ENV{GAP}\E)$/$1\n$ENV{HOOK}/' "$out/base/Motion.cpp" > "$out/fix/Motion.cpp"
! grep -qF "pilotLeaves" "$out/base/Motion.cpp" || { echo "baseline still hooked"; exit 1; }
[ "$(grep -cF "$HOOK" "$out/fix/Motion.cpp")" = 1 ] || { echo "hook not applied once"; exit 1; }
build() {
  "${CXX:-c++}" "${flags[@]}" -I"$out/$1" -Isrc -Itests -fno-access-control ${2:-} -c tests/RingGhostTest.cpp -o "$out/$1.o"
  "${CXX:-c++}" "${flags[@]}" -Isrc "$out/$1.o" src/Map.cpp -o "$out/$1.bin"
}
build base -DRG_BASELINE & b=$!; build fix & f=$!; wait $b; wait $f
echo "baseline:"; "$out/base.bin"
echo "with hook:"; "$out/fix.bin"
