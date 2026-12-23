#!/bin/bash
# Exact in-mesh vertex welding for district meshes (docs/DistrictPack.md). Portable; runs on Linux.
# When src/Districts.cpp carries the hook it also builds populate without it and
# checks every hooked mesh, corner, instance and barrier against that reference.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-districtpack.XXXXXX")
trap 'rm -rf "$out"' EXIT
export CXX=${CXX:-c++}
hooked=0
if grep -q 'DistrictPack hook' src/Districts.cpp; then
  hooked=1
  mkdir -p "$out/ref"
  sed '/DistrictPack hook/d' src/Districts.cpp > "$out/ref/Districts.cpp"
fi
{
  echo "src/Districts.cpp $out/Districts.o"
  echo "src/Map.cpp $out/Map.o"
  echo "tests/DistrictPackTest.cpp $out/Test.o -Wall -Wextra -Werror"
  if [ "$hooked" = 1 ]; then echo "$out/ref/Districts.cpp $out/ref/Districts.o"; fi
} | xargs -P 3 -L 1 bash -ec '"$CXX" -std=c++23 -O1 -Isrc "${@:3}" -c "$1" -o "$2"' _
"$CXX" "$out/Test.o" "$out/Districts.o" "$out/Map.o" -o "$out/check"
run() { ( ulimit -v 2600000; timeout 135 "$@" ); }
if [ "$hooked" = 1 ]; then
  "$CXX" "$out/Test.o" "$out/ref/Districts.o" "$out/Map.o" -o "$out/ref/check"
  run "$out/ref/check" dump "$out/ref.bin"
  run "$out/check" --against "$out/ref.bin"
else
  run "$out/check"
fi
