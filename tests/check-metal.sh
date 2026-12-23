#!/bin/bash
set -eu
build="$(mktemp -d "${TMPDIR:-/tmp}/pearl-culling.XXXXXXXX")"
trap 'rm -f "$build/check" && rmdir "$build"' EXIT
"${CXX:-c++}" -std=c++23 -Wall -Wextra -Werror -O1 -Isrc tests/check-metal.cpp -o "$build/check"
"$build/check"
