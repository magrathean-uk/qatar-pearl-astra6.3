#!/bin/bash
# Headless, map-free Metal fixture. Keep the test device out of app builds.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 180 --label pearl-nightfallback -- bash "$0"
fi
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-nightfallback.XXXXXX")
printf 'Night fallback fixture output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++20 -O1 -fobjc-arc -DPEARL_TEST_NIGHT_FALLBACK -I"$root/src" \
    "$root/tests/native-nightfallback.mm" "$root/src/Renderer.mm" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-nightfallback"
MTL_DEBUG_LAYER=1 "$out/native-nightfallback" "$out" 2>&1 | tee "$out/run.log"
# One warning per degraded init. The buffer fault runs again with FXAA and chrome.
expect() {
    local count
    count=$(grep -Fc "$1, using daylight" "$out/run.log" || true)
    [[ $count == "$2" ]] || { echo "Expected $2 warnings for $1, found $count" >&2; exit 1; }
}
expect 'Pearl night unavailable (driveBlockers)' 1
expect 'Pearl night unavailable (beamStops allocation)' 2
expect 'Pearl pipeline nightOcclusion failed' 1
