#!/bin/bash
# Portable check of the Street 181 stop bars on the real map, with a moved signal as the negative control.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-medinabars.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Isrc tests/MedinaBarsTest.cpp src/Map.cpp -o "$out/check"
"$out/check"
