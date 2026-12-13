# Measured hands-free starts: V Venezia, G Gateway and E Eastbound

Three fixed starting points for the plain P autopilot, measured on the full
fixture and barrier set (lead proof: `builds/townDrive22.log`, PATH 0 and 2,
4 minutes each on Linux with no hits and no off-road ticks). They use the
normal traffic and physics. No HUD, menu, overlay, light change, script or
timeline; nothing moves the car while it drives. E was added later and
verified on Mac and Linux from its own point before it joined the table.

| Key | Flag | Point (x, z, yaw) | Drive |
| --- | --- | --- | --- |
| V (key code 9) | `--venezia` | -638.58, -730.6, 180 | Corso Venezia southbound, over the canal under the Nobili link, right at the gold disc |
| G (key code 5) | `--gateway` | -1264.1, -179.92, 37 | From the Porto garden east along the slip over the merge |
| E (key code 14) | `--eastbound` | 39.25, -163.41, 108 | East past the coral corner, the paired speed signs and the gardens into the Viva Bahriya circle |

`src/DriveStarts.hpp` is the single source of keys, flags and points. The
points are stored as the literal `--pose` words and go through the same
parser, so `--venezia` is bit for bit `--pose -638.58 -730.6 180 --demo` and
`--gateway` is `--pose -1264.1 -179.92 37 --demo` and `--eastbound` is
`--pose 39.25 -163.41 108 --demo`.

## In the app

- **V**, **G** or **E**: ends any T tour, I, J or P drive, clears look and orbit
  offsets, places the car at the point, centres the view and starts the P
  autopilot. Night, haze, blue sky, the L sun, the camera choice (C) and
  mute stay as they were.
- Press again to restart at the same point. Held keys (autorepeat) and
  Command shortcuts never restart it.
- Any driving key (W, A, S, D, arrows, Space, R) takes over in place.
- **P** stops hands-free in place; a second P resumes the plain autopilot.
- **T**, **I**, **J**, **1** to **0** and the other start keys replace it.
- **Delete** ends it and parks at the launch start, as after J or I.

## Command line

`--venezia`, `--gateway` and `--eastbound` work wherever `--pose ... --demo` does: the live
app, `--shot`, `--shots` manifest lines, `--video`, `--benchmark`, `--track`,
`--eye ... --show-car`, `--time` and the light flags. A launch with one of
them is a plain `--pose --demo` run, so Delete restarts at the point.

Rejected: any two starts together, a start with `--pose`, `--tour`, `--causeway`
or `--arrival`, in either order. A manifest line inherits a start from the
command line and fails if it adds a different one or a `--pose`.

Examples, from the app bundle's `Contents/MacOS`:

```
./Pearl --venezia
./Pearl --gateway --blue-sky
./Pearl --eastbound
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
- `tests/check-eastdrive.sh [seconds]` (portable, Linux): runs
  `check-drivestarts.sh` and `check-drivepresets.sh`, the focused check for E.
- `tests/native-driverinput.sh` (Mac): V and G through the real keyDown path:
  exact start against both command-line forms, Delete in a `--venezia`
  launch, Command and repeat, takeover by W, arrow and brake, P, T, I, J,
  number keys, light and camera keys, and 20 s hands-free from each point with
  road walls and fixtures and no hits. E (key code 14) has its own block in
  the same file: exact start against `--eastbound` and `--pose 39.25 -163.41
  108 --demo` (placed on the keyDown, before any tick), Command-E and repeat
  ignored, 20 s hands-free with no hits or off-road ticks, then S takes over
  in place, brakes to a standstill and backs up (negative speed, backwards
  travel, wheel roll and gear -1), and E against V, G, P and Delete.

## Measurement (Linux, 120 Hz)

`tools/measure/drive.cpp` takes `V`, `G` or `E` as its start key beside `0`-`9`
and starts from the same `--pose` words through the app's parser (no
`assets/spawns.txt` row). `tools/measure/endurance.sh` takes an optional
fifth argument, a key list; numbered keys keep `summary.txt`, V, G and E write
`V-*.log`, `G-*.log`, `E-*.log` and `summary-starts.txt` with the same columns:

```
bash tools/measure/endurance.sh 1500 "2026 12345" 1 4 "V G E"
```

Every drive also snapshots `debugState` after a 45 s standstill, beside the
8 s one. Check: `tests/check-drivepresets.sh [seconds]`.
