#!/bin/bash
# Use captured vehicle audio on the bridge and in the tracking shot.
set -euo pipefail
if [[ $# -lt 1 || $# -gt 2 ]]; then
  echo 'Usage: mix.sh film-directory [waterfront.wav]' >&2
  exit 2
fi
here=$(cd "$(dirname "$0")" && pwd)
dir=$(cd "$1" && pwd)
if [[ $# -eq 2 ]]; then
  bed=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
else
  c++ -std=c++26 -O2 -ffp-contract=off "$here/Waterfront.cpp" -o "$dir/Waterfront"
  bed=$dir/waterfront.wav
  "$dir/Waterfront" "$bed" >"$dir/waterfront.log"
fi
cd "$dir"
test "$(ffprobe -v error -select_streams a:0 -show_entries stream=sample_rate,duration_ts -of csv=p=0 "$bed")" = 48000,2880000
ffmpeg -nostdin -v error -y -i silent.mp4 -i "$bed" -i 02-cables.wav -i 04-cruiser.wav \
  -filter_complex \
  '[2:a]volume=5dB,afade=t=in:st=0:d=0.18,afade=t=out:st=4.64:d=0.36,adelay=6000:all=1[bridge];
   [3:a]volume=9.5dB,afade=t=in:st=0:d=0.23,afade=t=out:st=5.6:d=0.4,adelay=16000:all=1[car];
   [1:a][bridge][car]amix=inputs=3:duration=first:normalize=0,volume=3dB[out]' \
  -map 0:v:0 -map '[out]' -map_metadata -1 -c:v copy -c:a aac -b:a 256k -ar 48000 -ac 2 \
  -metadata title='The Pearl, Qatar | From dawn to dusk' -movflags +faststart island.mp4
ffprobe -v error -show_entries stream=index,codec_name,width,height,bit_rate,nb_frames,avg_frame_rate,color_space,color_range,color_transfer,duration,start_time,sample_rate,channels:format=size,duration -of json island.mp4 > island.json
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=avg_frame_rate,nb_frames -of csv=p=0 island.mp4)" = 24/1,1440
test "$(ffprobe -v error -select_streams a:0 -show_entries stream=sample_rate,channels -of csv=p=0 island.mp4)" = 48000,2
ffmpeg -nostdin -hide_banner -i island.mp4 -map 0:a:0 -af ebur128=peak=true -f null - >island-levels.log 2>&1
grep -E '^(    I:|    LRA:|    Peak:)' island-levels.log | tail -3
echo "Film saved to $dir/island.mp4"
