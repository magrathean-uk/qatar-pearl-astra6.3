#!/bin/bash
# Real-site registration, indexed coverage and spray clocks. Optional argument saves a plan view.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-medinasplash.XXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc tests/MedinaSplashTest.cpp \
    src/Terrain.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check" assets/pearl.map "$@"
