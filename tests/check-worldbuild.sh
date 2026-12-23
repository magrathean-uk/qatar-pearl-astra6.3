#!/bin/bash
# The whole city built side by side against the builders in turn (src/WorldBuild.hpp). Portable C++20; lane: test (Linux).
# --threads builds with ThreadSanitizer instead and takes several minutes.
set -euo pipefail
cd "$(dirname "$0")/.."
if (( $# > 1 )) || [[ $# == 1 && $1 != --threads ]]; then exit 2; fi
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-worldbuild.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++} extra=
[[ ${1:-} != --threads ]] || extra=-fsanitize=thread
jobs=${HOSTMAN_JOBS:-3}
printf '%s\n' tests/WorldBuildTest.cpp src/{Map,Roads,Terrain,Districts,Landmarks,Signs,SignsModels,StreetLife,StreetLifeModels,Motion}.cpp src/Landscape*.cpp |
  xargs -P "$jobs" -n 1 bash -ec '"$CXX" -std=c++20 -O2 $extra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" $extra "$out"/*.o -pthread -o "$out/check"
"$out/check" assets/pearl.map
