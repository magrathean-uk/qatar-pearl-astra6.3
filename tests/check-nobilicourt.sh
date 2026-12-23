#!/bin/bash
# Districts, real road paving, sign clearances and ground-solid contacts.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-nobilicourt.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
if [ -n "${NOBILI_COURT_VIEW_DIR:-}" ]; then mkdir -p "$NOBILI_COURT_VIEW_DIR"; fi
export out CXX=${CXX:-c++}
sources=(tests/NobiliCourtTest.cpp src/{Districts,Map,Motion,Terrain,Roads,Signs,SignsModels,StreetLife,StreetLifeModels}.cpp)
printf '%s\n' "${sources[@]}" | xargs -P 2 -n 1 bash -ec '
    "$CXX" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"
