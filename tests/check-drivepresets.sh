#!/bin/bash
# Portable checks for V, G, E, F and K in the 120 Hz measurement (docs/DriveStarts.md):
# tools/measure/drive.cpp key parsing and rejects, V/G/E/F/K points against the
# literals in src/DriveStarts.hpp (bit for bit the same drive as a spawns.txt
# row at the same words), numbered keys unchanged, and the real
# tools/measure/endurance.sh CLI with and without a key list.
#   bash tests/check-drivepresets.sh [seconds]   (PEARL_DRIVEPRESETS_CLI=0 skips the CLI part)
set -euo pipefail
cd "$(dirname "$0")/.."
: "${CLEAN_DEV_BUILDS:=${TMPDIR:?TMPDIR or CLEAN_DEV_BUILDS must be set}}"
mkdir -p "$CLEAN_DEV_BUILDS"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-drivepresets-portable.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
cxx=${CXX:-c++}
secs=${1:-20}
jobs=${HOSTMAN_JOBS:-4}
((jobs > 5)) && jobs=5
repo=$(pwd)
fail() { echo "FAIL: $*" >&2; exit 1; }
"$cxx" -std=c++26 -O2 -Wall -Wextra -Werror -Isrc -c tools/measure/drive.cpp -o "$out/drive.o"
"$cxx" -std=c++26 -O2 -Isrc "$out/drive.o" src/Motion.cpp src/Map.cpp -o "$out/drive"
drive=$out/drive

# The literal --pose words of a start, from src/DriveStarts.hpp: flag x z yaw.
words() { awk -F'"' -v n="$1" '$0 ~ "inline constexpr Start " n "[{]" {print $2, $6, $8, $10}' src/DriveStarts.hpp; }
read -r vflag vx vz vyaw <<<"$(words venezia)"
read -r gflag gx gz gyaw <<<"$(words gateway)"
read -r eflag ex ez eyaw <<<"$(words eastbound)"
[[ $vflag == --venezia && $gflag == --gateway && -n $vyaw && -n $gyaw ]] || fail "DriveStarts.hpp literals not found"
[[ "$eflag $ex $ez $eyaw" == "--eastbound 39.25 -163.41 108" ]] || fail "E literals: $eflag $ex $ez $eyaw"

# Fixture: spawns.txt rows 1 and 2 are the V and G words, rows 3-10 the real rows.
fix=$out/fixture
mkdir -p "$fix/assets" "$out/nospawns/assets"
ln -s "$repo/assets/pearl.map" "$fix/assets/pearl.map"
ln -s "$repo/assets/pearl.map" "$out/nospawns/assets/pearl.map"
{
  echo "# fixture: V and G words, then real rows 3-10"
  echo "$vx $vz $vyaw Venezia"
  echo "$gx $gz $gyaw Gateway"
  grep -v '^#' assets/spawns.txt | grep -v '^$' | sed -n '3,10p'
} > "$fix/assets/spawns.txt"
(($(grep -vc '^#' "$fix/assets/spawns.txt") == 10)) || fail "fixture spawns.txt needs 10 rows"
# Second fixture: row 1 is the E words, rows 2-10 the real rows.
fixe=$out/fixture-e
mkdir -p "$fixe/assets"
ln -s "$repo/assets/pearl.map" "$fixe/assets/pearl.map"
{
  echo "# fixture: E words, then real rows 2-10"
  echo "$ex $ez $eyaw Eastbound"
  grep -v '^#' assets/spawns.txt | grep -v '^$' | sed -n '2,10p'
} > "$fixe/assets/spawns.txt"
(($(grep -vc '^#' "$fixe/assets/spawns.txt") == 10)) || fail "E fixture spawns.txt needs 10 rows"

# The last park run uses the same coordinates through both parsers.
read -r fflag fx fz fyaw <<<"$(words floresta)"
[[ "$fflag $fx $fz $fyaw" == "--floresta 795.37 -200.93 100.2" ]] || fail "F literals"
fixf=$out/floresta
mkdir -p "$fixf/assets"
ln -s "$repo/assets/pearl.map" "$fixf/assets/pearl.map"
{ echo "$fx $fz $fyaw Floresta"; grep -v '^#' assets/spawns.txt | grep -v '^$' | sed -n '2,10p'; } > "$fixf/assets/spawns.txt"

