#!/bin/bash
# Both fragile negative controls together (docs/RingAccess.md, docs/PassHold.md): ring access and pass hold, in
# parallel, each capped at 180 s and 2.1 GB of address space. Linux lane; about 1 minute.
set -uo pipefail
cd "$(dirname "$0")/.."
ulimit -v 2100000
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-guardproof.XXXXXX")
trap 'rm -rf "$out"' EXIT
run() { local n=$1; shift; perl -e 'alarm shift; exec @ARGV or die "exec failed\n"' 180 bash "$@" >"$out/$n.log" 2>&1; echo $? >"$out/$n.rc"; }
run ringaccess tests/check-ringaccess.sh &
run passhold tests/check-passhold.sh &
wait
rc=0
for n in ringaccess passhold; do
  grep -v -E '^(trap|fork) ' "$out/$n.log"; r=$(cat "$out/$n.rc"); echo "== check-$n exit $r"; [ "$r" = 0 ] || rc=1
done
exit $rc
