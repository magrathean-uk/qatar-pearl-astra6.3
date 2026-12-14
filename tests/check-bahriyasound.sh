#!/bin/bash
# Bahriya sound: the optional eastern mix of tools/film/VeneziaSound.cpp (--bahriya, or PEARL_BAHRIYA=1 through
# score-venezia.sh). Renders from synthetic simulator clips and checks names, format, loudness, peak, head and tail,
# cuts, picture sync of the four driving clips, determinism, that static capture audio is ignored and that the mix is
# its own rather than the default film's. BAHRIYA_OUT=dir keeps the outputs.
set -eu
cd "$(dirname "$0")/.."
if [ -n "${BAHRIYA_OUT:-}" ]; then out=$BAHRIYA_OUT; mkdir -p "$out"; keep=1
else out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-bahriya.XXXXXX"); keep=0; fi
cleanup() { [ "$keep" = 1 ] || rm -rf "$out"; }
trap cleanup EXIT
fail() { echo "FAIL: $*"; exit 1; }
"${CXX:-c++}" -std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Werror tools/film/VeneziaSound.cpp -o "$out/venezia-sound"
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Werror tests/VeneziaSoundTest.cpp -o "$out/venezia-test"
rm -rf "$out/f30" "$out/junk" "$out/stems"; mkdir -p "$out/f30" "$out/junk" "$out/stems"
"$out/venezia-test" fixtures "$out/f30" 30
"$out/venezia-test" fixtures "$out/junk" 30 --junk

PEARL_BAHRIYA=1 CLEAN_DEV_BUILDS="$out" bash tools/film/score-venezia.sh "$out/f30" 30 > "$out/score.txt"
cat "$out/score.txt"
w=$out/f30/bahriya.wav r=$out/f30/bahriya-report.txt
[ -f "$w" ] && [ -f "$r" ] || fail "bahriya outputs"
[ ! -e "$out/f30/venezia.wav" ] || fail "bahriya mode wrote the default film sound"
[ "$(ls "$out/f30" | wc -l | tr -d ' ')" = 6 ] || fail "extra files: $(ls "$out/f30")"
[ "$(wc -c < "$w" | tr -d ' ')" = $((44 + 2880000 * 4)) ] || fail "size"
hdr=$(od -An -tu1 -j20 -N16 "$w" | tr -s ' ' | sed 's/^ //;s/ $//')
[ "$hdr" = "1 0 2 0 128 187 0 0 0 238 2 0 4 0 16 0" ] || fail "header $hdr"
cat "$r"
grep -q 'mode=bahriya' "$r" || fail "mode line"
awk '
  { for (i = 1; i <= NF; i++) { split($i, kv, "="); v[kv[1]] = kv[2] } }
  /^head_zero_samples=/ { split($2, ls, "="); last = ls[2] " " $3 }
  /^shot /{ for (i = 3; i <= NF; i++) if ($i ~ /^lufs=/) { split($i, a, "="); if (a[2] < -27 || a[2] > -14) bad("shot " $2 " " a[2]) } }
  /^cut /{ split($4, b, "="); split($5, c, "="); if (b[2] < -32 || c[2] < -32) bad("hole at cut " $2) }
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
  }' "$r"
for o in 624000 1008000 1296000 1728000; do grep -q "offset=$o\$" "$r" || fail "clip offset $o"; done
for l in fountain sedan fountains jet tiles breeze; do grep -q " $l=" "$r" || fail "scene layer $l"; done
! grep -Eq ' (market|activity|street|arcs)=' "$r" || fail "Venezia market, cafe or arcade layer in the Bahriya mix"

"$out/venezia-sound" "$out/f30" "$out/again.wav" --fps 30 --bahriya --stems "$out/stems" > /dev/null
cmp "$w" "$out/again.wav" || fail "not deterministic"
[ -f "$out/stems/bahriya-vehicles.wav" ] && [ -f "$out/stems/bahriya-ambience.wav" ] || fail "stem names"
"$out/venezia-test" probe "$out/stems/bahriya-vehicles.wav" || fail "driving clips out of sync"
"$out/venezia-sound" "$out/junk" "$out/junk.wav" --bahriya > /dev/null
cmp "$w" "$out/junk.wav" || fail "static capture audio leaked into the mix"
"$out/venezia-sound" "$out/f30" "$out/default.wav" > "$out/default.txt"
! cmp -s "$w" "$out/default.wav" || fail "bahriya mix equals the default film sound"
! grep -q 'mode=' "$out/default.txt" || fail "default report changed"
echo 'Bahriya sound checks passed'
