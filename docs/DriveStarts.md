# Measured hands-free starts: V Venezia and G Gateway

Two fixed starting points for the plain P autopilot, measured on the full
fixture and barrier set (lead proof: `builds/townDrive22.log`, PATH 0 and 2,
4 minutes each on Linux with no hits and no off-road ticks). They use the
normal traffic and physics. No HUD, menu, overlay, light change, script or
timeline; nothing moves the car while it drives.

| Key | Flag | Point (x, z, yaw) | Drive |
| --- | --- | --- | --- |
| V (key code 9) | `--venezia` | -638.58, -730.6, 180 | Corso Venezia southbound, over the canal under the Nobili link, right at the gold disc |
| G (key code 5) | `--gateway` | -1264.1, -179.92, 37 | From the Porto garden east along the slip over the merge |

`src/DriveStarts.hpp` is the single source of keys, flags and points. The
points are stored as the literal `--pose` words and go through the same
parser, so `--venezia` is bit for bit `--pose -638.58 -730.6 180 --demo` and
`--gateway` is `--pose -1264.1 -179.92 37 --demo`.

## In the app

- **V** or **G**: ends any T tour, I, J or P drive, clears look and orbit
  offsets, places the car at the point, centres the view and starts the P
  autopilot. Night, haze, blue sky, the L sun, the camera choice (C) and
  mute stay as they were.
- Press again to restart at the same point. Held keys (autorepeat) and
  Command shortcuts never restart it.
- Any driving key (W, A, S, D, arrows, Space, R) takes over in place.
- **P** stops hands-free in place; a second P resumes the plain autopilot.
- **T**, **I**, **J**, **1** to **0** and the other start key replace it.
- **Delete** ends it and parks at the launch start, as after J or I.

## Command line

`--venezia` and `--gateway` work wherever `--pose ... --demo` does: the live
app, `--shot`, `--shots` manifest lines, `--video`, `--benchmark`, `--track`,
`--eye ... --show-car`, `--time` and the light flags. A launch with one of
them is a plain `--pose --demo` run, so Delete restarts at the point.

Rejected: both starts together, a start with `--pose`, `--tour`, `--causeway`
or `--arrival`, in either order. A manifest line inherits a start from the
command line and fails if it adds a different one or a `--pose`.

Examples, from the app bundle's `Contents/MacOS`:

```
./Pearl --venezia
./Pearl --gateway --blue-sky
./Pearl --venezia --shot venezia-30s.png --time 30
./Pearl --gateway --video gateway.mp4 --audio gateway.wav --seconds 60 --fps 30
./Pearl --venezia --benchmark 600
./Pearl --gateway --eye -1200 12 -230 120 -12 --show-car --shot slip.png --time 20
```

Manifest (`./Pearl --shots starts.txt`):

```
venezia-bridge.png --venezia --time 12
gateway-merge.png  --gateway --time 25 --blue-sky
plain-spawn.png
```

## Checks

- `tests/check-drivestarts.sh [seconds]` (portable, Linux): table and free
  keys, exact `--pose --demo` equivalence, combinations and conflicts,
  manifests, and an autopilot run from each point (map, traffic and parked
  cars) with no hits or off-road ticks. Also runs `tests/CameraTrackTest.cpp`.
- `tests/native-driverinput.sh` (Mac): V and G through the real keyDown path:
  exact start against both command-line forms, Delete in a `--venezia`
  launch, Command and repeat, takeover by W, arrow and brake, P, T, I, J,
  number keys, light and camera keys, and 20 s hands-free from each point with
  road walls and fixtures and no hits.

## Measurement (Linux, 120 Hz)

`tools/measure/drive.cpp` takes `V` or `G` as its start key beside `0`-`9`
and starts from the same `--pose` words through the app's parser (no
`assets/spawns.txt` row). `tools/measure/endurance.sh` takes an optional
fifth argument, a key list; numbered keys keep `summary.txt`, V and G write
`V-*.log`, `G-*.log` and `summary-starts.txt` with the same columns:

```
bash tools/measure/endurance.sh 1500 "2026 12345" 1 4 "V G"
```

Every drive also snapshots `debugState` after a 45 s standstill, beside the
8 s one. Check: `tests/check-drivepresets.sh [seconds]`.
