# Measured hands-free drives

The five keys start the normal hands-free driver at measured points. The car follows the street network in live traffic. Press **F** for the east park, the cobalt road sign and the Floresta fountain. On **E**, the car approaches the Viva Bahriya circle from Street 181. **K** starts before the blue kiosks. The parallel road at **2** runs alongside them and **0** starts further down Al Safliya Street.

| Key | Flag | Point (x, z, yaw) | Drive |
| --- | --- | --- | --- |
| V (key code 9) | `--venezia` | -638.58, -730.6, 180 | Corso Venezia southbound, over the canal under the Nobili link, right at the gold disc |
| G (key code 5) | `--gateway` | -1264.1, -179.92, 37 | From the Porto garden east along the slip over the merge |
| E (key code 14) | `--eastbound` | 39.25, -163.41, 108 | East past the coral corner, the paired speed signs and the gardens into the Viva Bahriya circle |
| F (key code 3) | `--floresta` | 795.37, -200.93, 100.2 | From the eastern exit of the water garden past Giardino Village to the Floresta fountain |
| K (key code 40) | `--safliya` | -2253.0791, -348.2090, 99.549 | Al Safliya Street past the blue kiosks towards the Abraj towers |

`src/DriveStarts.hpp` is the single source of flags, points and key positions. `src/AppCommands.hpp` adds the letters. The
points are stored as the literal `--pose` words and go through the same
parser, so `--venezia` is bit for bit `--pose -638.58 -730.6 180 --demo` and
`--gateway` is `--pose -1264.1 -179.92 37 --demo` and `--eastbound` is
`--pose 39.25 -163.41 108 --demo`. The fourth point `--floresta` uses
`--pose 795.37 -200.93 100.2 --demo`. The fifth, `--safliya`, uses
`--pose -2253.0791 -348.2090 99.549 --demo`. Its name in the start table is
Kiosks so the measurement tools read K. S remains the brake and reverse control.

## In the app

- **V**, **G**, **E**, **F** or **K** end the current tour or drive, clear look and orbit
  offsets, place the car at the point, centre the view and start the P
  autopilot. Night, haze, blue sky, the L sun, the camera choice (C) and
  mute stay as they were.
- While you drive yourself, the keys need **Shift**. At rest and during a guided
  drive they work alone.
- Press again to restart at the same point. Held keys (autorepeat) and
  Command shortcuts never restart it.
- Any driving key (W, A, S, D, arrows, Space, R) takes over in place.
- **P** switches hands-free driving off. The car keeps its lane, brakes gently to a stop and
  waits there. Any driving key ends the braking. Press **P** again to resume hands-free driving.
- **T**, **I**, **J**, **1** to **0** and the other start keys replace it.
- **Delete** ends it and parks on the nearest lane. **Shift-Delete** ends it and parks at the
  last numbered start, or at the launch start, as after J or I.

## Command line

`--venezia`, `--gateway`, `--eastbound`, `--floresta` and `--safliya` work in the live app
and with `--shot`, `--shots` manifest lines, `--video`, `--benchmark`, `--track`,
`--eye ... --show-car`, `--time` and the light flags. A launch with one of
them is a plain `--pose --demo` run, so Shift-Delete restarts at the point.

Rejected: any two starts together, a start with `--pose`, `--tour`, `--causeway`
or `--arrival`, in either order. A manifest line inherits a start from the
command line and fails if it adds a different one or a `--pose`.

Examples, from the app bundle's `Contents/MacOS`:

```
./Pearl --venezia
./Pearl --gateway --blue-sky
./Pearl --eastbound
./Pearl --safliya --time 7 --shot abraj.png
./Pearl --floresta --blue-sky --time 26 --shot park.png
./Pearl --eastbound --shot bahriya-45s.png --time 45
./Pearl --venezia --shot venezia-30s.png --time 30
./Pearl --gateway --video gateway.mp4 --audio gateway.wav --seconds 60 --fps 30
./Pearl --venezia --benchmark 600
./Pearl --gateway --eye -1200 12 -230 120 -12 --show-car --shot slip.png --time 20
```

Manifest (`./Pearl --shots starts.txt`):

```
venezia-bridge.png --venezia --time 12
gateway-merge.png  --gateway --time 25 --blue-sky
coral-corner.png   --eastbound --time 8
plain-spawn.png
```

## Checks

- `tests/check-drivestarts.sh [seconds]` (portable, Linux): table and free
  keys, exact `--pose --demo` equivalence, combinations and conflicts,
  manifests, and an autopilot run from each point (map, traffic and parked
  cars) with no hits or off-road ticks. Also runs `tests/CameraTrackTest.cpp`.
- `tests/run-eastdrive.sh [seconds]` (portable, Linux): runs
  `check-drivestarts.sh` and `check-drivepresets.sh`, the focused check for E.
- `tests/native-driverinput.sh` (Mac): V and G through the real keyDown path:
  exact start against both command-line forms, Shift-Delete in a `--venezia`
  launch, Command and repeat, takeover by W, arrow and brake, P, T, I, J,
  number keys, light and camera keys, and 20 s hands-free from each point with
  road walls and fixtures and no hits. E (key code 14) has its own block in
  the same file: exact start against `--eastbound` and `--pose 39.25 -163.41
  108 --demo` (placed on the keyDown, before any tick), Command-E and repeat
  ignored, 20 s hands-free with no hits or off-road ticks, then S takes over
  in place, brakes to a standstill and backs up (negative speed, backwards
  travel, wheel roll and gear -1), and E against V, G, P and Shift-Delete.
  F follows the same key event path. The test compares the launch pose with
  `--floresta`, drives east for 20 seconds, then holds S to brake and reverse.
  It also checks switching between E and F, stopping with P and resetting with Shift-Delete.
  The K test covers the first 20 seconds, taking over with Down, reversing and changing to F.

## Measurement (Linux, 120 Hz)

`tools/measure/drive.cpp` takes `V`, `G`, `E`, `F` or `K` as its start key beside `0`-`9`
and starts from the same `--pose` words through the app's parser (no
`assets/spawns.txt` row). `tools/measure/endurance.sh` takes an optional
fifth argument for the key list. Numbered keys keep `summary.txt`, V, G, E, F and K write
`V-*.log`, `G-*.log`, `E-*.log`, `F-*.log`, `K-*.log` and `summary-starts.txt` with the same columns:

```
bash tools/measure/endurance.sh 1500 "2026 12345" 1 4 "V G E F K"
```

Every drive also snapshots `debugState` after a 45 s standstill, beside the
8 s one. Check: `tests/check-drivepresets.sh [seconds]`.
