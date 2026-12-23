#!/bin/bash
# VB18 and VB19 lantern domes (docs/BahriyaLantern.md). Portable C++20, lane test (Linux).
# Builds the same test without the lantern as a reference, then checks the
# lantern build against it (nothing else may change).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-bahriyalantern.XXXXXX")
trap 'rm -rf "$out"' EXIT
export CXX=${CXX:-c++}
{
  echo "src/Districts.cpp $out/Districts.o"
  echo "src/Districts.cpp $out/Legacy.o -DPEARL_BAHRIYALANTERN_OFF"
  echo "src/Map.cpp $out/Map.o"
  echo "tests/BahriyaLanternTest.cpp $out/Test.o -Wall -Wextra -Werror"
  echo "tests/BahriyaLanternTest.cpp $out/LegacyTest.o -Wall -Wextra -Werror -DPEARL_BAHRIYALANTERN_OFF"
} | xargs -P "${HOSTMAN_JOBS:-3}" -L 1 bash -ec '"$CXX" -std=c++23 -O1 -Isrc "${@:3}" -c "$1" -o "$2"' _
"$CXX" "$out/Test.o" "$out/Districts.o" "$out/Map.o" -o "$out/check"
"$CXX" "$out/LegacyTest.o" "$out/Legacy.o" "$out/Map.o" -o "$out/legacy"
"$out/legacy" dump "$out/ref.bin"
"$out/check" --against "$out/ref.bin"
