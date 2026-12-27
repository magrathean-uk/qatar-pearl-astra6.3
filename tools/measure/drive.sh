#!/bin/bash
set -eu
cd "$(dirname "$0")/../.."
duration=${1:-180}
density=${2:-1}
setkeys=${3:-"1 2 3 4 5 6 7 8 9 0"}
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-roadtest.XXXXXX")
trap 'rm -f "$out"/drive "$out"/[0-9].log && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O3 -Wall -Wextra -Isrc tools/measure/drive.cpp src/Motion.cpp src/Map.cpp -o "$out/drive"
export out duration density
printf '%s\n' $setkeys | xargs -n 1 -P 5 bash -ec '"$out/drive" "$1" "$duration" "$density" > "$out/$1.log"' _
cat "$out"/[0-9].log
grep -h '^result ' "$out"/[0-9].log
