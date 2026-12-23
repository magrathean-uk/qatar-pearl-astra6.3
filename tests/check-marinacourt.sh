#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marinacourt.XXXXXXXX")
trap 'rm -f "$out/plan" "$out/check" && rmdir "$out"' EXIT
# Motion must be able to consume the plan without linking a scene builder.
"${CXX:-c++}" -std=c++23 -Wall -Wextra -Werror -Isrc -x c++ - -o "$out/plan" <<'CPP'
#include "MarinaCourt.hpp"
int main() { return !pearl::marinacourt::bays({}).empty(); }
CPP
"$out/plan"
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc tests/MarinaCourtTest.cpp \
    src/Map.cpp src/Roads.cpp src/Terrain.cpp -o "$out/check"
"$out/check"
