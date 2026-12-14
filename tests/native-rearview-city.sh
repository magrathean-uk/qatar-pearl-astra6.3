#!/bin/bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-rearview-city.XXXXXX")
printf 'Rear-view city output: %s\n' "$out"
mkdir -p "$out/objects" "$out/resources"
ln -s "$root/assets/textures" "$out/resources/textures"
ln -s "$root/assets/sky" "$out/resources/sky"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/resources/Pearl.metallib"
for source in "$root"/src/*.cpp; do
  name=$(basename "$source" .cpp)
  xcrun clang++ -std=c++20 -O1 -I"$root/src" -c "$source" -o "$out/objects/$name.o"
done
xcrun clang++ -std=c++20 -O1 -fobjc-arc -I"$root/src" -c "$root/src/Renderer.mm" -o "$out/objects/Renderer.o"
xcrun clang++ -std=c++20 -O1 -fobjc-arc -I"$root/src" -c "$root/tests/native-rearview-city.mm" -o "$out/objects/Test.o"
xcrun clang++ "$out"/objects/*.o -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics -o "$out/native-rearview-city"
"$out/native-rearview-city" "$out/resources" "$root/assets/pearl.map" "$out"
