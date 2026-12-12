#!/bin/bash
# Golden-hour sky layer through the production Metal renderer. Mac only.
# Run under the shared GPU pool: hostload run --pool xcode -- bash tests/native-twilight.sh
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-twilight-test.XXXXXX")
printf 'Twilight fixture output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
xcrun clang++ -std=c++20 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-twilight.mm" "$root/src/Renderer.mm" \
  -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics -o "$out/native-twilight"
layer="$root/assets/sky/twilight.rgb9e5"
for kind in full none partial corrupt; do
  mkdir -p "$out/$kind/sky"
  cp "$out/Pearl.metallib" "$out/$kind/"
  cp "$root"/assets/sky/spec*.rgba16f "$root/assets/sky/diffuse.rgba16f" "$out/$kind/sky/"
done
cp "$layer" "$out/full/sky/"
head -c 2097152 "$layer" > "$out/partial/sky/twilight.rgb9e5"
cp "$layer" "$out/corrupt/sky/twilight.rgb9e5"
printf '\377' | dd of="$out/corrupt/sky/twilight.rgb9e5" bs=1 seek=1000000 conv=notrunc 2>/dev/null
"$out/native-twilight" "$out"
