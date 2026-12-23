#!/bin/bash
# Portable seated guest geometry. The separate diners check covers real map placement.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-guesttailoring.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/GuestTailoringTest.cpp -o "$out/tailoring-test"
"$out/tailoring-test"
