#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-aggregate.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
for flag in '' '-DPEARL_AGGREGATE=0 -DEXPECT_OFF'; do
    "${CXX:-c++}" -std=c++23 -Wall -Wextra -Werror -O2 -Isrc $flag tests/AggregateTest.cpp -o "$out/check"
    "$out/check"
done
