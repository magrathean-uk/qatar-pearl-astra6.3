#!/bin/bash
# Flower divider spacing (docs/BlossomSpacing.md): layout metric of the default and the earlier layout in src/BoulevardBloom.hpp.
# --adjacent also runs the divider bed's own checks. Portable C++20; lane: test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
if (( $# > 1 )) || [[ $# == 1 && $1 != --adjacent ]]; then exit 2; fi
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-blossomspacing.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
CXX=${CXX:-c++}
"$CXX" -std=c++20 -O2 -Wall -Wextra -Werror -Isrc tests/BlossomSpacingTest.cpp -o "$out/spacing"
"$out/spacing"
[[ ${1:-} == --adjacent ]] || exit 0
bash tests/check-boulevardbloom.sh
bash tests/check-boulevardgarden.sh
bash tests/check-landscape.sh
