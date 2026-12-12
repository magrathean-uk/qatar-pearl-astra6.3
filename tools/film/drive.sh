#!/bin/bash
# One real-time interval, computed at the simulator's fixed physics rate.
set -euo pipefail
if [[ $# -ne 2 ]]; then
  echo 'Usage: drive.sh "The Pearl Qatar.app" new-directory' >&2
  exit 2
fi
a=$(cd "$1" && pwd)/Contents/MacOS/Pearl
test -x "$a"
mkdir "$2"
cd "$2"
"$a" --tour --size 3840 2160 --video driver.mp4 --audio driver.wav --seconds 60 --fps 30 >driver.log 2>&1 || { tail -14 driver.log; exit 1; }
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 driver.mp4)" = 1800
test "$(ffprobe -v error -select_streams a:0 -show_entries stream=duration_ts -of csv=p=0 driver.wav)" = 2880000
ffmpeg -nostdin -loglevel error -i driver.mp4 -i driver.wav -map 0:v:0 -map 1:a:0 -map_metadata -1 \
  -c:v copy -af volume=11.5dB -c:a aac -b:a 256k -ar 48000 -ac 2 \
  -metadata title='The Pearl, Qatar | Canal drive' -metadata comment='A continuous simulator drive in Qanat Quartier' \
  -movflags +faststart drive-sound.mp4
ffprobe -v error -show_entries stream=index,codec_name,width,height,bit_rate,nb_frames,avg_frame_rate,color_space,color_range,color_transfer,duration,start_time,sample_rate,channels:format=size,duration -of json drive-sound.mp4 > drive-sound.json
ffmpeg -nostdin -hide_banner -i drive-sound.mp4 -map 0:a:0 -af ebur128=peak=true -f null - >drive-levels.log 2>&1
grep -E '^(    I:|    LRA:|    Peak:)' drive-levels.log | tail -3
echo "Film saved to $PWD/drive-sound.mp4"