# The approach to the Al Safliya kiosks starts before both numbered routes reach the towers.
read -r kflag kx kz kyaw <<<"$(words safliya)"
[[ "$kflag $kx $kz $kyaw" == "--safliya -2253.0791 -348.2090 99.549" ]] || fail "K literals"
fixk=$out/safliya
mkdir -p "$fixk/assets"
ln -s "$repo/assets/pearl.map" "$fixk/assets/pearl.map"
{ echo "$kx $kz $kyaw Kiosks"; grep -v '^#' assets/spawns.txt | grep -v '^$' | sed -n '2,10p'; } > "$fixk/assets/spawns.txt"

# Missing or invalid input: exit 2, nothing measured.
expect2() {
  local rc=0
  (cd "$fix" && "$drive" "$@" > "$out/reject.log" 2>&1) || rc=$?
  ((rc == 2)) || fail "drive $* exited $rc, wanted 2"
  ! grep -q '^result ' "$out/reject.log" || fail "drive $* measured"
}
expect2
expect2 V
expect2 1
for bad in X v g VG GV Venezia 10 -1 '' 1x ' 1' 'V ' A B; do expect2 "$bad" 5; done
for bad in S s k Safliya Kiosks KF FK 'K ' ' K' f EF FE Floresta 'F ' ' F' e EV VE Eastbound 'E ' ' E'; do expect2 "$bad" 5; done
expect2 V 0
expect2 G 3601
expect2 F 0
expect2 K 0
expect2 E 0
expect2 E 3601
expect2 3 0
rc=0; (cd "$out/nospawns" && "$drive" 1 2 > /dev/null) || rc=$?
((rc == 2)) || fail "numbered key without spawns.txt exited $rc"
(cd "$out/nospawns" && "$drive" V 2 > "$out/nospawns.log") || fail "V needs no spawns.txt"
grep -q '^result V 2s ' "$out/nospawns.log" || fail "V without spawns.txt"
(cd "$out/nospawns" && "$drive" E 2 > "$out/nospawns-e.log") || fail "E needs no spawns.txt"
grep -q '^result E 2s ' "$out/nospawns-e.log" || fail "E without spawns.txt"

run() { local dir=$1; shift; (cd "$dir" && "$drive" "$@"); }
# The label is the only column that may differ between two routes to one start.
same() { awk '$1=="start" {next} $1~/^(track|shoulder|leg|event|result)$/ {$2="K"} {print}' "$1"; }

# V, G, E, F and K: start line from the literals, then the same drive as the fixture row.
check_start() {
  local key=$1 row=$2 seed=$3 flag=$4 x=$5 z=$6 yaw=$7 at=${8:-$fix}
  run "$at" "$key" "$secs" 1 "$seed" > "$out/$key.log"
  run "$at" "$row" "$secs" 1 "$seed" > "$out/row$row.log"
  read -r tag label f lx lz lyaw _ < "$out/$key.log"
  [[ "$tag $label $f $lx $lz $lyaw" == "start $key $flag $x $z $yaw" ]] || fail "$key start line: $(head -1 "$out/$key.log")"
  grep -q "^track $key 1.000 " "$out/$key.log" || fail "$key track label"
  grep -q "^result $key ${secs}s " "$out/$key.log" || fail "$key result label"
  ! grep -qE '^(track|shoulder|leg|event|result) [0-9] ' "$out/$key.log" || fail "$key log has a numbered label"
  diff <(same "$out/$key.log") <(same "$out/row$row.log") > /dev/null || fail "$key differs from the same words as spawns row $row"
  echo "$key: $(grep '^start ' "$out/$key.log"); $(grep '^result ' "$out/$key.log")"
}
check_start V 1 2026 "$vflag" "$vx" "$vz" "$vyaw"
check_start G 2 12345 "$gflag" "$gx" "$gz" "$gyaw"
grep -q "^track V 1.000 " "$out/V.log" && grep -q "^track 1 1.000 " "$out/row1.log" || fail "labels"
check_start F 1 12345 "$fflag" "$fx" "$fz" "$fyaw" "$fixf"
check_start K 1 12345 "$kflag" "$kx" "$kz" "$kyaw" "$fixk"
check_start E 1 3201 "$eflag" "$ex" "$ez" "$eyaw" "$fixe"

