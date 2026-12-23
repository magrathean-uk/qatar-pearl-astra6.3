#!/bin/bash
# WatchScope (docs/WatchBend.md, Scope): BrakeWatch's turned-box confirmation
# only on paired short doglegs. Portable C++23; lane: test (Linux). Needs
# assets/pearl.map.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-watchscope.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc -fno-access-control tests/WatchScopeTest.cpp src/Map.cpp -o "$out/check"
"$out/check"
