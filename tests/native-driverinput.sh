#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${CLEAN_DEV_BUILDS:?need routed builds directory}"
work="$CLEAN_DEV_BUILDS/pearl-driverinput"
mkdir -p "$work"
out="${PEARL_OUT:-$work/build}"
res="$out/The Pearl Qatar.app/Contents/Resources"
if [[ -z ${PEARL_OUT:-} ]]; then
  # Reuse only this checkout's native world objects while iterating on App.mm.
  stamp="$work/world-built"
  if [[ ! -e "$stamp" || ! -e "$res/Pearl.metallib" ||
        -n $(find src assets tools/build.sh ! -name App.mm ! -name CaptureOptions.hpp -newer "$stamp" -print -quit) ]]; then
    PEARL_OUT="$out" bash tools/build.sh
    touch "$stamp"
  fi
fi
objects=()
for src in src/*.cpp src/*.mm; do
  [[ $src != src/App.mm ]] || continue
  name=${src##*/}
  objects+=("$out/obj/${name%.*}.o")
done
xcrun clang++ -std=c++20 -O2 -fobjc-arc -Isrc tests/native-driverinput.mm "${objects[@]}" \
  -framework Cocoa -framework Metal -framework MetalKit -framework QuartzCore \
  -framework ImageIO -framework CoreGraphics -framework AVFoundation -framework CoreVideo \
  -framework CoreMedia -framework GameController -o "$work/driverinput"
run=$(mktemp -d "$work/run.XXXXXXXX")
printf 'Driver input evidence in %s\n' "$run"
"$work/driverinput" "$res" "$run" 2>&1 | tee "$run/test.log"
cmp "$run/approach-182.png" "$run/approach-185.png"
if cmp -s "$run/street-182.png" "$run/street-185.png"; then
  echo 'The two exits rendered the same frame' >&2
  exit 1
fi
