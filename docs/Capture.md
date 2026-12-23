# Capture and tour

Use `--eastbound --blue-sky --time 10 --shot bahriya.png` for the view towards the domes just past Street 181. Use `--venezia --blue-sky --time 15 --shot venezia.png` for Corso Venezia and `--gateway --blue-sky --time 24 --shot boulevard.png` for the merge onto Pearl Boulevard. For the Floresta approach, use `--floresta --blue-sky --time 30 --shot floresta.png`. Use `--safliya --time 7 --shot abraj.png` for the entrance arch. All five [starts](DriveStarts.md) use normal traffic. Each takes the place of a manual starting pose and `--demo`.

`--vfov degrees` sets vertical field of view for seated, chase, bonnet and free cameras; its range is 15–100 degrees and the default is 50, which keeps the dashboard as lightly visible as in the approved cockpit mock. `--eye x y z yaw pitch` angles and `--look yaw pitch` offsets use degrees; look offsets also apply to the free camera.

`--shots manifest.txt` loads the world and renderer once. Each non-empty line is an output PNG path followed by any of `--pose x z yaw`, `--eye x y z yaw pitch`, `--vfov degrees`, `--time seconds`, `--look yaw pitch`, `--demo`, `--venezia`, `--gateway`, `--eastbound`, `--floresta`, `--safliya`, `--blue-sky`, `--haze`, `--sun x y z`, `--show-car` and `--camera cockpit|chase|bonnet`. Lines may contain `#` comments; paths cannot contain spaces or `#`. The command's `--size` and other camera, start and demo options are inherited as defaults, and each line overrides only its own values. The manifest is validated in full before starting the renderer. `--shots` cannot be combined with `--shot`, video, audio or benchmark output. Output paths are relative to the process working directory.

The output name for `--shot` and for each manifest line must end in `.png`, in upper or lower case. A still overwrites an existing file of the same name.

Each shot resets the player, traffic, controls, camera and simulation clock before advancing the requested time in fixed 1/120-second steps. The log names each output and records player and camera pose, field of view, speed, hits and odometer. This uses Motion's existing seeded reset. Screenshot generation has no audio side effects. `--shot`, `--video` and `--audio` retain their existing single-run behaviour.

Press **T** to start at Qanat Quartier, or add `--tour` at launch. The car follows mapped roads in one continuous take. The director in `src/Tour.hpp` modulates the pedals and the driver’s gaze. The normal driving logic handles steering and junctions. Take control at any point by steering or using a pedal. Mouse and right-stick look work throughout. Press P during a tour for manual control, and again for ordinary hands-free driving.

On the measured route the Land Cruiser crosses Street 201 at just under 28 km/h. It brakes from 14.0 s and stops on the crest at 18.2 s, near (−349.0, −858.7) on a 2.35 m deck. While stationary the driver looks 97° left along the canal, holds that view for about 2.2 seconds and looks ahead before moving off at 22.9 s. The public left turn near (−294, −949) begins around 38 s. Driving continues beyond 60 seconds until cancelled.

`--show-car` with `--eye` draws the real player vehicle at its `--pose` (or its simulated position after `--time`) as seen from the free eye; without it the eye still hides the player, as before. It changes nothing else.

`bash tests/check-tour.sh` exercises the director, motion model and real map using 120 Hz fixed steps. In the Linux run of 12 December the car stopped within 19 cm of the bridge target, stood still for 4.64 seconds and travelled 393 m in 75 seconds with zero hits. Mean deceleration was 1.79 m/s², peaking at 2.31 m/s². No tick moved the car more than 8.9 cm. The check also exercises manual takeover. Traffic can change the precise timing.

`--benchmark N` logs frame wall times and p50/p95 for CPU submission and GPU execution when the device provides GPU timestamps. CPU submission includes frame construction and encoding but excludes GPU waiting and video encoding. The `simulation` line gives p50, p95 and maximum for the fixed simulation steps taken before each frame, in milliseconds. Frames without a step are left out. These numbers are not a measure of end-to-end interactive frame time.

The native test uses a small synthetic map and renderer, exercises repeated and reordered shots, validates camera flags, benchmark timing, and a short video with a 48 kHz stereo WAV. Portable checks cover parsing, manifest isolation and the real-map motion route (`bash tests/check-capture-route.sh`). From (-389, -744), yaw 11.5 degrees, the 60-second route covered 418.1 m with no hits, passed within 1.1 m of the bridge cue and 0.7 m of the turn cue, and repeated identically after reset. These checks do not build the city or validate its imagery. The CPU scene is retained until the integrated world builders can be inspected for any retained references; the renderer itself copies its uploaded geometry.

## Sun and weather

**L** cycles the sun position. **H** switches the marine haze on or off without changing the drive. Use `--haze` on the command line or a manifest line. For a view down the canal in the softer morning light, try `--tour --haze --time 20.5 --shot canal.png`. The launch option `--tour` applies to the whole manifest.

## Film master

Video and audio never replace a file. Before the world is built, the run checks that neither output exists yet, that the two are not one file, and that each folder exists and is writable. If not, it names the path and stops with exit code 1. When a run fails later, the unfinished video is removed, unless the video encoder itself failed. An unfinished WAV file stays. Delete what is left before you repeat the run.

The first frame receives the same frozen temporal warm-up as a still, before the simulation clock advances. At 3,840 × 2,160 and 30 fps, the H.264 High encoder targets 82,944,000 bits/s, with an upper bound of 125,000,000 bits/s for larger formats. Rec. 709 primaries, matrix and transfer are explicit. The encoded average varies with the scene. An indexed two-second keyframe interval and the fast-start MP4 option support seeking. When muxing, copy the picture stream, convert the stereo 48 kHz WAV to AAC, and use fast start again. The graphics benchmark omits this warm-up and the encoder.
