#!/bin/bash
# One private upload, one GH200 allocation and one result archive over the same SSH connection.
set -euo pipefail
umask 077
src="$(cd "$(dirname "$0")" && pwd)"
if (( $# < 3 || $# > 4 )); then
    echo "Usage: bash run-airr.sh ASSET_ROOT seg|keys|dense NEW_OUTPUT_DIR [RENDER_SUBDIR]" >&2
    exit 2
fi
case "$2" in seg|keys|dense) ;; *) exit 2 ;; esac
mkdir -p "$3"
if [[ -n "$(ls -A "$3")" ]]; then
    echo "Choose an empty output directory to avoid mixing survey runs." >&2
    exit 2
fi
# Do not fetch the input photographs, source tree, environment or weights.
# The single-quoted body must expand its variables only on the AIRR login host.
# shellcheck disable=SC2016
python3 -B "$src/frames.py" "$1" "$2" --renders "${4:-builds/preview3/survey}" --bundle |
    airr-connect connect "bash -lc 'mode=$2; "'set -eo pipefail
    module load cray-python/3.11.7 cuda/12.6 >&2
    umask 077
    cd "$SCRATCH/pearl-vision"
    work=$(mktemp -d "$PWD/run-XXXXXXXX")
    # The folder holds copies of the survey stills, so it goes once the results are sent. A failed run keeps it.
    kept() { if (( $? )); then echo "Failed. The stills and logs of this run are still in $work" >&2; fi; }
    trap kept EXIT
    echo "Staging $work" >&2
    tar -xf - -C "$work"
    if [[ "$mode" == seg || ! -s packages.txt ]]; then bash "$work/src/prepare.sh" seg >&2; fi
    if [[ "$mode" != seg ]]; then bash "$work/src/prepare.sh" da3 >&2; fi
    if ! sbatch --wait --output="$work/slurm.log" "$work/src/airr.sh" "$mode" "$work" >&2; then
        tail -60 "$work/slurm.log" >&2
        exit 1
    fi
    tail -12 "$work/slurm.log" >&2
    cp packages.txt "$work/results/"
    tar -cf - -C "$work/results" .
    rm -rf "$work"'"'" |
    tar -xf - -C "$3"
