#!/bin/bash
# Captured three-way standstill by the Floresta water bridge (docs/BridgeWait.md).
# Three builds of one probe in scratch copies of src: fix (production, with the
# chooseClearTurn hook bridgeWaitArcHeld), control (no hook and BendRelief
# ablated with -DPEARL_BENDRELIEF_ABLATE: the old 60 s standstill) and relief
# (no hook, production BendRelief: 738 still takes the blocked turn and sticks,
# relief clears it inside 20 s under the guarded checks). BRIDGEWAIT_HOOK=path/to/hook.patch
# applies the hook to the scratch copies only, for checking before the lead
# lands it in src/Motion.cpp. Compiles run HOSTMAN_JOBS at a time (default 1, at most 3).
set -euo pipefail
cd "$(dirname "$0")/.."
hook='bridgeWaitArcHeld(test)'
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-bridgewait.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
jobs=${HOSTMAN_JOBS:-1}; [[ $jobs =~ ^[0-9]+$ ]] && (( jobs >= 1 )) || jobs=1; (( jobs > 3 )) && jobs=3
grep -q 'PEARL_BENDRELIEF_ABLATE' src/BendRelief.inl || { echo "PEARL_BENDRELIEF_ABLATE missing from src/BendRelief.inl" >&2; exit 1; }
for v in fix control relief; do
  mkdir -p "$out/$v"; cp -R src "$out/$v/src"
  if [ -n "${BRIDGEWAIT_HOOK:-}" ] && ! grep -q "$hook" "$out/$v/src/Motion.cpp"; then
    patch -s -p1 -d "$out/$v" --no-backup-if-mismatch < "$BRIDGEWAIT_HOOK"
  fi
  grep -q "$hook" "$out/$v/src/Motion.cpp" || { echo "BridgeWait hook missing from src/Motion.cpp (set BRIDGEWAIT_HOOK)" >&2; exit 1; }
  case $v in control|relief) sed -i.bak 's/ || bridgeWaitArcHeld(test)) return true;/) return true;/' "$out/$v/src/Motion.cpp"
                      ! grep -q "$hook" "$out/$v/src/Motion.cpp" ;; esac
done
flags=(-std=c++26 -O2 -Wall -Wextra -Wno-unused-variable -Wno-unused-but-set-variable -Wno-unused-function -fno-access-control -Itests)
build() {
  local v=$1 defs=()
  case $v in control) defs+=(-DBRIDGEWAIT_CONTROL -DPEARL_BENDRELIEF_ABLATE) ;;
             relief) defs+=(-DBRIDGEWAIT_CONTROL -DBRIDGEWAIT_RELIEF) ;; esac
  "${CXX:-c++}" "${flags[@]}" -I"$out/$v/src" "${defs[@]}" -c tests/BridgeWaitTest.cpp -o "$out/$v.o"
  "${CXX:-c++}" "$out/$v.o" src/Map.cpp -Isrc -std=c++26 -O2 -o "$out/$v.bin"
}
pids=()
for v in control relief fix; do
  build "$v" & pids+=($!)
  if (( ${#pids[@]} >= jobs )); then wait "${pids[0]}"; pids=("${pids[@]:1}"); fi
done
for p in "${pids[@]}"; do wait "$p"; done
rc=0
for v in control relief fix; do
  echo "== $v"
  "$out/$v.bin" || rc=1
done
exit $rc
