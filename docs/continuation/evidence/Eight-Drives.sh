#!/bin/bash
# Eight drives in The Pearl, recorded by the Mac game. Run with the path to the app and a fresh output folder.
set -euo pipefail
[[ $# == 2 ]] || { echo 'Usage: bash Eight-Drives.sh "/path/to/The-Pearl-Bahriya.app" road-film';exit 2; }
a=$(cd "$1" && pwd)/Contents/MacOS/Pearl
test -x "$a"
mkdir "$2"
cd "$2"
: > clips.txt
: > sound.txt
record() {
  local name=$1 seconds=$2
  shift 2
  echo "Recording $name"
  PEARL_OPTICS_SHUTTER=1 "$a" --size 3840 2160 --fps 30 --seconds "$seconds" "$@" --video "$name.mp4" --audio "$name.wav" >"$name.log" 2>&1 || { tail -12 "$name.log";exit 2; }
  test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$name.mp4")" = "$((seconds * 30))"
  test "$(ffprobe -v error -select_streams a:0 -show_entries stream=duration_ts -of csv=p=0 "$name.wav")" = "$((seconds * 48000))"
  if grep -Ei 'hits=[1-9]|missing|fallback|error|invalid|failed|unavailable' "$name.log"; then exit 14;fi
  grep -q 'baked meshes, matched' "$name.log"
  printf 'file %s.mp4\nduration %s\n' "$name" "$seconds" >> clips.txt
  printf '%s %s\n' "$name" "$seconds" >> sound.txt
}
record 01-K 7 --safliya --time 5 --sun -.29 .51 -.82 --vfov 52 --look 0 3
record 02-G 5 --gateway --time 1 --blue-sky --vfov 48 --sun -.697 .585 .421
record 03-G 4 --gateway --time 9 --blue-sky --camera chase --vfov 47 --sun -.697 .585 .421
record 04-T 5 --tour --time 2 --vfov 50
record 05-T 5 --tour --time 16.5 --vfov 52 --look -6 2.5
record 06-V 5 --venezia --time 16.5 --blue-sky --vfov 49.5 --sun .62 .72 .09
record 07-E 5 --eastbound --time 18 --vfov 49 --sun -.64 .414 .62 --blue-sky
record 08-F 5 --floresta --time 29 --vfov 51.5 --look 0 2.5 --sun -.61 .446 .654 --blue-sky
record 09-I 7 --causeway --time 10 --camera chase --vfov 48 --sun -.854 .25 -.294
record 10-J 4 --arrival --time 33 --night --vfov 51
record 11-J 8 --arrival --time 101 --night --vfov 51
cat >chapters.txt <<'CUES'
;FFMETADATA1
title=The Pearl, Qatar  |  Eight drives
album=Bahriya
[CHAPTER]
TIMEBASE=1/1000
START=0
END=7000
title=Al Safliya Street  /  K
[CHAPTER]
TIMEBASE=1/1000
START=7000
END=12000
title=Porto Arabia  /  G
[CHAPTER]
TIMEBASE=1/1000
START=12000
END=16000
title=Pearl Boulevard  /  G
[CHAPTER]
TIMEBASE=1/1000
START=16000
END=21000
title=Street 201  /  T
[CHAPTER]
TIMEBASE=1/1000
START=21000
END=26000
title=Qanat Quartier  /  T
[CHAPTER]
TIMEBASE=1/1000
START=26000
END=31000
title=Corso Venezia  /  V
[CHAPTER]
TIMEBASE=1/1000
START=31000
END=36000
title=Viva Bahriya  /  E
[CHAPTER]
TIMEBASE=1/1000
START=36000
END=41000
title=Floresta Gardens  /  F
[CHAPTER]
TIMEBASE=1/1000
START=41000
END=48000
title=Ras Saihan bridge  /  I
[CHAPTER]
TIMEBASE=1/1000
START=48000
END=52000
title=Marsa Arabia  /  J
[CHAPTER]
TIMEBASE=1/1000
START=52000
END=60000
title=The St Regis  /  J
CUES
# Keep the recorded engine and street sound. Match levels gently, with a short fade at each camera cut.
: > sound-gains.txt
: > stems.txt
while read -r name seconds; do
  nice -n 14 ffmpeg -nostdin -hide_banner -v info -xerror -threads 1 -i "$name.wav" -filter_threads 1 -af ebur128=peak=true -f null - 2>"$name-meter.log"
  gain=$(awk '/Summary:/{on=1}on&&$1=="I:"{l=$2}on&&$1=="Peak:"{p=$2} END{
    if(l=="" || p=="")exit 1
    v=-19-l
    if(v>13)v=13
    if(p+v> -4.5)v=-4.5-p
    printf "%.2f",v
  }' "$name-meter.log")
  echo "$name $gain" | tee -a sound-gains.txt
  enter=720
  leave=960
  if [[ $name == 01-* ]];then enter=5760;fi
  if [[ $name == 11-* ]];then leave=21600;fi
  nice -n 14 ffmpeg -v error -n -nostdin -xerror -threads 1 -i "$name.wav" -filter_threads 1 \
    -af "volume=${gain}dB,afade=t=in:ss=0:ns=$enter,afade=t=out:ss=$((48000*seconds-leave)):ns=$leave" \
    -c:a pcm_s24le -ar 48000 -ac 2 "$name-mix.wav"
  echo "file $name-mix.wav" >>stems.txt
done <sound.txt
nice -n 14 ffmpeg -v error -n -nostdin -xerror -threads 1 \
  -f concat -safe 1 -i clips.txt -f concat -safe 1 -i stems.txt -f ffmetadata -i chapters.txt \
  -map 0:v:0 -map 1:a:0 -map_metadata 2 -map_chapters 2 -c:v copy -c:a aac -b:a 256k -ar 48000 -movflags +faststart Eight-Drives-4K.mp4
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 Eight-Drives-4K.mp4)" = 1800
test "$(ffprobe -v error -select_streams a:0 -show_entries stream=duration_ts -of csv=p=0 Eight-Drives-4K.mp4)" = 2880000
ffprobe -v error -show_entries chapter=start_time,end_time:chapter_tags=title -of csv=p=0 Eight-Drives-4K.mp4 >cue-times.csv
test "$(wc -l <cue-times.csv |tr -d ' ')" = 11
du -h Eight-Drives-4K.mp4
