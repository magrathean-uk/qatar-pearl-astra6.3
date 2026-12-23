#!/bin/bash
# The real portal, road and bridge builders, without the native renderer.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-portallights.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
pids=()
for unit in tests/PortalLightsTest.cpp src/{Districts,Map,Roads,Landmarks}.cpp; do
    "${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc -c "$unit" -o "$out/${unit##*/}.o" &
    pids+=("$!")
done
status=0
for pid in "${pids[@]}"; do wait "$pid" || status=$?; done
if [ "$status" -ne 0 ]; then exit "$status"; fi
"${CXX:-c++}" "$out"/*.o -o "$out/check"
"$out/check"
