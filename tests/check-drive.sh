#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-drive.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Isrc tests/DriveCheck.cpp src/Motion.cpp src/Map.cpp -o "$out/check-drive"
"$out/check-drive" "$@"
