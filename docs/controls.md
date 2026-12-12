# Controls

W or up accelerates, S or down brakes, A/D or left/right steer. Hold R with throttle for reverse. Space applies the handbrake. C cycles cockpit, chase and bonnet cameras. Drag the mouse to look; right-click centres the view. Delete resets the car. Number keys 1 to 9 jump to the corresponding line in `spawns.txt`.

A connected extended gamepad supports left-stick steering, right trigger throttle, left trigger brake, A handbrake and B reverse.

The resource file `spawns.txt` contains one `x z yaw_degrees label` per line; `#` starts a comment. The first line is the default. Coordinates are metres and yaw is degrees clockwise from north. If absent, the simulator selects a nearby road spawn.

The executable accepts `--pose x z yaw_degrees` for an exact initial position, `--size W H`, `--shot file.png`, `--benchmark frames`, and `--demo`. For deterministic offline video use `--demo --video file.mp4 --seconds N --fps N --size 3840 2160`. Capture and benchmark render offscreen; existing video files are not overwritten. Benchmark prints per-frame render time to standard error.
