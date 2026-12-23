#!/bin/bash
# Surveyed Pearl Boulevard portal truss (docs/PortalTruss.md). Portable C++20, lane test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-portaltruss.XXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out
printf '%s\n' tests/PortalTrussTest.cpp src/{Map,Roads,Signs,SignsModels}.cpp |
  xargs -P3 -I% bash -ec 'file=$1; "${CXX:-c++}" -Isrc -std=c++23 -O1 -Wall -Wextra -c "$file" -o "$out/${file##*/}.o"' _ %
"${CXX:-c++}" "$out"/*.o -o "$out/check"
"$out/check" assets/pearl.map
