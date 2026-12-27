#!/bin/bash
# Park conversation on the eastern lawn (docs/ParkChat.md): four standing adults on the real map over Terrain, Roads
# and Landscape. --adjacent also runs the StreetLife checks they must not disturb. Portable C++26; lane: test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
if (( $# > 1 )) || [[ $# == 1 && $1 != --adjacent ]]; then exit 2; fi
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-parkchat.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/StreetLife.cpp src/StreetLifeModels.cpp src/Roads.cpp src/Terrain*.cpp src/Landscape*.cpp src/Map.cpp tests/ParkChatTest.cpp |
  xargs -P "${PARKCHAT_JOBS:-4}" -n 1 bash -ec '"$CXX" -std=c++26 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
(ulimit -v 2600000; timeout 150 "$out/check" assets/pearl.map)
[[ ${1:-} == --adjacent ]] || exit 0
bash tests/check-streetlife.sh
