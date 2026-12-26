#!/bin/bash
# Waterfront sound bed: build, render twice, check format, determinism, loudness, peaks, stereo and smoothness.
# WATERFRONT_OUT=dir keeps soundtrack.wav, stems and report.txt there; otherwise a temporary directory is used.
set -eu
cd "$(dirname "$0")/.."
if [ -n "${WATERFRONT_OUT:-}" ]; then out=$WATERFRONT_OUT; mkdir -p "$out"; keep=1
else out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-waterfront.XXXXXX"); keep=0; fi
cleanup() { [ "$keep" = 1 ] || rm -rf "$out"; }
trap cleanup EXIT
"${CXX:-c++}" -std=c++26 -O2 -ffp-contract=off -Wall -Wextra -Werror tools/film/Waterfront.cpp -o "$out/pearl-waterfront"
mkdir -p "$out/stems"
"$out/pearl-waterfront" "$out/soundtrack.wav" --stems "$out/stems" > "$out/report.txt"
"$out/pearl-waterfront" "$out/again.wav" > "$out/again.txt"
cat "$out/report.txt"
cmp "$out/soundtrack.wav" "$out/again.wav" || { echo 'FAIL: render is not deterministic'; exit 1; }
rm -f "$out/again.wav" "$out/again.txt"
size=$(wc -c < "$out/soundtrack.wav" | tr -d ' ')
[ "$size" = $((44 + 2880000 * 2 * 3)) ] || { echo "FAIL: size $size"; exit 1; }
hdr=$(od -An -tu1 -j20 -N16 "$out/soundtrack.wav" | tr -s ' ' | sed 's/^ //')
[ "$hdr" = "1 0 2 0 128 187 0 0 0 101 4 0 6 0 24 0" ] || { echo "FAIL: header $hdr"; exit 1; }
for s in air water life town; do
  [ "$(wc -c < "$out/stems/waterfront-$s.wav" | tr -d ' ')" = "$size" ] || { echo "FAIL: stem $s"; exit 1; }
done
awk '
  { for (i = 1; i <= NF; i++) { split($i, kv, "="); v[kv[1]] = kv[2] } }
  /^shot2 / { s2 = substr($3, 6) + 0 } /^shot4 / { s4 = substr($3, 6) + 0 }
  function bad(m) { print "FAIL: " m; fail = 1 }
  END {
    if (v["samples"] != 2880000) bad("samples")
    if (v["integrated_lufs"] < -24.5 || v["integrated_lufs"] > -23.5) bad("integrated loudness " v["integrated_lufs"])
    if (v["peak_dbfs"] > -3) bad("peak " v["peak_dbfs"])
    if (v["limited_samples"] > 0) bad("ceiling engaged")
    if (v["correlation"] < 0.1 || v["correlation"] > 0.8) bad("L/R correlation " v["correlation"])
    d = v["rms_left_db"] - v["rms_right_db"]; if (d < -1.5 || d > 1.5) bad("L/R balance " d)
    if (v["max_momentary_step_db"] > 6) bad("momentary step " v["max_momentary_step_db"])
    split(v["hf_tone_frames_over_20db"], tf, "/"); if (tf[1] > 10) bad("high tonal frames " tf[1])
    if (v["last_sample"] != "0.000000000") bad("fade end")
    if (s2 > v["integrated_lufs"] - 2.5 || s4 > v["integrated_lufs"] - 2.5) bad("engine shots not quieter: " s2 " " s4)
    exit fail
  }' "$out/report.txt"
echo 'Waterfront sound bed checks passed'
