#!/bin/bash
# Captured three-way standstill on the real map (docs/ThirdWait.md).
# Four builds of one probe in scratch copies of src: with and without the
# Motion.cpp noRoom hook, each against the current (scoped) BrakeWatch and
# against the capture-era one (the box test that commit 4f76541 added,
# removed). The non-control builds also run the stale-episode cases.
# Compiles run HOSTMAN_JOBS at a time (default 1, at most 4).
# THIRDWAIT_HOOK=path/to/hook.patch applies the reset hook to the scratch
# copies only, for checking before the lead lands it in src/Motion.cpp.
set -euo pipefail
cd "$(dirname "$0")/.."
hook='thirdWaitRoom(d, conn, es, b)'
grep -q "$hook" src/Motion.cpp || { echo "ThirdWait hook missing from src/Motion.cpp" >&2; exit 1; }
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-thirdwait.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
jobs=${HOSTMAN_JOBS:-1}; [[ $jobs =~ ^[0-9]+$ ]] && (( jobs >= 1 )) || jobs=1; (( jobs > 4 )) && jobs=4
for v in fix control capture capture-control; do
  cp -R src "$out/$v"
  if [ -n "${THIRDWAIT_HOOK:-}" ] && ! grep -q 'thirdWaitReset()' "$out/$v/Motion.cpp"; then
    patch -s -p2 -d "$out/$v" --no-backup-if-mismatch < "$THIRDWAIT_HOOK"
  fi
  grep -q 'm->thirdWaitReset()' "$out/$v/Motion.cpp" || { echo "ThirdWait reset hook missing from Motion::reset" >&2; exit 1; }
  case $v in *control) sed -i.bak 's/ \&\& !thirdWaitRoom(d, conn, es, b)//' "$out/$v/Motion.cpp"
                       ! grep -q "$hook" "$out/$v/Motion.cpp" ;; esac
  case $v in capture*) grep -q ' || !boxMeets(k, b)) continue;' "$out/$v/BrakeWatch.inl" ||
                         { echo "BrakeWatch box test changed; update the capture control" >&2; exit 1; }
                       sed -i.bak 's/ || !boxMeets(k, b)) continue;/) continue;/' "$out/$v/BrakeWatch.inl" ;; esac
done
flags=(-std=c++26 -O2 -Wall -Wextra -Wno-unused-variable -Wno-unused-but-set-variable -fno-access-control -Itests)
build() {
  local v=$1 defs=()
  case $v in *control) defs+=(-DTHIRDWAIT_CONTROL) ;; esac
  case $v in capture*) defs+=(-DTHIRDWAIT_CAPTURE) ;; esac
  "${CXX:-c++}" "${flags[@]}" -I"$out/$v" "${defs[@]}" -c tests/ThirdWaitTest.cpp -o "$out/$v.o"
  "${CXX:-c++}" "$out/$v.o" src/Map.cpp -Isrc -std=c++26 -O2 -o "$out/$v.bin"
}
pids=()
for v in capture-control capture control fix; do
  build "$v" & pids+=($!)
  if (( ${#pids[@]} >= jobs )); then wait "${pids[0]}"; pids=("${pids[@]:1}"); fi
done
for p in "${pids[@]}"; do wait "$p"; done
rc=0
for v in capture-control capture control fix; do
  echo "== $v"
  "$out/$v.bin" || rc=1
done
exit $rc
