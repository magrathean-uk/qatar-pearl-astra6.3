#!/bin/bash -l
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=6
#SBATCH --gpus=1
#SBATCH --time=00:10:00
#SBATCH --job-name=pearl-vision
#SBATCH --output=job-%j.log
set -eo pipefail
module load cray-python/3.11.7 cuda/12.6
set -u
umask 077
cd "$SCRATCH/pearl-vision"
work=${2:-.}
export TMPDIR="$PWD/tmp" XDG_CACHE_HOME="$PWD/cache" HF_HOME="$PWD/cache/hf"
export PYTHONNOUSERSITE=1 PYTHONPATH="$PWD/da3/src" HF_HUB_OFFLINE=1
export OMP_NUM_THREADS=6 MKL_NUM_THREADS=6 OPENBLAS_NUM_THREADS=1
export TORCH_HOME="$PWD/cache/torch" CUDA_CACHE_PATH="$PWD/cache/cuda"
export PYTHONDONTWRITEBYTECODE=1
run=(srun --nodes=1 --ntasks=1 --cpus-per-task=6 --gpus=1 env/bin/python -u)
"${run[@]}" "$work/src/test_vision.py" -v
case "$1" in
    seg)
        "${run[@]}" "$work/src/segment.py" "$work/input" "$work/results" --device cuda
        "${run[@]}" "$work/src/measure.py" "$work/input" "$work/results"
        ;;
    keys|dense) "${run[@]}" "$work/src/depth.py" "$work/input" "$work/results/depth" --device cuda --mode "$1" ;;
    *) exit 2 ;;
esac