# Numbered keys: the row the key names, numeric labels, no start line.
for key in 3 0; do
  run "$repo" "$key" "$secs" 1 12345 > "$out/real$key.log"
  run "$fix" "$key" "$secs" 1 12345 > "$out/fix$key.log"
  cmp -s "$out/real$key.log" "$out/fix$key.log" || fail "key $key does not read its spawns.txt row"
  grep -q "^result $key ${secs}s " "$out/real$key.log" || fail "key $key result label"
  ! grep -q '^start ' "$out/real$key.log" || fail "key $key printed a start line"
done
run "$repo" 01 2 1 12345 > "$out/key01.log"
grep -q '^result 1 2s ' "$out/key01.log" || fail "key 01 reads as 1"
grep -q "^track E 1.000 " "$out/E.log" || fail "E label"
echo "drive.cpp: keys, rejects and V/G/E/F/K starts passed"

[[ ${PEARL_DRIVEPRESETS_CLI:-1} == 0 ]] && exit 0
# The real CLI: bad key lists stop before any build.
for bad in "S" "k" "1 Kx" "1 X" "V,G" "VG" "v g" "10" "e" "V E," "EV"; do
  rc=0; PEARL_TRACES="$out/rejected" bash tools/measure/endurance.sh 2 12345 1 "$jobs" "$bad" > /dev/null 2>&1 || rc=$?
  ((rc == 2)) || fail "endurance.sh key list '$bad' exited $rc"
done
[[ ! -e $out/rejected ]] || fail "a rejected key list made an output folder"
cli() { PEARL_TRACES="$out/traces" bash tools/measure/endurance.sh "$@" | tee "$out/cli.txt" >&2; sed -n 's/^Output //p' "$out/cli.txt"; }
rows() { awk 'NR>1 && NF==12 && $1==12345 && $2==1 && $11>0 && $12!="" {print $3}' "$1" | sort | tr '\n' ' '; }
dir=$(cli 2 12345 1 "$jobs")
[[ $(head -1 "$dir/summary.txt") == "seed density key seconds metres end_kmh impacts off_road_s longest_stop_s stop_ended_at_s fixtures contacts" ]] || fail "default header"
[[ $(rows "$dir/summary.txt") == "0 1 2 3 4 5 6 7 8 9 " && $(wc -l < "$dir/summary.txt") -eq 11 ]] || fail "default summary rows"
[[ ! -e $dir/summary-starts.txt ]] && ! compgen -G "$dir/[VGEFK]-*" > /dev/null || fail "default run made V/G/E/F/K output"
dir=$(cli 2 12345 1 "$jobs" "1 V G 0 V")
[[ $(rows "$dir/summary.txt") == "0 1 " && $(wc -l < "$dir/summary.txt") -eq 3 ]] || fail "numbered summary with V G"
[[ $(rows "$dir/summary-starts.txt") == "G V " && $(wc -l < "$dir/summary-starts.txt") -eq 3 ]] || fail "starts summary"
for f in 0-1-12345 1-1-12345 V-1-12345 G-1-12345; do [[ -s $dir/$f.log ]] || fail "missing $f.log"; done
(($(ls "$dir"/*.log | wc -l) == 4)) || fail "log count"
grep -q '^start V --venezia ' "$dir/V-1-12345.log" && grep -q '^start G --gateway ' "$dir/G-1-12345.log" || fail "CLI V/G start lines"
dir=$(cli 2 12345 1 "$jobs" "G")
[[ $(rows "$dir/summary-starts.txt") == "G " && $(wc -l < "$dir/summary.txt") -eq 1 ]] || fail "G-only run"
cat "$dir/summary-starts.txt"
dir=$(cli 2 12345 1 "$jobs" "E F K 3")
[[ $(rows "$dir/summary-starts.txt") == "E F K " && $(rows "$dir/summary.txt") == "3 " ]] || fail "E, F and K run"
grep -q '^start E --eastbound 39.25 -163.41 108 ' "$dir/E-1-12345.log" || fail "CLI E start line"
cat "$dir/summary-starts.txt"
grep -q '^start F --floresta 795.37 -200.93 100.2 ' "$dir/F-1-12345.log" || fail "CLI F start line"
grep -q '^start K --safliya -2253.0791 -348.2090 99.549 ' "$dir/K-1-12345.log" || fail "CLI K start line"
echo "Drive preset measurement checks passed"
