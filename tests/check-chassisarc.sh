#!/bin/bash
# Chassis arc (docs/ChassisArc.md): pure geometry check of tests/ChassisArc.hpp. Linux lane test, seconds, no world.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/pearl-chassisarc.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra tests/ChassisArcTest.cpp -o "$work/chassisarc"
"$work/chassisarc"
