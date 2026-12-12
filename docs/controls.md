# Controls

W or up accelerates, S or down brakes, A/D or left/right steer. Hold R with throttle for reverse. Space applies the handbrake. C cycles cockpit, chase and bonnet cameras. Drag the mouse to look; right-click centres the view. Delete resets the car. Number keys 1 to 9 jump to the corresponding line in `spawns.txt`.

P toggles the hands-free drive. M mutes or unmutes sound. Sound stops when the window loses focus and resumes on focus unless muted. The app pauses while hidden. Command-Q quits. A connected extended gamepad supports left-stick steering, right trigger throttle, left trigger brake, A handbrake and B reverse.

The resource file `spawns.txt` contains one `x z yaw_degrees label` per line; `#` starts a comment. The first line is the default. Coordinates are metres and yaw is degrees clockwise from north. If absent, the simulator selects a nearby road spawn.

The executable accepts `--pose x z yaw_degrees` for an exact initial position, `--camera cockpit|chase|bonnet`, `--look yaw_degrees pitch_degrees`, `--eye x y z yaw_degrees pitch_degrees` for a free camera without the player vehicle, and `--time seconds` to advance the simulation before capture (maximum 600 seconds). Use `--demo` with `--time` to advance the hands-free drive. `--size W H`, `--shot file.png` and `--benchmark frames` control offscreen captures and measurements. Headless runs print scene counts, mesh memory and initial player and camera poses. Interactive rendering defaults to 30 fps; `--60fps` selects 60.

For deterministic offline video use `--demo --video file.mp4 --seconds N --fps N --size 3840 2160`. Add `--audio file.wav` to write a synchronised 48 kHz stereo PCM track for later muxing. Duration is limited to 600 seconds. Existing video and audio files are not overwritten. Benchmark prints per-frame render time to standard error.
