#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-vivabasin.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Roads,Landmarks}.cpp tests/VivaBasinTest.cpp |
  xargs -P 2 -n 1 bash -ec '"$CXX" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
if [ -n "${VIVA_VIEW_DIR:-}" ]; then mkdir -p "$VIVA_VIEW_DIR"; fi
"$out/check"
