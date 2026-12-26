#!/bin/bash
# The shipped assets/ambient/recess.pao against the buildings of this build (docs/Recess.md). Mac only.
# A mesh whose geometry changed after the bake has no entry any more and loses its corner shading without any message.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-recessfile.XXXXXX")
printf 'Recess file output: %s\n' "$out"
# The keys need the objects of the app itself. Other flags can change the last bit of a coordinate.
if [[ -n ${PEARL_OUT:-} ]]; then
  bash "$root/tools/native-fixtures.sh" --verify-build "$PEARL_OUT"
  build=$PEARL_OUT
else
  build="$out/build"
  PEARL_SIGN_IDENTITY= PEARL_NOTARY_PROFILE= PEARL_OUT="$build" bash "$root/tools/build.sh"
fi
objects=()
for layer in Map Terrain Roads Districts Landmarks; do objects+=("$build/obj/$layer.o"); done
xcrun clang++ -std=c++26 -O2 -I"$root/src" -I"$root/tools/recess" "$root/tests/native-recessfile.cpp" "${objects[@]}" \
  -o "$out/native-recessfile"
"$out/native-recessfile" "$root/assets/pearl.map" "$root/assets/ambient/recess.pao"
