#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-probe.XXXXXX")
trap 'rm -f "$out/test" "$out/placement" "$out/synthetic.prb" && rmdir "$out"' EXIT
c++ -std=c++23 -O2 "$root/tools/probes/test.cpp" -o "$out/test"
"$out/test" "$out"
c++ -std=c++23 -O2 "$root/tools/probes/test-placement.cpp" "$root/src/Map.cpp" -o "$out/placement"
"$out/placement"
