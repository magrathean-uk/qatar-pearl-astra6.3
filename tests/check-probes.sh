#!/bin/sh
set -eu
: "${CLEAN_DEV_BUILDS:?}" "${TMPDIR:?}"
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
mkdir -p "$CLEAN_DEV_BUILDS/probes-tests" "$TMPDIR/pearl-probes-tests"
c++ -std=c++20 -O2 "$root/tools/probes/test.cpp" -o "$CLEAN_DEV_BUILDS/probes-tests/test"
"$CLEAN_DEV_BUILDS/probes-tests/test" "$TMPDIR/pearl-probes-tests"
c++ -std=c++20 -O2 "$root/tools/probes/test-placement.cpp" "$root/src/Map.cpp" -o "$CLEAN_DEV_BUILDS/probes-tests/placement"
"$CLEAN_DEV_BUILDS/probes-tests/placement"
