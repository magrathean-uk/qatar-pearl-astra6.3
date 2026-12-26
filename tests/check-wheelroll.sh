#!/bin/bash
# Wheel roll (src/WheelRadius.hpp): every traffic style turns its wheels by the distance driven over its own tyre radius.
# Portable C++26.
set -eu
cd "$(dirname "$0")/.."
CXX="${CXX:-c++}"
out="$(mktemp -d "${TMPDIR:-/tmp}/wheelroll-check.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"$CXX" -std=c++26 -O2 -Wall -Wextra -Isrc src/Motion.cpp tests/WheelRollTest.cpp -o "$out/wheelroll-test"
"$out/wheelroll-test"
echo "check-wheelroll: ok"
