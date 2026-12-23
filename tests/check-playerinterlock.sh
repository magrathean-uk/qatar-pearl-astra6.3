#!/bin/bash
# Two-party Cruiser and traffic stand-offs (docs/PlayerInterlock.md). Portable, no app.
# Needs src/Motion.cpp with the PlayerInterlock hooks applied (withdrawal and opening pass). Builds the probe twice in
# scratch copies of src: with the hooks and with the opening-pass hook removed (control: the captured lock must hold).
# PLAYERINTERLOCK_HOOK=path/to/hook.patch applies the opening-pass hook to the scratch copies only.
set -euo pipefail
cd "$(dirname "$0")/.."
grep -q 'PlayerInterlock.inl' src/Motion.cpp || { echo "src/Motion.cpp lacks the PlayerInterlock hook" >&2; exit 2; }
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-playerinterlock.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
pass='openingPass(o.leader)'
for v in fix control; do
  cp -R src "$out/$v"
  if [ -n "${PLAYERINTERLOCK_HOOK:-}" ] && ! grep -q "$pass" "$out/$v/Motion.cpp"; then
    patch -s -p2 -d "$out/$v" --no-backup-if-mismatch < "$PLAYERINTERLOCK_HOOK"
  fi
done
for v in fix control; do
  grep -q "$pass" "$out/$v/Motion.cpp" || { echo "opening-pass hook missing from Motion.cpp" >&2; exit 2; }
done
sed -i.bak -e '/openingPass(o.leader)/d' -e 's/ \&\& !(ap.passId == c.id \&\& passOpens(int(i)))//' "$out/control/Motion.cpp"
! grep -q 'passOpens(int(i))\|openingPass(o.leader)' "$out/control/Motion.cpp"
flags=(-std=c++23 -O1 -Wall -Wextra -Wno-subobject-linkage -fno-access-control)
build() { local v=$1 defs=(); [ "$v" = control ] && defs+=(-DPLAYERINTERLOCK_CONTROL)
  sed "s#\"../src/Motion.cpp\"#\"$out/$v/Motion.cpp\"#" tests/PlayerInterlockTest.cpp > "$out/$v-test.cpp"
  "${CXX:-c++}" "${flags[@]}" "${defs[@]}" -I"$out/$v" "$out/$v-test.cpp" src/Map.cpp -o "$out/$v.bin"; }
build fix & a=$!; build control & b=$!; wait $a; wait $b
rc=0
for v in fix control; do echo "== $v"; "$out/$v.bin" || rc=1; done
exit $rc
