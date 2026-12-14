#!/bin/bash
# Surveyed Pearl Boulevard portal truss and its neighbours: portaltruss, signs, abraj (docs/PortalTruss.md). Linux lane test.
# Each binary runs under ulimit -v 2800000 and a 225 s timeout.
set -uo pipefail
cd "$(dirname "$0")/.."
ulimit -v 2800000
rc=0
for t in portaltruss signs abraj; do
  echo "== check-$t"
  if timeout 225 bash "tests/check-$t.sh"; then echo "== check-$t ok"; else echo "== check-$t FAIL"; rc=1; fi
done
exit $rc
