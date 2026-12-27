#!/bin/bash
# Exact district mesh reuse (docs/DistrictReuse.md). Portable; runs on Linux.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-districtreuse.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc \
    tests/DistrictReuseTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check"
