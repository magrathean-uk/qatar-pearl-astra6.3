#!/bin/bash
set -eu
export OMP_NUM_THREADS=6 OPENBLAS_NUM_THREADS=1 MKL_NUM_THREADS=1
nice -n 12 uv run --no-project --with pycolmap==4.2.1 python -u solve.py
