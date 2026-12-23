#!/bin/bash
# Two-way turning loop at -2026,441 (docs/LoopEntry.md): 120 Hz journeys with the
# app's walls and fixtures must not stall for 30 s, hit anything or leave the road.
#   bash tests/check-loopentry.sh [seconds]   (default 1500)
set -euo pipefail
cd "$(dirname "$0")/.."
seconds=${1:-1500}
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-loopentry.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
jobs=${HOSTMAN_JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 4 )); then jobs=4; fi
export out CXX=${CXX:-c++}
sources=(tools/measure/drive.cpp src/Motion.cpp src/Map.cpp src/Landscape*.cpp
         src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp)
printf '%s\n' "${sources[@]}" | xargs -n 1 -P "$jobs" bash -ec '
  "$CXX" -std=c++23 -O3 -Isrc -DPEARL_WORLD_MEASURE -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" "$out"/*.o -o "$out/drive"
fail=0
while read -r key seed; do
  log="$out/$key-$seed.log"
  "$out/drive" "$key" "$seconds" 1 "$seed" > "$log"
  line=$(grep '^result ' "$log")
  contacts=$(awk '$1=="fixture-contacts"{print $2}' "$log")
  echo "$line contacts=$contacts"
  read -r _ _ _ _ _ hits off slow _ <<<"$line"
  hits=${hits%%-*}; off=${off%%s-*}; slow=${slow%%s-*}
  if [[ $hits != 0 || $contacts != 0 ]] || awk -v o="$off" -v s="$slow" 'BEGIN{exit !(o>0 || s>=30)}'; then
    echo "FAIL $key/$seed"; fail=1
  fi
done <<'EOF'
7 3201
V 2026
EOF
exit $fail
