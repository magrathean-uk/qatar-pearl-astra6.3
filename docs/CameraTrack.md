# Film camera tracks and sun selection

In-engine clips use the current renderer with an independent moving eye. The car, traffic, boats and pedestrians are simulated as usual; only the camera and, optionally, the sun direction change.

## Command line

```
Pearl --video clip.mp4 --seconds 60 --fps 30 --track shot.txt [--time S] [--pose x z yaw] [--demo | --tour] [--show-car] [--sun x y z] [--size W H] [--audio clip.wav]
Pearl --shot still.png --track shot.txt [--time S] [...]
Pearl --benchmark N --track shot.txt [...]
Pearl --shots manifest.txt --track shot.txt [...]
Pearl [--sun x y z] ...            # interactive, captures and manifest lines
```

- `--track path` needs an offline output (`--video`, `--shot`, `--benchmark` or `--shots`); an interactive `--track` is rejected. The track owns the lens, so `--track` cannot be combined with `--eye`, `--look`, `--vfov` or `--camera`. These conflicts exit with status 2 and print the usage line. The cockpit and dashboard are never drawn in a tracked clip.
- Without `--show-car` the player vehicle is hidden, as with `--eye`. Traffic, boats and pedestrians are still animated, and street-life culling uses the tracked camera. With `--show-car` the real player body is drawn at its simulated pose: from `--pose`, driven by `--demo` or `--tour`, or advanced by `--time`.
- In a `--shots` manifest, `--track` is global. Every line shares it and samples it at its own `--time`. A line cannot carry `--track`, or `--eye`, `--look`, `--vfov` or `--camera` while a track is set; such a line fails the whole manifest before rendering, with `invalid manifest line N`. A line may carry `--sun`. Without `--track`, manifests behave exactly as before.
- The track file is read and validated in full before Metal or the world is initialised. An error exits with status 2 and prints `cannot open track: path`, `invalid track line N: expected 8 finite numbers (path)` or `track key N: reason (path)`.

## Track file

One uninterrupted shot per file. `#` starts a comment, and blank lines are ignored. Each key is one row of exactly eight finite numbers:

```
# seconds  x  y  z  aimX  aimY  aimZ  verticalFovDegrees
0        -380 6  -760  -349 2 -858  42
3.5      -372 5  -790  -349 2 -858  38
8        -360 4  -830  -349 3 -858  35
```

- World metres, +x east, +y up, +z south (docs/CONTRACT.md). The eye is `x y z`; the camera looks at `aimX aimY aimZ`. Roll is always zero.
- Seconds start at exactly 0 and increase strictly, by at least 0.001 s, up to 3600 s. A track needs at least 2 keys and at most 65,536.
- Vertical FOV is between 15 and 100 degrees inclusive. Coordinates must be within 100 km. The aim point must be at least 1 mm from the eye in every key.

## Motion

- The eye and the aim point are interpolated independently with time-aware cubic Hermite splines, which are C1 at interior keys. An interior tangent is the three-point (time-weighted) slope. It is zero where either neighbouring segment stands still or where the path reverses, and it is capped at three times the slower neighbouring chord speed. Each segment therefore moves monotonically along its own chord, without overshoot or a backwards move, and its velocity is always finite. End keys move at the speed of their segment's chord.
- A two-key shot is a straight line at constant speed, without easing. Repeat a key to hold. For example, rows at 0 and 2 with the same values give a two-second leading pause followed by a smooth start. A repeated final key gives a trailing hold.
- The FOV uses the same scalar scheme. It is continuous and monotone between keys, and never overshoots either key's value.
- Heading and pitch come from the aim minus the eye. Heading is kept on the branch of the unwrapped key headings, so pans and orbits through south (+-180 degrees) never jump by a full turn. Close to straight up or down, heading eases onto the interpolated key heading so that the view never spins. If the eye passes through the aim point, the view direction blends between the two keys.
- Timing is independent of physics ticks. Video frame n samples absolute film time `--time + n / fps` (`--benchmark` uses `--fps`, 30 by default). A still and every manifest line sample their `--time`. Times before 0 or after the last key are clamped to the first or last key. The simulation still advances at 120 Hz with `--time` and the frame loop, as before.
- The renderer is not reset per frame, and the camera has no cuts: only the first video frame receives the existing still warm-up. The renderer's own temporal cut rules still apply to very fast moves. For example, a view turning more than 15 degrees between frames or a sun change resets history for that frame.

## Sun

- `--sun x y z` gives the direction towards the sun, in the same axes. It is normalised, and it must be finite, non-zero and above the horizon (y > 0). It applies to interactive play, `--shot`, `--video`, `--benchmark` and `--shots`. A manifest line's `--sun` overrides the command's `--sun` for that line only. Without `--sun`, Frame.sun keeps its default value. Only Frame.sun is changed.
- Interactive **L** cycles clear morning (the default, or `--sun` when given), low dawn `(0.94, 0.135, -0.274)`, late afternoon `(-0.968, 0.11, -0.21)`, and back to clear morning. The presets are normalised. There is no text or overlay. L does not change the car, controls, demo, tour, camera, look or mute. Key repeats are ignored. Reset and the number-key jumps keep the current light.

## Checks

- `bash tests/check-track.sh` (portable, run by `tests/run.sh`) covers parsing, rejections, two-key linear motion, clamping, leading and trailing holds, an orbit crossing south with continuous yaw and a bounded radius, a pan with no backwards turn, C1 at keys, monotone FOV, straight-down and pass-through views, frame-time arithmetic, sun validation and presets, and capture or manifest flags.
- `bash tests/native-cameratrack.sh` (Mac only, not part of `tests/run.sh`) builds the real App.mm with a logging stub world and renderer. It checks video frame times with `--time`, `--shot`, `--shots` with a shared track and per-line `--time` or `--sun`, `--benchmark --tour`, `--show-car` and hidden-player modes, rejections before rendering, unchanged cockpit and `--eye` views, and the L cycle on the live responder.
