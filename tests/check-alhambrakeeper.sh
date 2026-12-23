#!/bin/bash
# Medina fountain garden groundskeeper on the real map with roads, districts and landscape, plus the Teatro attendant
# regression and, with --streetlife, the StreetLife suite (portable C++20, Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-alhambrakeeper.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/Map.cpp src/Roads.cpp src/Terrain.cpp src/Districts.cpp src/Signs{,Models}.cpp \
  src/Landscape*.cpp src/StreetLife{,Models}.cpp tests/AlhambraKeeperTest.cpp tests/TeatroAttendantTest.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
objs=$(ls "$out"/*.o | grep -v -e AlhambraKeeperTest -e TeatroAttendantTest)
"$CXX" $objs "$out/AlhambraKeeperTest.cpp.o" -o "$out/keeper"
"$CXX" $objs "$out/TeatroAttendantTest.cpp.o" -o "$out/attendant"
"$out/keeper"
"$out/attendant"
if [ "${1:-}" = --streetlife ]; then bash tests/check-streetlife.sh; fi
