#!/bin/bash
# Plain P braking a rolling reverse to a true stop (tests/BrakingPauseTest.cpp).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-brakingpause.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Werror -Isrc -Itests tests/BrakingPauseTest.cpp \
  src/Motion.cpp src/Map.cpp src/Roads.cpp src/Landmarks.cpp src/Landscape*.cpp \
  src/Signs.cpp src/SignsModels.cpp -o "$out/check"
"$out/check"
