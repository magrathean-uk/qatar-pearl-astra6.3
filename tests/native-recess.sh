#!/bin/bash
# Recess light integration (docs/RecessLight.md). Mac only; production renderer
# and shaders against an isolated synthetic fixture. No app, map or bundle.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 390 --label pearl-recess -- bash "$0"
fi
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-recess.XXXXXX")
printf 'Recess output: %s\n' "$out"

# Static: every G-buffer material read goes through gMaterial/gRecess. The only
# other byte decode is the overhead colour side target, which keeps its meaning.
raw=$(grep -c 'round(.*\.a\*255' "$root/src/Pearl.metal" || true)
[[ $raw == 1 ]] || { echo "recess: FAIL $raw raw alpha decodes in Pearl.metal (expected 1, localColour)"; exit 1; }
grep -q 'uint material = uint(round(c.a\*255));' "$root/src/Pearl.metal" ||
    { echo "recess: FAIL localColour decode changed"; exit 1; }
for use in 'uint m = gMaterial(paint.a);' 'gMaterial(colour.read(px).a)' 'gRecess(paint.a)'; do
    grep -qF "$use" "$root/src/Pearl.metal" || { echo "recess: FAIL missing consumer: $use"; exit 1; }
done

xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
# Test-only kernels over the shader's own code helpers.
cat > "$out/codes.metal" <<'EOF'
#include "Pearl.metal"
kernel void recessDecodeAll(device float2* out [[buffer(0)]], uint id [[thread_position_in_grid]]) {
    if (id>=256) return;
    float stored = float(id)/255.f;
    out[id] = float2(float(gMaterial(stored)),gRecess(stored));
}
kernel void recessEncodeGrid(device uint* out [[buffer(0)]], uint id [[thread_position_in_grid]]) {
    constexpr uint C=33, D=64;
    if (id>=32*C*D) return;
    uint m = id/(C*D), c = (id/D)%C, k = id%D;
    float a = gEncode(m,float(c)/float(C-1),(float(k)+.5f)/float(D));
    out[id] = uint(round(a*255.f));
}
EOF
xcrun -sdk macosx metal -I"$root/src" -c "$out/codes.metal" -o "$out/codes.air"
xcrun -sdk macosx metallib "$out/codes.air" -o "$out/codes.metallib"
xcrun clang++ -std=c++20 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-recess.mm" "$root/src/Renderer.mm" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-recess"
mkdir -p "$out/lit/ambient"
ln -s ../Pearl.metallib "$out/lit/Pearl.metallib"
# API validation catches a missing buffer 3 binding; shader validation an
# out-of-bounds visibility read. RECESS_VALIDATION=0 skips both.
if [[ ${RECESS_VALIDATION:-1} != 0 ]]; then
    export MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 MTL_DEBUG_LAYER_ERROR_MODE=assert
fi
"$out/native-recess" "$out"
