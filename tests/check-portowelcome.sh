#!/bin/bash
# Standalone north garden, terrain contact, pavement and driver-view checks.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-portowelcome.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/porto"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Roads,Terrain,Landmarks}.cpp tests/PortoWelcomeTest.cpp |
  xargs -P 2 -n 1 bash -ec '"$CXX" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/porto"
if [ -n "${PORTO_VIEW_DIR:-}" ]; then mkdir -p "$PORTO_VIEW_DIR"; fi
"$out/porto"
