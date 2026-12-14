#!/bin/bash
# Optional cloudless Gulf daylight (docs/BlueSky.md), portable part. Lane: test.
# --blue-sky parsing and manifest inheritance (tests/CameraTrackTest.cpp), the
# Frame default, and the shader and renderer wiring: one pad0 bit, one call
# in sceneSky before scattering, nothing else claims bit 12.
set -eu
cd "$(dirname "$0")/.."
: "${CLEAN_DEV_BUILDS:=${TMPDIR:?TMPDIR or CLEAN_DEV_BUILDS must be set}}"
out="$CLEAN_DEV_BUILDS/pearl-bluesky-portable"
mkdir -p "$out"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -O2 -Isrc tests/CameraTrackTest.cpp -o "$out/check-track"
"$out/check-track" "$out"
cat > "$out/frame.cpp" <<'EOF'
#include "Pearl.hpp"
int main() {
  pearl::Frame f;
  return (!f.blueSky && !f.haze && !f.night) ? 0 : 1;
}
EOF
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Isrc "$out/frame.cpp" -o "$out/frame"
"$out/frame" || { echo 'Frame.blueSky must default to off' >&2; exit 1; }
fail() { echo "blue-sky wiring: $*" >&2; exit 1; }
grep -q 'constant uint pearlBlueSkyFlag = 1u<<12;' src/BlueSky.metal.h || fail 'shader flag'
grep -q 'constexpr uint32_t blueSkyFlag = 1u<<12;' src/Renderer.mm || fail 'renderer flag'
grep -q '(hasSky && frame.blueSky ? blueSkyFlag : 0u)' src/Renderer.mm || fail 'pad0 hook'
grep -q 'frame.blueSky!=lastBlueSky' src/Renderer.mm || fail 'history reset on toggle'
[[ $(grep -c 'pearlBlueSky(' src/Pearl.metal) == 1 ]] || fail 'one sceneSky call'
awk '/^float3 sceneSky\(/{s=1} s&&/pearlBlueSky\(skyL/{b=NR} s&&/float scattering=/{c=NR} s&&/^}/{exit}
     END{exit !(b && c && b<c)}' src/Pearl.metal || fail 'call must precede scattering inside sceneSky'
if grep -nE '1u ?<< ?12|<<12u|4096u' src/*.metal src/*.metal.h src/*.h src/*.mm src/*.hpp |
   grep -v 'src/BlueSky.metal.h:.*pearlBlueSkyFlag' | grep -v 'src/Renderer.mm:.*blueSkyFlag'; then
  fail 'pad0 bit 12 claimed elsewhere'
fi
printf '%s\n' 'Blue-sky portable checks passed'
