#!/bin/bash
# Turn promise replay (key 0, seed 3201, Linux --world trace, -1914,-303), real map. See docs/TurnPromise.md.
# Needs the TurnPromise hook in src/Motion.cpp. The replay places the logged cars through Motion's private state,
# hence -fno-access-control. The stock (off) case runs in the same binary through the turnPromiseOn seam.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-turnpromise.XXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++26 -O2 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/TurnPromiseTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check-turnpromise"
"$out/check-turnpromise" "$@"
