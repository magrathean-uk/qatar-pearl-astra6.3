#!/bin/bash
# Captured three-way standstill on the real map (docs/ThirdWait.md).
# Four builds of one probe in scratch copies of src: with and without the
# Motion.cpp hook, each against the current BrakeWatch and against the
# capture-era one (the box test that commit 4f76541 added, removed).
set -euo pipefail
cd "$(dirname "$0")/.."
hook='thirdWaitRoom(d, conn, es, b)'
grep -q "$hook" src/Motion.cpp || { echo "ThirdWait hook missing from src/Motion.cpp" >&2; exit 1; }
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-thirdwait.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
for v in fix control capture capture-control; do
  cp -R src "$out/$v"
  case $v in *control) sed -i.bak 's/ \&\& !thirdWaitRoom(d, conn, es, b)//' "$out/$v/Motion.cpp"
                       ! grep -q "$hook" "$out/$v/Motion.cpp" ;; esac
  case $v in capture*) grep -q ' || !boxMeets(k, b)) continue;' "$out/$v/BrakeWatch.inl" ||
                         { echo "BrakeWatch box test changed; update the capture control" >&2; exit 1; }
                       sed -i.bak 's/ || !boxMeets(k, b)) continue;/) continue;/' "$out/$v/BrakeWatch.inl" ;; esac
done
flags=(-std=c++20 -O2 -Wall -Wextra -Wno-unused-variable -Wno-unused-but-set-variable -fno-access-control -Itests)
"${CXX:-c++}" "${flags[@]}" -I"$out/fix" -c tests/ThirdWaitTest.cpp -o "$out/fix.o" & p1=$!
"${CXX:-c++}" "${flags[@]}" -I"$out/control" -DTHIRDWAIT_CONTROL -c tests/ThirdWaitTest.cpp -o "$out/control.o" & p2=$!
"${CXX:-c++}" "${flags[@]}" -I"$out/capture" -DTHIRDWAIT_CAPTURE -c tests/ThirdWaitTest.cpp -o "$out/capture.o" & p3=$!
"${CXX:-c++}" "${flags[@]}" -I"$out/capture-control" -DTHIRDWAIT_CAPTURE -DTHIRDWAIT_CONTROL -c tests/ThirdWaitTest.cpp -o "$out/capture-control.o" & p4=$!
wait $p1; wait $p2; wait $p3; wait $p4
rc=0
for v in capture-control capture control fix; do
  "${CXX:-c++}" "$out/$v.o" src/Map.cpp -Isrc -std=c++20 -O2 -o "$out/$v.bin"
  echo "== $v"
  "$out/$v.bin" || rc=1
done
exit $rc
