#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-groundlight.XXXXXX")
trap 'rm -f "$out/test" "$out/fixture.pgl" && rmdir "$out"' EXIT
c++ -std=c++26 -O2 "$root/tools/ambient/test.cpp" "$root/src/Map.cpp" -o "$out/test"
"$out/test" "$out"
