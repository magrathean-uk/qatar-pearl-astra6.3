#!/bin/bash
# Renderer smoke check and its focused probes (tests/check-metal-native.mm, docs/Illumination.md). Mac only, no app
# launch. Each mode has its own resource folder: the app's assets, all but the street field, or no assets at all. The
# smoke check is one of the last: it expects the bright procedural sky, and the surveyed sky of the assets is darker at
# the horizon. The probe and sign modes write their own files, among them missing, partial and invalid reflection probes.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-metal.XXXXXX")
printf 'Metal check output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++20 -O1 -fobjc-arc -UNDEBUG -I"$root/src" "$root/tests/check-metal-native.mm" "$root/src/Renderer.mm" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/check-metal-native"

for kind in smoke illumination mirror sky field nostreets fallback; do
    mkdir "$out/$kind"
    ln -s ../Pearl.metallib "$out/$kind/Pearl.metallib"
    [[ $kind != fallback && $kind != smoke ]] || continue
    ln -s "$root/assets/textures" "$out/$kind/textures"
    mkdir "$out/$kind/sky"
    for file in "$root"/assets/sky/*; do
        case ${file##*/} in
        *.gz) ;;
        streets.rgba8) [[ $kind == nostreets ]] || ln -s "$file" "$out/$kind/sky/" ;;
        *) ln -s "$file" "$out/$kind/sky/" ;;
        esac
    done
done

run() {  # name, resource folder, mode and its arguments
    local name=$1 status=0
    shift
    echo "-- $name"
    "$out/check-metal-native" "$@" || status=$?
    [[ $status == 0 ]] || { echo "FAIL $name, exit $status (see tests/check-metal-native.mm)" >&2; failed=1; }
}
failed=0
# The smoke check compares whole frames for equality, so it runs without temporal history and lens effects.
PEARL_TAA=0 PEARL_OPTICS=0 run smoke "$out/smoke" "$out/road.png" "$out/water.png"
run illumination "$out/illumination" --illumination "$out/illumination.png"
run mirror "$out/mirror" --mirror-test "$out/mirror.png"
run sky "$out/sky" --sky "$out/sky.png"
run street-field "$out/field" --field-test "$out/nostreets" "$out/field.png"
run fallback "$out/fallback" --fallback "$out/fallback.png"
run sign "$out/fallback" --sign-test "$out/sign" "$out/sign.png"
run probes "$out/fallback" --probe-field-test "$out/probes"
exit "$failed"
