#!/bin/bash
# Focused Linux run for the EastWalk end section: EastWalk, ParkPetals and terrain checks, in parallel.
set -uo pipefail
cd "$(dirname "$0")/.."
ulimit -v 2700000
log=$(mktemp -d "${TMPDIR:-/tmp}/pearl-endwalk.XXXXXXXX")
for t in ${@:-eastwalk parkpetals terrain}; do
  ( s=$(date +%s); timeout 200 bash tests/check-$t.sh >"$log/$t" 2>&1; echo "rc=$? $(( $(date +%s)-s ))s" >>"$log/$t" ) &
done
wait
rc=0
for f in "$log"/*; do echo "== ${f##*/}"; tail -n 25 "$f"; grep -q '^rc=0 ' "$f" || rc=1; done
exit $rc
