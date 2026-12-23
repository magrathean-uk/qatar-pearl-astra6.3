#!/bin/bash
# LoopPair geometry scope (docs/LoopPair.md): the key 7 replay plus the additive scope negatives, under the worker
# limits (address space 2.7 GB, 240 s per binary). Linux.
set -euo pipefail
cd "$(dirname "$0")/.."
ulimit -v 2700000
timeout 240 bash tests/check-looppair.sh "$@"
