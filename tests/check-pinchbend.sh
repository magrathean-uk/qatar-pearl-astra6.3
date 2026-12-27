#!/bin/bash
# LanePinch replays (docs/LanePinch.md): the G 7 dogleg and the key 6
# seed 3201 gateway diverge. Builds the baseline from src/Motion.cpp with
# the pinchGhostBody hook removed (it must reproduce the diverge hold) and
# the fixed build with the hook present (added to a temporary copy if the
# tree does not carry it yet).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-pinchbend.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
mkdir -p "$out/base" "$out/fix"
flags=(-std=c++26 -O3 -Wall -Wextra)
export STRAIGHT='if (c.speed > 2.0f) B.push_back({c.p + fwd2(c.yaw) * (c.speed * 0.6f), fwd2(c.yaw) * c.speed, c.yaw, c.hl, c.hw, int(i), true, c.h}); }'
export HOOKED='if (c.speed > 2.0f) B.push_back(pinchGhostBody(c, int(i))); }'
perl -pe 's/\Q$ENV{HOOKED}\E/$ENV{STRAIGHT}/' src/Motion.cpp > "$out/base/Motion.cpp"
perl -pe 's/\Q$ENV{STRAIGHT}\E/$ENV{HOOKED}/' src/Motion.cpp > "$out/fix/Motion.cpp"
grep -qF "$STRAIGHT" "$out/base/Motion.cpp" || { echo "baseline anchor missing in buildBodies"; exit 1; }
grep -qF "$HOOKED" "$out/fix/Motion.cpp" || { echo "hook anchor missing in buildBodies"; exit 1; }
build() {
  "${CXX:-c++}" "${flags[@]}" -I"$out/$1" -Isrc -fno-access-control ${2:-} -c tests/LanePinchTest.cpp -o "$out/$1.o"
  "${CXX:-c++}" "${flags[@]}" -Isrc "$out/$1.o" src/Map.cpp -o "$out/$1.bin"
}
build base -DLP_BASELINE & build fix & wait
echo "baseline (straight ghost):"; "$out/base.bin"
echo "with hook:"; "$out/fix.bin"
