#!/bin/bash
# Inner bay box: planned Cruiser vs a car still turning through the box (docs/MedinaCapacity.md).
# Focused Linux run of the four Medina box gates. Portable, no app.
set -uo pipefail
cd "$(dirname "$0")/.."
export HOSTMAN_JOBS=${HOSTMAN_JOBS:-3}
ulimit -v 2700000 || true
rc=0
for t in medinacapacity exitpair medinarelease medinabox ${EXTRA:-}; do
  echo "== check-$t"
  start=$(date +%s)
  timeout 280 bash tests/check-$t.sh; r=$?
  echo "== check-$t exit $r in $(( $(date +%s) - start )) s"
  (( r == 0 )) || rc=1
done
exit $rc
