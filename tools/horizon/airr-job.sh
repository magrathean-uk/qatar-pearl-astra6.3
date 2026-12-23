#!/bin/bash -l
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=8
#SBATCH --time=00:05:00
set -eu
module load gcc-native/14.2
export OMP_NUM_THREADS="${SLURM_CPUS_PER_TASK:-8}"
# The scheduler's private scratch is the build directory on this compute node.
builddir="${SLURM_TMPDIR:-$PWD}"
g++ -O3 -std=c++23 -fopenmp tools/horizon/bake.cpp src/Map.cpp -o "$builddir/pearl-streets-bake"
"$builddir/pearl-streets-bake" assets/pearl.map streets.rgba8
