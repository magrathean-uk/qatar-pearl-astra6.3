#!/usr/bin/env bash
# Physical road review. Optional --all checks both ends on the public graph.
set -euo pipefail
cd "$(dirname "$0")/../.."
export CXX=${CXX:-c++}
dir=${PEARL_LANE_DIR:-build/review}
mkdir -p "$dir"
make -f tools/measure/Makefile -j"${JOBS:-3}" build/measure-obj/lanes
name=priority
if [[ ${1:-} == --all ]]; then name=public; fi
PEARL_LANE_PATHS="$dir/$name-paths.csv" build/measure-obj/lanes "$@" > "$dir/$name.csv"
echo "$dir/$name.csv"
