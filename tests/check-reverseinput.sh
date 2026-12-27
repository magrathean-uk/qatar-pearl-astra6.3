#!/bin/bash
# S or Down reverse rules and the shared drive on Motion (tests/ReverseInputTest.cpp).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-reverseinput.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Werror -Isrc -Itests tests/ReverseInputTest.cpp \
  src/Motion.cpp src/Map.cpp src/Roads.cpp src/Landmarks.cpp src/Landscape*.cpp \
  src/Signs.cpp src/SignsModels.cpp -o "$out/check"
"$out/check"
