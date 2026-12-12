#!/bin/bash -l
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=8
#SBATCH --gpus=1
#SBATCH --time=00:15:00
set -eu
module load gcc-native/12.3 cuda/12.6
export OMP_NUM_THREADS=8
# Some compute nodes assign an unavailable /local/user directory.
# Scope compiler scratch to this allocation on the project scratch volume.
builddir="$PWD/build/${SLURM_JOB_ID:?}"
mkdir -p "$builddir/compiler"
TMPDIR="$builddir/compiler" tools/ambient/build.sh cuda "$builddir/pearl-ground-bake" "$builddir/ambient-obj"
args=()
case "${GROUND_FINAL:-0}" in 0) ;; 1) args+=(--final);; *) echo 'GROUND_FINAL must be 0 or 1' >&2; exit 2;; esac
srun --nodes=1 --ntasks=1 --cpus-per-task=8 --gpus=1 "$builddir/pearl-ground-bake" assets/pearl.map "${GROUND_OUTPUT:-groundlight-stage3-trial.pgl}" "${args[@]}"
