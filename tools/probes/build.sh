#!/bin/sh
# Usage: build.sh cpu|cuda output-binary. Run in a snapshot containing src/, tools/ and assets/.
set -eu
mode=${1:?cpu or cuda}; out=${2:?output path}
case "$mode" in cpu|cuda) ;; *) echo 'mode must be cpu or cuda' >&2; exit 2;; esac
obj=${3:-${CLEAN_DEV_BUILDS:?set CLEAN_DEV_BUILDS or pass an object directory}/probes-obj}
mkdir -p "$obj"
std=c++26; [ "$mode" = cpu ] || std=c++23  # airr-job.sh loads GCC 12.3 for CUDA 12.6
flags="-O3 -std=$std -fopenmp"
defs=''; files='src/Map.cpp'
if [ -f src/Terrain.cpp ]; then defs="$defs -DHAVE_TERRAIN"; files="$files $(find src -maxdepth 1 -name 'Terrain*.cpp' -print)"; fi
if [ -f src/Roads.cpp ]; then defs="$defs -DHAVE_ROADS"; files="$files $(find src -maxdepth 1 -name 'Roads*.cpp' -print)"; fi
if [ -f src/Districts.cpp ]; then defs="$defs -DHAVE_DISTRICTS"; files="$files $(find src -maxdepth 1 -name 'Districts*.cpp' -print)"; fi
if [ -f src/Landmarks.cpp ]; then defs="$defs -DHAVE_LANDMARKS"; files="$files $(find src -maxdepth 1 -name 'Landmarks*.cpp' -print)"; fi
if [ -f src/Landscape.cpp ]; then defs="$defs -DHAVE_LANDSCAPE"; files="$files $(find src -maxdepth 1 -name 'Landscape*.cpp' -print)"; fi
if [ -f src/Signs.cpp ]; then defs="$defs -DHAVE_SIGNS"; files="$files $(find src -maxdepth 1 -name 'Signs*.cpp' -print)"; fi
if [ -f src/StreetLife.cpp ]; then defs="$defs -DHAVE_STREETLIFE"; files="$files $(find src -maxdepth 1 -name 'StreetLife*.cpp' -print)"; fi
[ "$mode" = cpu ] || defs="$defs -DPROBE_CUDA"
objects='';for f in $files tools/probes/bake.cpp; do o="$obj/$(basename "${f%.cpp}").o"; g++ -pipe $flags $defs -c "$f" -o "$o";objects="$objects $o";done
if [ "$mode" = cuda ]; then nvcc --objdir-as-tempdir -O3 -std=c++17 -arch=sm_90 -Xcompiler -fopenmp -c tools/probes/cuda.cu -o "$obj/cuda.o"; nvcc -Xcompiler -fopenmp $objects "$obj/cuda.o" -o "$out";else g++ -fopenmp $objects -o "$out";fi
