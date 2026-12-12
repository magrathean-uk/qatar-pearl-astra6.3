#!/bin/bash -l
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=8
#SBATCH --gpus=1
#SBATCH --time=00:10:00
set -eu
module load gcc-native/12.3 cuda/12.6
export OMP_NUM_THREADS=8
builddir="${SLURM_TMPDIR:-$PWD/build}"
mkdir -p "$builddir"
tools/probes/build.sh cuda "$builddir/pearl-probe-bake" "$builddir/probe-obj"
srun --nodes=1 --ntasks=1 --cpus-per-task=8 --gpus=1 "$builddir/pearl-probe-bake" assets/pearl.map "${PROBE_OUTPUT:-probes.prb}" --sun "${PROBE_SUN_X:--.812}" "${PROBE_SUN_Y:-.399}" "${PROBE_SUN_Z:-.428}"
