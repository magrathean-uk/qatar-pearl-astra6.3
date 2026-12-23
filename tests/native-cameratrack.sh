#!/bin/bash
# Mac only: film camera tracks and sun selection through the real App.mm with a
# logging stub world and renderer (no city build). Outputs in CLEAN_DEV_BUILDS.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out="$CLEAN_DEV_BUILDS/pearl-cameratrack-native"
mkdir -p "$out"
bin="$out/Pearl-cameratrack-check"
xcrun clang++ -std=c++23 -O1 -fobjc-arc -Wall -Wextra -I"$root/src" "$root/tests/native-cameratrack.mm" "$root/src/Motion.cpp" \
  -framework Cocoa -framework Metal -framework MetalKit -framework QuartzCore -framework ImageIO \
  -framework CoreGraphics -framework AVFoundation -framework CoreVideo -framework CoreMedia \
  -framework GameController -o "$bin"
cd "$out"
rm -f ./*.png ./*.mp4 ./*.log
fail() { printf 'FAIL %s\n' "$*" >&2; exit 1; }
# Dolly east at 10 m/s, looking north, 40 degree lens.
printf '# dolly\n0 0 2 10 0 2 0 40\n\n2 20 2 10 20 2 0 40 # end\n' > dolly.txt
xs() { grep '^mock film draw' "$1" | sed 's/.* x=\([^ ]*\) .*/\1/' | uniq | tr '\n' ' '; }

"$bin" --size 64 36 --video v.mp4 --seconds 1 --fps 10 --time .5 --track dolly.txt > video.log 2>&1
[ "$(xs video.log)" = "5.0000 6.0000 7.0000 8.0000 9.0000 10.0000 11.0000 12.0000 13.0000 14.0000 " ] || fail "video frame times: $(xs video.log)"
[ "$(grep -c '^mock reset' video.log)" -eq 1 ] || fail 'video resets history more than once'
if grep '^mock film draw' video.log | grep -qv 'yaw=0.0000 pitch=0.0000 roll=0.0000 fov=0.6981'; then fail 'video lens'; fi
if grep -q 'cockpit=1\|hidden=0' video.log; then fail 'video shows player or cockpit'; fi
grep -q '^mock streetlife x=14.0000 z=10.0000' video.log || fail 'street life culls from the track'
grep -q '^track time=0.5000' video.log || fail 'video track time'

"$bin" --size 64 36 --shot s.png --time 1.5 --track dolly.txt --sun 2 1 0 --pose 3 4 90 --demo --show-car > shot.log 2>&1
[ "$(xs shot.log)" = "15.0000 " ] || fail "shot: $(xs shot.log)"
grep -q 'sun=0.8944,0.4472,0.0000' shot.log || fail 'shot sun'
grep -q 'hidden=0 cockpit=0' shot.log || fail 'shot --show-car'
if grep -q 'hidden=1\|cockpit=1' shot.log; then fail 'shot vehicles'; fi
[ -s s.png ] || fail 'shot png'

"$bin" --size 64 36 --shot late.png --time 9 --track dolly.txt > late.log 2>&1
[ "$(xs late.log)" = "20.0000 " ] || fail 'clamp after the shot'

cat > shots.txt <<EOF
$out/m0.png --time 0
$out/m1.png --time 1 --sun 0 1 0 # overhead
$out/m2.png --time 5 --demo
EOF
"$bin" --size 64 36 --shots shots.txt --track dolly.txt --show-car > shots.log 2>&1
[ "$(xs shots.log)" = "0.0000 10.0000 20.0000 " ] || fail "manifest: $(xs shots.log)"
[ "$(grep -c 'sun=0.0000,1.0000,0.0000' shots.log)" -eq 3 ] || fail 'per-shot sun'
[ "$(grep -c 'sun=0.8780,0.4130,-0.2190' shots.log)" -eq 6 ] || fail 'default sun elsewhere'
if grep -q 'hidden=1\|cockpit=1' shots.log; then fail 'manifest vehicles'; fi
[ -s m0.png ] && [ -s m1.png ] && [ -s m2.png ] || fail 'manifest pngs'

"$bin" --size 64 36 --benchmark 3 --tour --track dolly.txt > bench.log 2>&1
[ "$(xs bench.log)" = "0.0000 0.3333 0.6667 " ] || fail "benchmark: $(xs bench.log)"

# Existing views are unchanged without a track.
"$bin" --size 64 36 --shot plain.png > plain.log 2>&1
grep -q 'hidden=0 cockpit=1' plain.log || fail 'cockpit view'
grep -q 'sun=0.8780,0.4130,-0.2190' plain.log || fail 'default sun'
"$bin" --size 64 36 --shot eye.png --eye 1 2 3 45 -10 > eye.log 2>&1
grep -q 'hidden=1 cockpit=0' eye.log || fail 'free eye'
if grep -q '^track time' plain.log eye.log; then fail 'track log without a track'; fi

# Rejections exit 2 before anything renders.
printf '0 0 2 10 0 2 0 40\n' > short.txt
printf '0 0 2 10 0 2 0 40\n1 0 2 10 0 2 0 40 extra\n' > junk.txt
printf '%s\n' "$out/x.png --track dolly.txt" > badshots.txt
printf '%s\n' "$out/x.png --eye 1 2 3 0 0" > eyeshots.txt
reject() {
  local log=$1; shift
  set +e; "$bin" --size 64 36 "$@" > "$log" 2>&1; local status=$?; set -e
  [ "$status" -eq 2 ] || fail "expected exit 2 for $*: $status"
  if grep -q '^mock film draw' "$log"; then fail "rendered despite $*"; fi
  return 0
}
reject r1.log --shot x.png --track missing.txt
grep -q 'cannot open track' r1.log || fail 'missing track message'
reject r2.log --shot x.png --track short.txt
grep -q 'at least two keys' r2.log || fail 'short track message'
reject r3.log --shot x.png --track junk.txt
grep -q 'invalid track line 2' r3.log || fail 'junk track message'
reject r4.log --track dolly.txt
reject r5.log --shot x.png --track dolly.txt --eye 1 2 3 0 0
reject r6.log --shot x.png --track dolly.txt --vfov 30
reject r7.log --shot x.png --track dolly.txt --camera chase
reject r8.log --shots badshots.txt
reject r9.log --shots eyeshots.txt --track dolly.txt
grep -q 'invalid manifest line 1' r9.log || fail 'manifest lens message'
reject r10.log --shot x.png --sun 1 -0.1 0
reject r11.log --shot x.png --sun 0 0 0
[ ! -e x.png ] || fail 'rejected run wrote output'

"$bin" --sun-cycle > cycle.log 2>&1 || { cat cycle.log >&2; fail 'L cycle'; }
"$bin" --sun-cycle-override > cycle-override.log 2>&1 || { cat cycle-override.log >&2; fail 'L cycle with --sun'; }
printf '%s\n' 'Native camera track and sun checks passed'
