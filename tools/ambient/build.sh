#!/bin/sh
# Run from a snapshot containing src/, tools/probes/ and tools/ambient/.
set -eu
mode=${1:?cpu or cuda}; out=${2:?output path}; obj=${3:-${CLEAN_DEV_BUILDS:?set CLEAN_DEV_BUILDS or pass an object directory}/ambient-obj}
case "$mode" in cpu|cuda) ;; *) echo 'mode must be cpu or cuda' >&2; exit 2;; esac
mkdir -p "$obj"
defs=''; files='src/Map.cpp'
for layer in Terrain Roads Districts Landmarks Landscape Signs StreetLife; do
 if [ -f "src/$layer.cpp" ]; then upper=$(printf '%s' "$layer" | tr '[:lower:]' '[:upper:]'); defs="$defs -DHAVE_$upper"; files="$files $(find src -maxdepth 1 -name "$layer*.cpp" -print)"; fi
done
std=c++26
[ "$mode" = cpu ] || { defs="$defs -DGROUND_CUDA"; std=c++23; }  # airr-job.sh loads GCC 12.3 for CUDA 12.6
objects='';for f in $files tools/ambient/bake.cpp; do o="$obj/$(basename "${f%.cpp}").o";g++ -pipe -O3 -std=$std -fopenmp $defs -c "$f" -o "$o";objects="$objects $o";done
if [ "$mode" = cuda ]; then nvcc --objdir-as-tempdir -O3 -std=c++17 -arch=sm_90 -Xcompiler -fopenmp -c tools/ambient/cuda.cu -o "$obj/ground-cuda.o";nvcc -Xcompiler -fopenmp $objects "$obj/ground-cuda.o" -o "$out";else g++ -fopenmp $objects -o "$out";fi
