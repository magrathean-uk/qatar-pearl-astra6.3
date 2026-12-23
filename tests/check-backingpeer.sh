#!/bin/bash
# Backing peer: approach into a reversing car's retreat (V start, seed 3201, 891 s), real map. See docs/BackingPeer.md.
# Needs the BackingPeer hook in src/Motion.cpp. The replay places the recorded cars through Motion's private state,
# hence -fno-access-control.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-backingpeer.XXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++23 -O2 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -fno-access-control -c tests/BackingPeerTest.cpp -o "$out/probe.o"
"${CXX:-c++}" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check-backingpeer"
"$out/check-backingpeer"
