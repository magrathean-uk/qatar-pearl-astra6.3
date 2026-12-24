#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${CLEAN_DEV_BUILDS:?need routed builds directory}"
work="$CLEAN_DEV_BUILDS/pearl-driverinput"
mkdir -p "$work"
out="${PEARL_OUT:-$work/build}"
res="$out/The Pearl Qatar.app/Contents/Resources"
if [[ -n ${PEARL_OUT:-} ]]; then
  # A supplied build must be complete and from these sources (tools/native-fixtures.sh).
  bash tools/native-fixtures.sh --verify-build "$PEARL_OUT"
else
  # Reuse this routed build only while every source it compiled is byte-identical.
  # App.mm is compiled into the test itself, so editing it needs no rebuild.
  stamp="$work/world-source.sha256"
  want=$(bash tools/native-fixtures.sh --fingerprint --except src/App.mm)
  if [[ ! -s "$stamp" || $(cat "$stamp") != "$want" || ! -e "$res/Pearl.metallib" ]]; then
    printf 'building\n' > "$stamp"
    PEARL_SIGN_IDENTITY= PEARL_NOTARY_PROFILE= PEARL_OUT="$out" bash tools/build.sh
    [[ $(bash tools/native-fixtures.sh --fingerprint --except src/App.mm) == "$want" ]] ||
      { echo 'Sources changed during the build' >&2; exit 1; }
    printf '%s\n' "$want" > "$stamp"
  fi
fi
objects=()
for src in src/*.cpp src/*.mm; do
  [[ $src != src/App.mm ]] || continue
  name=${src##*/}
  objects+=("$out/obj/${name%.*}.o")
done
xcrun clang++ -std=c++23 -O2 -fobjc-arc -Isrc tests/native-driverinput.mm "${objects[@]}" \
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
