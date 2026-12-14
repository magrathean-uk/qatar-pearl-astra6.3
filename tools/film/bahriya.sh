#!/bin/bash
# Recreate the one-minute Viva Bahriya film with the simulator's own recorder.
set -euo pipefail
if [[ $# -lt 2 || $# -gt 3 ]]; then
  echo 'Usage: bahriya.sh "The Pearl Qatar.app" new-directory [4k|hd]' >&2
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
0 739.9 1.46 -227.5 733.64 1.66 -222.66 36
1.7 739.2 1.83 -227.62 733.52 1.57 -222.5 37
3.5 738.18 2.8 -227.37 731.52 1.57 -220.21 40
5.2 736.92 4.15 -226.66 728.5 1.77 -216 42
7 735.36 5.7 -225.4 724.28 2.07 -211.41 45
TRACK
# Filenames carry the mixer cue names shared by the two street films.
shot bay 7 --track bay.txt --sun .922 .147 .359 --time 0

cat > watch.txt <<'TRACK'
0 -1345 1.79 -161.5 -1317.5 7.44 -154 40.3
1.5 -1343.725 2.096 -158.375 -1317.5 7.575 -154 40.55
3 -1342.45 2.515 -155.25 -1317.5 7.71 -154 40.8
4.5 -1341.175 3.046 -152.125 -1317.5 7.845 -154 41.05
6 -1339.9 3.69 -149 -1317.5 7.98 -154 41.3
TRACK
shot watch 6 --track watch.txt --time 0 --pose -1352 -160 87 --sun .973 .167 .170

shot slip 8 --eastbound --vfov 45 --time 6 --sun -.640 .414 .620 --blue-sky

cat > pass.txt <<'TRACK'
0 126 1.92 -122 99 1.45 -126 25
15.6 215.11 1.59 -110.5 186.22 1.45 -116.2 25
17 221.54 1.55 -109.33 197.91 1.44 -113.52 25
18.5 231.12 1.49 -107.44 211.57 1.38 -111 27.1
20 244.84 1.44 -106.34 229.19 1.32 -108.63 29.2
21.5 259.88 1.38 -105.88 248.27 1.25 -107.28 31.8
23 275.03 1.33 -105.38 267.45 1.17 -106.56 35
24.2 287.29 1.31 -104.96 282.12 1.1 -106.31 37
TRACK
shot pass 6 --track pass.txt --eastbound --show-car --time 17 --sun .466 .469 .751 --blue-sky

shot nobili 9 --eastbound --vfov 46 --time 34 --sun -.640 .414 .620 --blue-sky

cat > disc.txt <<'TRACK'
0 56 7 -147 82 0 -143 39
46.8 631.57 10.84 -195.15 656 -1.3 -198.08 43.4
48 650.1 11.6 -197.6 674 -2.19 -200.24 44.6
49 661.6 12.3 -198.7 684.9 -2.04 -201.02 45.6
50 670.7 13.17 -199.86 694.19 -1.73 -200.56 46.6
51 677.15 14.15 -200.97 700.65 -1.67 -198.54 47.6
52 681.72 15.32 -201.87 705.19 -1.28 -196.45 49.6
53 685.1 16.46 -202.65 708.39 -0.65 -194.83 50.6
54 687.7 17.22 -203.13 710.21 0.34 -192.71 50.6
55.3 691.18 17.95 -203.17 712.51 0.77 -189.71 50.6
TRACK
shot disc 6 --track disc.txt --eastbound --show-car --time 48 --sun -.640 .414 .620 --blue-sky

cat > aft.txt <<'TRACK'
0 -819 2.7 193 -850 4 184 33
2 -820.6 2.5 186 -854 4.15 176 33
4 -822.1 2.22 178.5 -859 4.3 168 33
6 -823.5 1.91 171 -863 4.45 160 33
TRACK
shot aft 6 --track aft.txt --time 0 --sun -.915 .192 -.158

cat > runnel.txt <<'TRACK'
0 721.9 1.04 -198.6 726.31 1.08 -200.11 33
2 722.35 1.16 -197.9 726.31 1.06 -200.11 32
4 723.2 1.3 -197.08 726.31 1.04 -200.11 31
6 724.45 1.44 -196.39 726.31 1.02 -200.11 32
TRACK
shot runnel 6 --track runnel.txt --sun .622 .192 .759 --time 0

cat > alhambra.txt <<'TRACK'
0 661 7 -198 791 45 -77 42
1 670 10.3 -203 792 45 -77 42
3 683 13.4 -208 795 43 -77 42
5 696 18 -212 798 42 -77 43
7 709 26 -215 801 41 -77 44.2
9 720 34 -216 805 41 -77 45.4
TRACK
shot alhambra 6 --track alhambra.txt --time 1 --sun .934 .125 .324

PEARL_BAHRIYA=1 bash "$here/score-venezia.sh" "$PWD" 30
ffmpeg -nostdin -v error -f concat -safe 1 -i clips.txt -i bahriya.wav \
  -map 0:v:0 -map 1:a:0 -map_metadata -1 -c:v copy -c:a aac -b:a 256k -ar 48000 -ac 2 \
  -metadata title='The Pearl, Qatar | Viva Bahriya' \
  -metadata comment='Recorded in the native C++ and Metal driving simulator. Original stereo sound.' \
  -movflags +faststart bahriya.mp4
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 bahriya.mp4)" = 1800
test "$(ffprobe -v error -select_streams a:0 -show_entries stream=duration_ts -of csv=p=0 bahriya.mp4)" = 2880000
ffprobe -v error -show_entries stream=index,codec_name,width,height,bit_rate,nb_frames,avg_frame_rate,duration,start_time -of compact bahriya.mp4
echo "Film saved to $PWD/bahriya.mp4"
