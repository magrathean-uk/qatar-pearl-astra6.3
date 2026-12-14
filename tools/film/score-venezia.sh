#!/bin/bash
# Venezia film sound: build tools/film/VeneziaSound.cpp and write SHOTS/venezia.wav (60 s, 48 kHz, 16-bit stereo,
# exactly 2,880,000 frames) and SHOTS/venezia-report.txt. Reads only {slip,pass,nobili,disc}-<fps>.wav from SHOTS;
# the static shots' capture audio is ignored. The film itself is not touched.
# PEARL_BAHRIYA=1 renders the separate eastern Bahriya mix instead, to SHOTS/bahriya.wav and SHOTS/bahriya-report.txt.
# Usage: bash tools/film/score-venezia.sh /absolute/path/to/shots [fps, default 30]
set -euo pipefail
if [[ $# -lt 1 || $# -gt 2 ]]; then
  echo 'Usage: score-venezia.sh SHOTS_DIR [fps]' >&2
  exit 2
fi
fps=${2:-30}
[[ $fps =~ ^[0-9]+$ ]] || { echo "score-venezia: fps must be a whole number, got $fps" >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd)
name=venezia mode=()
[[ ${PEARL_BAHRIYA:-0} == 1 ]] && { name=bahriya; mode=(--bahriya); }
shots=$(cd "$1" && pwd)
work=$(mktemp -d "${CLEAN_DEV_BUILDS:-${TMPDIR:-/tmp}}/pearl-venezia.XXXXXX")
trap 'rm -rf "$work"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -ffp-contract=off "$here/VeneziaSound.cpp" -o "$work/venezia-sound"
"$work/venezia-sound" "$shots" "$work/$name.wav" --fps "$fps" ${mode[@]+"${mode[@]}"} ${VENEZIA_STEMS:+--stems "$VENEZIA_STEMS"} > "$work/report.txt"
size=$(wc -c < "$work/$name.wav" | tr -d ' ')
[[ $size == $((44 + 2880000 * 4)) ]] || { echo "score-venezia: unexpected size $size" >&2; exit 1; }
if command -v ffmpeg > /dev/null; then
  ffmpeg -nostdin -hide_banner -threads 1 -i "$work/$name.wav" -af ebur128=peak=true -f null - > "$work/ebur128.log" 2>&1
  { echo "ffmpeg_ebur128:"; grep -E '^ +(I|LRA|Peak):' "$work/ebur128.log"; } >> "$work/report.txt"
fi
mv "$work/$name.wav" "$shots/$name.wav"
cp "$work/report.txt" "$shots/$name-report.txt"
grep -E '^(integrated_lufs|peak_dbfs|max_momentary_step_db)=' "$work/report.txt"
echo "Sound saved to $shots/$name.wav"
