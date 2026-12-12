#!/bin/bash
# Portable 120 Hz journeys with the same static collisions as the desktop app.
#   bash tools/measure/endurance.sh 600 "12345 451 3201" "0 1" 20
# Keep each trace and the summary. Parallelism affects elapsed time only.
set -euo pipefail
cd "$(dirname "$0")/../.."
duration=${1:-300}
seeds=${2:-12345}
densities=${3:-1}
jobs=${4:-${HOSTMAN_JOBS:-4}}
[[ $duration =~ ^[1-9][0-9]*$ && $duration -le 3600 ]] || exit 2
[[ $jobs =~ ^[1-9][0-9]*$ && $jobs -le 128 ]] || exit 2
read -ra seed_list <<<"$seeds"
read -ra density_list <<<"$densities"
((${#seed_list[@]} && ${#density_list[@]})) || exit 2
root=${PEARL_TRACES:-${TMPDIR:-/tmp}}
mkdir -p "$root"
out=$(mktemp -d "$root/pearl-drive.XXXXXXXX")
echo "Output $out"
out=$(cd "$out" && pwd)
for seed in "${seed_list[@]}"; do
  [[ $seed =~ ^(0|[1-9][0-9]{0,9})$ && $seed -le 4294967295 ]] || exit 2
  for density in "${density_list[@]}"; do
    [[ $density =~ ^([01]([.][0-9]+)?|2([.]0+)?)$ ]] || exit 2
    for key in 1 2 3 4 5 6 7 8 9 0; do echo "$key $density $seed"; done
  done
done > "$out/matrix"
export out duration
export CXX=${CXX:-c++}
sources=(tools/measure/drive.cpp src/Motion.cpp src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp)
printf '%s\n' "${sources[@]}" | xargs -n 1 -P "$jobs" bash -ec '
  "$CXX" -std=c++20 -O3 -Isrc -DPEARL_WORLD_MEASURE -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" "$out"/*.o -o "$out/drive"
echo "Seconds $duration, up to $jobs concurrent drives"
sort -u "$out/matrix" | xargs -n 3 -P "$jobs" bash -ec '
  file="$out/$1-$2-$3.log"
  "$out/drive" "$1" "$duration" "$2" "$3" > "$file"
  grep -q "^result " "$file"
' _
echo "seed density key seconds metres end_kmh impacts off_road_s longest_stop_s stop_ended_at_s fixtures contacts" | tee "$out/summary.txt"
awk '
  FNR==1 {last=split(FILENAME,dirs,"/"); split(dirs[last],parts,"-"); sub(/[.]log$/,"",parts[3])}
  $1=="fixtures" {n=$2}
  $1=="fixture-contacts" {c=$2}
  $1=="result" {
    for (i=3;i<9;++i) sub(/[a-z].*/,"",$i)
    sub(/-$/,"",$6)
    sub(/ending@/,"",$9); sub(/s$/,"",$9)
    print parts[3],parts[2],$2,$3,$4,$5,$6,$7,$8,$9,n,c
  }
' "$out"/[0-9]-*.log | tee -a "$out/summary.txt"
