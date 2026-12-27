#!/bin/bash
# Venezia sound: build with warnings as errors, render from synthetic simulator clips (no assets), and check format,
# loudness, peak, head and tail silence, cut smoothness, picture sync of every driving clip, determinism, that the
# static shots' capture audio is ignored, other frame-rate suffixes, and refusal of missing or wrong clips.
# --adjacent also checks the Bahriya mix, which shares the generator.
# VENEZIA_OUT=dir keeps the outputs; otherwise a temporary directory is used.
set -eu
cd "$(dirname "$0")/.."
if (( $# > 1 )) || [[ $# == 1 && $1 != --adjacent ]]; then exit 2; fi
if [ -n "${VENEZIA_OUT:-}" ]; then out=$VENEZIA_OUT; mkdir -p "$out"; keep=1
else out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-venezia.XXXXXX"); keep=0; fi
cleanup() { [ "$keep" = 1 ] || rm -rf "$out"; }
trap cleanup EXIT
fail() { echo "FAIL: $*"; exit 1; }
"${CXX:-c++}" -std=c++26 -O2 -ffp-contract=off -Wall -Wextra -Werror tools/film/VeneziaSound.cpp -o "$out/venezia-sound"
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Werror tests/VeneziaSoundTest.cpp -o "$out/venezia-test"
rm -rf "$out/f30" "$out/f30junk" "$out/f24" "$out/miss" "$out/rate" "$out/stems"
mkdir -p "$out/f30" "$out/f30junk" "$out/f24" "$out/miss" "$out/rate" "$out/stems"
"$out/venezia-test" fixtures "$out/f30" 30
"$out/venezia-test" fixtures "$out/f30junk" 30 --junk
"$out/venezia-test" fixtures "$out/f24" 24
"$out/venezia-test" fixtures "$out/miss" 30 --skip nobili
"$out/venezia-test" fixtures "$out/rate" 30 --rate 44100

# Production entry point, as the lead runs it.
CLEAN_DEV_BUILDS="$out" bash tools/film/score-venezia.sh "$out/f30" > "$out/score.txt"
cat "$out/score.txt"
[ -f "$out/f30/venezia.wav" ] && [ -f "$out/f30/venezia-report.txt" ] || fail "score-venezia outputs"
[ "$(ls "$out/f30" | wc -l | tr -d ' ')" = 6 ] || fail "score-venezia left extra files: $(ls "$out/f30")"
w=$out/f30/venezia.wav
[ "$(wc -c < "$w" | tr -d ' ')" = $((44 + 2880000 * 4)) ] || fail "size"
hdr=$(od -An -tu1 -j20 -N16 "$w" | tr -s ' ' | sed 's/^ //;s/ $//')
[ "$hdr" = "1 0 2 0 128 187 0 0 0 238 2 0 4 0 16 0" ] || fail "header $hdr"
[ "$(od -An -tu4 -j40 -N4 "$w" | tr -d ' ')" = 11520000 ] || fail "data size"
cat "$out/f30/venezia-report.txt"
awk '
  { for (i = 1; i <= NF; i++) { split($i, kv, "="); v[kv[1]] = kv[2] } }
  /^head_zero_samples=/ { split($2, ls, "="); last = ls[2] " " $3 }
  function bad(m) { print "FAIL: " m; fail = 1 }
  END {
    if (v["samples"] != 2880000) bad("samples")
    if (v["integrated_lufs"] < -20 || v["integrated_lufs"] > -18) bad("integrated loudness " v["integrated_lufs"])
    if (v["peak_dbfs"] > -2.5) bad("peak " v["peak_dbfs"])
    if (v["limited_samples"] > 200) bad("ceiling engaged on " v["limited_samples"] " samples")
    if (v["max_momentary_step_db"] > 6) bad("momentary step " v["max_momentary_step_db"])
    if (v["head_zero_samples"] < 4800) bad("head silence " v["head_zero_samples"])
    if (last != "0.000000000 0.000000000") bad("tail not silent: " last)
    if (v["correlation"] < 0.2 || v["correlation"] > 0.97) bad("L/R correlation " v["correlation"])
    d = v["rms_left_db"] - v["rms_right_db"]; if (d < -2 || d > 2) bad("L/R balance " d)
    exit fail
  }' "$out/f30/venezia-report.txt"
grep -q 'offset=624000' "$out/f30/venezia-report.txt" || fail "slip offset"
grep -q 'offset=1728000' "$out/f30/venezia-report.txt" || fail "disc offset"

# Every shot audible, none hot; each cut has no hole.
awk '/^shot /{ for (i = 3; i <= NF; i++) if ($i ~ /^lufs=/) { split($i, a, "="); if (a[2] < -27 || a[2] > -14) { print "FAIL: shot " $2 " " a[2]; f = 1 } } } /^cut /{ split($4, b, "="); split($5, c, "="); if (b[2] < -32 || c[2] < -32) { print "FAIL: hole at cut " $2; f = 1 } } END { exit f }' "$out/f30/venezia-report.txt"

# Picture sync and determinism, straight from the generator.
"$out/venezia-sound" "$out/f30" "$out/again.wav" --stems "$out/stems" > "$out/again.txt"
cmp "$w" "$out/again.wav" || fail "render is not deterministic"
"$out/venezia-test" probe "$out/stems/venezia-vehicles.wav" || fail "driving clips out of sync"
"$out/venezia-sound" "$out/f30junk" "$out/junk.wav" > /dev/null
cmp "$w" "$out/junk.wav" || fail "static shots' capture audio leaked into the mix"

# Other frame rates use their own suffix with the same durations.
"$out/venezia-sound" "$out/f24" "$out/f24.wav" --fps 24 > "$out/f24.txt" || fail "24 fps set"
grep -q 'slip-24.wav' "$out/f24.txt" || fail "24 fps suffix"
if "$out/venezia-sound" "$out/f24" "$out/x.wav" --fps 30 > /dev/null 2> "$out/err.txt"; then fail "accepted a missing 30 fps set"; fi
if "$out/venezia-sound" "$out/miss" "$out/x.wav" > /dev/null 2> "$out/err.txt"; then fail "accepted a missing clip"; fi
grep -q 'nobili-30.wav: missing' "$out/err.txt" || fail "missing clip message"
if "$out/venezia-sound" "$out/rate" "$out/x.wav" > /dev/null 2> "$out/err.txt"; then fail "accepted 44.1 kHz"; fi
grep -q '48000 Hz' "$out/err.txt" || fail "rate message"
echo 'Venezia sound checks passed'
[[ ${1:-} == --adjacent ]] || exit 0
bash tests/check-bahriyasound.sh
