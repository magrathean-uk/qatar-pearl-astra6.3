#!/bin/bash
# Traffic bodywork checks (src/VehiclesTraffic.inl). Portable C++23. Lane: test (Linux).
# Set TRAFFIC_VIEW_DIR=<dir> to also write CPU close-ups (PPM) of the oncoming SUV, sedan, hatch, luxury, pickup and a wheel.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/trafficbody-check.XXXXXX")"
trap 'rm -rf "$out"' EXIT
if [ -n "${TRAFFIC_VIEW_DIR:-}" ]; then mkdir -p "$TRAFFIC_VIEW_DIR"; fi
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Isrc src/Vehicles.cpp src/Motion.cpp tests/TrafficBodyTest.cpp -o "$out/trafficbody-test"
"$out/trafficbody-test"
echo "check-trafficbody: ok"
