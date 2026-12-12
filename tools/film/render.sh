#!/bin/bash
# Recreate the island film with the simulator's own recorder.
set -euo pipefail
if [[ $# -lt 2 || $# -gt 3 ]]; then
  echo 'Usage: render.sh "The Pearl Qatar.app" new-directory [4k|hd]' >&2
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
  local name=$1 seconds=$2
  shift 2
  echo "Rendering $name"
  "$a" --size "$width" "$height" --fps 24 --seconds "$seconds" "$@" \
    --video "$name.mp4" --audio "$name.wav" >"$name.log" 2>&1 || { tail -14 "$name.log"; exit 1; }
  test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$name.mp4")" = "$((seconds * 24))"
  test "$(ffprobe -v error -select_streams a:0 -show_entries stream=duration_ts -of csv=p=0 "$name.wav")" = "$((seconds * 48000))"
  echo "file $name.mp4" >>clips.txt
}

cat > 01-lagoon.txt <<'TRACK'
# seconds x y z aimX aimY aimZ verticalField
0 -2310 69 -186 -1775 60 -216 31
6 -2244 51 -251 -1775 63 -224 32
TRACK
shot 01-lagoon 6 --track 01-lagoon.txt --sun 0.906 0.161 -0.24 --pose -2110 -310 106 --demo --show-car --time 0

shot 02-cables 5 --sun 0.94 0.22 -0.274 --pose -2110 -310 106 --demo --camera cockpit --vfov 48 --time 27.65

cat > 03-clock.txt <<'TRACK'
# seconds x y z aimX aimY aimZ verticalField
0 -1351 12 -215 -1301 23 -46 28
1.8182 -1343 14 -217 -1299 22 -41 27
5 -1329 17 -218 -1292 20 -39 26
TRACK
shot 03-clock 5 --track 03-clock.txt --sun -0.968 0.243 -0.252 --pose -1375.05 -155.08 115 --demo --time 0

cat > 04-cruiser.txt <<'TRACK'
# seconds x y z aimX aimY aimZ verticalField
0 -387.56 1.73 -772.22 -383.73 1.18 -765 31
1.8 -386.12 1.62 -777.55 -382.51 1.18 -770.44 31
3 -383.7 1.57 -786.92 -380.32 1.24 -778.9 31.5
5 -378.2 1.92 -802.6 -376.11 1.19 -793.54 32
6 -375.1 2.4 -809.8 -373.57 1.56 -800.6 32
TRACK
shot 04-cruiser 6 --track 04-cruiser.txt --sun -0.938 0.4 0.1 --tour --show-car --time 0

cat > 05-bridge.txt <<'TRACK'
# seconds x y z aimX aimY aimZ verticalField
0 -457.1 0.23 -782.2 -443.9 3.27 -820 44
3.2 -453.1 -0.17 -793.1 -441.2 2.99 -828.7 45
6 -449.3 0.01 -802.87 -438.6 3.51 -835.4 46
8 -447 0.37 -810 -435.2 4.65 -844.1 46.5
TRACK
shot 05-bridge 8 --track 05-bridge.txt --sun 0.875 0.423 -0.305 --time 0

cat > 06-shopwalk.txt <<'TRACK'
# seconds x y z aimX aimY aimZ verticalField
0 81.14 1.404 188.2 94.04 1.828 206.2 41.2
8 85.3 1.9 209 95 2.1 227 38
13 87.9 2.21 222 95.6 2.27 240 36
TRACK
shot 06-shopwalk 5 --track 06-shopwalk.txt --sun 0.878 0.413 -0.219 --pose 108.12 130.61 207 --demo --show-car --time 8

cat > 07-palace.txt <<'TRACK'
# seconds x y z aimX aimY aimZ verticalField
0 242 173 -872 -18 -9 -694 29.6
6 184 135 -933 -34 1 -711 27.8
TRACK
shot 07-palace 6 --track 07-palace.txt --sun 0.736 0.233 -0.58 --time 0

cat > 08-yachts.txt <<'TRACK'
# seconds x y z aimX aimY aimZ verticalField
0 -840 1.65 149 -858 3.92 124 33
6 -839 1.41 126 -867 3.3 111 33
TRACK
shot 08-yachts 6 --track 08-yachts.txt --sun -0.928 0.15 -0.22 --time 0

cat > 09-quays.txt <<'TRACK'
# seconds x y z aimX aimY aimZ verticalField
0 -446.5994 2.46 -812.76 -430.9326 2.84 -820.749 17.2
9 -437.432 1.65 -828.483 -425.538 2.84 -834.294 28
14 -432.339 1.2 -837.218 -422.541 2.84 -841.819 34
TRACK
shot 09-quays 5 --track 09-quays.txt --sun -0.884 0.208 -0.267 --time 9

cat > 10-sunset.txt <<'TRACK'
# seconds x y z aimX aimY aimZ verticalField
0 -138 90 305 -705 35 128 44
8 -89 146 232 -697 17 70 47
TRACK
shot 10-sunset 8 --track 10-sunset.txt --sun -0.967 0.137 -0.14 --time 0

ffmpeg -nostdin -v error -f concat -safe 1 -i clips.txt -c:v copy -an -movflags +faststart silent.mp4
bash "$here/mix.sh" "$PWD"
