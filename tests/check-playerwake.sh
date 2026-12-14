#!/bin/bash
# The Cruiser's straight ghosts against a turning car the pilot waits on (docs/PlayerWake.md).
# Portable C++20; lane: test (Linux). Needs the PlayerWake hook in src/Motion.cpp.
# Builds the test twice: the rule ON must pass its controls and drives; the stock rule (-DPEARL_PLAYERWAKE_OFF)
# must still show the phantom stop (else exit 4, witness lost). Prints both side by side.
set -uo pipefail
cd "$(dirname "$0")/.."
grep -q 'playerWakeClear(d, b, f)' src/Motion.cpp || { echo "PlayerWake hook not in src/Motion.cpp"; exit 3; }
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-playerwake.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
jobs=${HOSTMAN_JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 6 )); then jobs=6; fi
export out CXX=${CXX:-c++}
mkdir -p "$out/lib" "$out/on" "$out/off"
{ printf 'lib %s\n' src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp
  echo "on tests/PlayerWakeTest.cpp"; echo "off tests/PlayerWakeTest.cpp"; } |
  xargs -n 2 -P "$jobs" bash -ec '
    flags="-std=c++20 -O3 -Isrc -Itests -DPEARL_WORLD_MEASURE"
    case $1 in on) flags+=" -fno-access-control ${PLAYERWAKE_FLAGS:-}" ;; off) flags+=" -fno-access-control -DPEARL_PLAYERWAKE_OFF" ;; esac
    "$CXX" $flags -c "$2" -o "$out/$1/$(basename "$2").o"' _ || { echo "Build failed"; exit 2; }
"$CXX" "$out"/lib/*.o "$out"/on/*.o -o "$out/on/check" && "$CXX" "$out"/lib/*.o "$out"/off/*.o -o "$out/off/check" || exit 2
"$out/off/check" > "$out/off.txt"; offrc=$?
"$out/on/check" > "$out/on.txt"; onrc=$?
echo "== Stock rule (PEARL_PLAYERWAKE_OFF)"; cat "$out/off.txt"
echo "== PlayerWake"; cat "$out/on.txt"
echo "== Side by side"
paste -d '\n' <(grep -E '^(DRIVE|ROUTE)' "$out/off.txt" | sed 's/^/stock      /') <(grep -E '^(DRIVE|ROUTE)' "$out/on.txt" | sed 's/^/playerwake /')
# Outside the bend class the rule must change nothing: the route drive matches the stock rule.
[[ $(grep '^ROUTE' "$out/off.txt") == $(grep '^ROUTE' "$out/on.txt") && -n $(grep '^ROUTE' "$out/on.txt") ]] ||
  { echo "ROUTE DRIVE DIFFERS from the stock rule"; onrc=1; }
(( offrc == 0 )) || { echo "WITNESS LOST or stock drive failed (exit $offrc)"; exit 4; }
exit $onrc
