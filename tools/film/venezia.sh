#!/bin/bash
# Recreate the one-minute Corso Venezia film with the simulator's own recorder.
set -euo pipefail
if [[ $# -lt 2 || $# -gt 3 ]]; then
  echo 'Usage: venezia.sh "The Pearl Qatar.app" new-directory [4k|hd]' >&2
  exit 2
fi
here=$(cd "$(dirname "$0")" && pwd)
a=$(cd "$1" && pwd)/Contents/MacOS/Pearl
test -x "$a"
case ${3:-4k} in
  4k) width=3840; height=2160 ;;
  hd) width=1920; height=1080 ;;
  *) echo 'Resolution must be 4k or hd' >&2; exit 2 ;;
esac
mkdir "$2"
cd "$2"
: >clips.txt

shot() {
  local name="$1-30" seconds=$2
  shift 2
  echo "Rendering $name"
  PEARL_OPTICS_SHUTTER=1 "$a" --size "$width" "$height" --fps 30 --seconds "$seconds" "$@" \
    --video "$name.mp4" --audio "$name.wav" >"$name.log" 2>&1 || { tail -14 "$name.log"; exit 1; }
  test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$name.mp4")" = "$((seconds * 30))"
  test "$(ffprobe -v error -select_streams a:0 -show_entries stream=duration_ts -of csv=p=0 "$name.wav")" = "$((seconds * 48000))"
  echo "file $name.mp4" >>clips.txt
}

cat > bay.txt <<'TRACK'
0 -1216 10.1 -201 -1194 4.7 -167 35
2.2 -1207 11.8 -204 -1190 5 -167 36
4.5 -1199 14 -207 -1189 5.4 -166 37
7 -1189 17.5 -209 -1187 6.5 -166 38
TRACK
shot bay 7 --track bay.txt --time 0 --sun 0.15527 0.12187 0.98033

cat > watch.txt <<'TRACK'
0 -1333 1.36 -127 -1317.5 6.02 -154 36
2 -1325.5 1.52 -127.2 -1317.5 6.24 -154 37
4 -1317.5 1.93 -128 -1317.5 6.44 -154 38
6 -1309.6 2.41 -129.5 -1317.5 6.53 -154 38
TRACK
shot watch 6 --track watch.txt --time 0 --sun 0.95647 0.19081 0.22082

shot slip 8 --gateway --vfov 49 --sun -.697 .585 .421 --blue-sky --time 18

cat > pass.txt <<'TRACK'
0 -642.105 1.715 -698.95 -638.635 1.355 -739.8 23
3 -641.73 1.52 -688 -638.62 1.37 -718.5 26
5 -641.48 1.39 -680.7 -638.61 1.38 -704.3 28
7 -641.38 1.34 -674.1 -638.83 1.63 -692 30
9 -641.38 1.23 -670.6 -639.29 1.56 -679.55 34
TRACK
shot pass 6 --track pass.txt --time 3 --venezia --show-car --sun -0.45261 0.35837 0.81653

shot nobili 9 --venezia --vfov 49.5 --sun .62 .72 .09 --blue-sky --time 9.8

cat > disc.txt <<'TRACK'
0 -636 9.8 -612 -638 2.3 -590 37
21 -636.25 7.6 -618 -638 2.1 -595 36
23 -636 9.8 -612 -638 2.3 -590 37
25 -635.75 12 -606 -638 2.5 -585 38
27 -635.5 13 -599 -640 2.2 -578 40
29 -634 15 -593 -643 2 -574 42
TRACK
shot disc 6 --track disc.txt --time 23 --venezia --show-car --sun .81 .44 -.29 --blue-sky

cat > aft.txt <<'TRACK'
0 -853 3.2 153 -876 3.6 116 36
2.4 -849 2.75 143 -876 4.7 114 38
5.3 -844 2.45 130 -875 5.6 111 39
8 -839 2.01 119 -877 7.5 107 41
TRACK
shot aft 6 --track aft.txt --time 0 --sun -0.91007 0.08716 -0.40519

cat > runnel.txt <<'TRACK'
0 136.78 1 104.6 137.5 0.93 97.37 35
2 137.87 1.16 101.62 138.14 1.45 94.71 34
4 138.81 1.31 98.34 138.46 1.64 91.87 34
6 139.62 1.67 95.33 138.91 1.81 89.05 35
8 140.45 2.17 92.45 139.22 1.84 87.13 37
TRACK
shot runnel 6 --track runnel.txt --time 0 --sun 0.18342 0.27564 0.9436

cat > alhambra.txt <<'TRACK'
0 145.25 1.38 78.53 148.43 1.81 73.73 46
1.5 144 1.55 79.41 147.5 1.76 73.12 41
2.95 142.44 1.68 79.86 146.15 1.8 71.9 39
4.6 140.33 1.84 79.89 143.7 1.97 70.4 37
6.1 138.29 1.99 79.03 141.7 2.07 69.66 35.7
7.5 136.49 2.11 77.99 140.82 2.1 69.14 34
9.1 134.69 2.35 76.44 140.21 2.06 68.78 33
TRACK
shot alhambra 6 --track alhambra.txt --time 1.5 --sun -.762 .475 .443

bash "$here/score-venezia.sh" "$PWD" 30
ffmpeg -nostdin -v error -f concat -safe 1 -i clips.txt -i venezia.wav \
  -map 0:v:0 -map 1:a:0 -map_metadata -1 -c:v copy -c:a aac -b:a 256k -ar 48000 -ac 2 \
  -metadata title='The Pearl, Qatar | Corso Venezia' \
  -metadata comment='Recorded in the native C++ and Metal driving simulator. Original stereo sound.' \
  -movflags +faststart venezia.mp4
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 venezia.mp4)" = 1800
test "$(ffprobe -v error -select_streams a:0 -show_entries stream=duration_ts -of csv=p=0 venezia.mp4)" = 2880000
ffprobe -v error -show_entries stream=index,codec_name,width,height,bit_rate,nb_frames,avg_frame_rate,duration,start_time -of compact venezia.mp4
echo "Film saved to $PWD/venezia.mp4"
