#!/bin/bash
# Captured three-way standstill by the Floresta water bridge (docs/BridgeWait.md).
# Two builds of one probe in scratch copies of src: with and without the
# chooseClearTurn hook (bridgeWaitArcHeld). BRIDGEWAIT_HOOK=path/to/hook.patch
# applies the hook to the scratch copies only, for checking before the lead
# lands it in src/Motion.cpp. Compiles run HOSTMAN_JOBS at a time (default 1, at most 3).
set -euo pipefail
cd "$(dirname "$0")/.."
hook='bridgeWaitArcHeld(test)'
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-bridgewait.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
jobs=${HOSTMAN_JOBS:-1}; [[ $jobs =~ ^[0-9]+$ ]] && (( jobs >= 1 )) || jobs=1; (( jobs > 3 )) && jobs=3
for v in fix control; do
  mkdir -p "$out/$v"; cp -R src "$out/$v/src"
  if [ -n "${BRIDGEWAIT_HOOK:-}" ] && ! grep -q "$hook" "$out/$v/src/Motion.cpp"; then
    patch -s -p1 -d "$out/$v" --no-backup-if-mismatch < "$BRIDGEWAIT_HOOK"
  fi
  grep -q "$hook" "$out/$v/src/Motion.cpp" || { echo "BridgeWait hook missing from src/Motion.cpp (set BRIDGEWAIT_HOOK)" >&2; exit 1; }
  case $v in control) sed -i.bak 's/ || bridgeWaitArcHeld(test)) return true;/) return true;/' "$out/$v/src/Motion.cpp"
                      ! grep -q "$hook" "$out/$v/src/Motion.cpp" ;; esac
done
flags=(-std=c++20 -O2 -Wall -Wextra -Wno-unused-variable -Wno-unused-but-set-variable -Wno-unused-function -fno-access-control -Itests)
build() {
  local v=$1 defs=()
  case $v in control) defs+=(-DBRIDGEWAIT_CONTROL) ;; esac
  "${CXX:-c++}" "${flags[@]}" -I"$out/$v/src" "${defs[@]}" -c tests/BridgeWaitTest.cpp -o "$out/$v.o"
  "${CXX:-c++}" "$out/$v.o" src/Map.cpp -Isrc -std=c++20 -O2 -o "$out/$v.bin"
}
pids=()
for v in control fix; do
  build "$v" & pids+=($!)
  if (( ${#pids[@]} >= jobs )); then wait "${pids[0]}"; pids=("${pids[@]:1}"); fi
done
for p in "${pids[@]}"; do wait "$p"; done
rc=0
for v in control fix; do
  echo "== $v"
  "$out/$v.bin" || rc=1
done
exit $rc
