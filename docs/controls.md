# Controls

| Input | Action |
| --- | --- |
| W or ↑ | Accelerate |
| S or ↓ | Brake. At a stop, back up straight away. Held through a stop from speed, back up after about 0.9 s at rest |
| A/D or ←/→ | Steer |
| R + W or R + ↑ | Reverse from a stop. R alone creeps backwards. W or ↑ while rolling backwards brakes to a stop before driving forwards |
| Space | Apply the handbrake |
| C | Cycle cockpit, chase and bonnet views, centred on the car |
| Left drag | Look around, or orbit the car in chase view |
| Right click | Centre the view |
| Delete or Forward Delete | Reset the car to its initial position |
| 1 to 9 | Jump to a district start |
| 0 | Start on Al Safliya Street for the outside approach to the twin towers |
| P | Toggle hands-free driving |
| T | Start the [Qanat tour](Capture.md) from Street 201 |
| I | Start the [Isola Dana drive](Causeway.md) at the Ras Saihan bridge |
| V | Set off on [Corso Venezia](DriveStarts.md) towards the gold disc |
| G | Set off from the [Porto gateway](DriveStarts.md) along Pearl Boulevard |
| E | Drive [east from Street 181](DriveStarts.md) towards Viva Bahriya |
| K | Drive past the [blue kiosks on Al Safliya Street](DriveStarts.md) towards the Abraj towers |
| F | Follow the park on [Pearl Boulevard](DriveStarts.md) towards the Floresta fountain |
| J | Take the [St Regis drive](ArrivalDrive.md) from Street 110 to the hotel on Marsa Arabia |
| N | Switch to [night](NightLights.md) or restore the previous daylight |
| L | Cycle through morning, dawn, evening and the [Boulevard afternoon](BoulevardDrive.md#afternoon-light-on-l), then morning again |
| H | Toggle [marine haze](Haze.md) in any light |
| B | Toggle [blue sky](BlueSky.md) in bright daylight |
| M | Mute or restore sound |
| Command-Q | Quit |

L, N, H and B change the light only. Every launch starts in clear morning light or uses the `--sun` direction when given. L steps through dawn, a low evening sun and the measured Boulevard afternoon, then returns to that first setting. N keeps the selected setting for the second N. L at night returns to daylight on the next setting. B and H stay as they are through L and N, and V, G, E, F, K, jumps and Delete keep the selected setting.

Letting go of every pedal after reversing parks the car until the next pedal, so it does not creep. Both pedals together or the handbrake never select reverse.

Any driving input takes over from P, T, I, J, V, G, E, F or K immediately. You can still look around during a guided drive. P during a tour returns to manual driving. Resets and jumps centre the view and end a tour. If you selected plain hands-free driving with P, it stays selected across a reset or jump.

Click in the view to give it keyboard focus. Switching away, covering the window completely or minimising pauses simulation, drawing and sound. Held keys are cleared. Press them again when you return. Mute survives the pause.

An extended gamepad uses the left stick for steering, right trigger for throttle, left trigger for braking, A for the handbrake and B for reverse: B with the right trigger backs up, B alone creeps backwards from rest. The left trigger only brakes. The right stick looks around or orbits in chase view and springs back to centre on release. The rescaled dead zones are 12% for the left stick, 6% for triggers and 18% radially for the right stick.

## Window and capture

The standard 1280 × 720 point window renders at the display's native backing resolution, typically 2560 × 1440 pixels on a 2× display. It requests 60 Hz by default. Use `--30fps` for lower power or `--60fps` to select the default explicitly. Serious or critical thermal pressure temporarily caps the request at 30 Hz. The simulation still steps at 120 Hz. These options leave the offline frame rate unchanged.

The resource file `spawns.txt` contains one `x z yaw_degrees label` per line. A hash starts a comment. The first line is the default. Coordinates are metres and yaw is degrees clockwise from north. If absent, the simulator selects a nearby road spawn.

The executable accepts `--pose x z yaw_degrees` for an exact initial position, `--camera cockpit|chase|bonnet`, `--look yaw_degrees pitch_degrees`, `--eye x y z yaw_degrees pitch_degrees` for a free camera without the player vehicle (add `--show-car` to frame the player at its `--pose`), and `--time seconds` to advance the simulation before capture (maximum 600 seconds). Add `--haze` for marine haze. For a clear Gulf sky use `--blue-sky`. Haze, night and low sun hide this setting until bright daylight returns. Start at night with `--night`. Use `--venezia`, `--gateway`, `--eastbound`, `--floresta` or `--safliya` for the five [hands-free starts](DriveStarts.md). Use `--arrival` for the hotel drive. For example, `--arrival --night --time 100 --shot entrance.png` captures the approach to the hotel after dark. Use `--demo` with `--time` to advance hands-free driving. `--size W H` sets the window size in points or the capture size in pixels. `--shot file.png` saves a still. `--benchmark frames` measures offscreen rendering. Headless runs print scene counts, mesh memory and initial player and camera poses.

For deterministic offline video use `--demo --video file.mp4 --seconds N --fps N --size 3840 2160`. Add `--audio file.wav` for a synchronised 48 kHz stereo PCM track. Duration is limited to 600 seconds. Existing video and audio files are preserved: the run stops with a message before the world is built if either file exists, or if its folder is missing or not writable.

## Native input regression

Run from the checkout on a Mac with Metal. To reuse a final build, set `PEARL_OUT` to the matching `tools/build.sh` output directory containing `obj` and the app bundle. The test links this checkout's App.mm with those world and renderer objects and loads the bundle's resources. With no override it builds in its own routed directory.

```sh
hostload run --pool xcode --wait 180 --strict --label pearl-input -- bash tests/native-driverinput.sh
```

The harness keeps the window hidden and delivers local Cocoa events. It substitutes a silent audio device and intercepts the quit action. It reports timed Metal draw callbacks for both cadence settings and lists presentation timestamps separately when available. A hidden window may have no presentation timestamps.

The printed run directory contains `test.log`, `manual.csv` and full-colour PNGs rendered at selected simulation ticks. Both drives accelerate from rest towards the junction of Streets 182 and 185. One continues straight, brakes, reverses and stops on the handbrake. The other brakes and turns right. A third drive from the same start backs up on S or ↓ alone from the parked start, after a stop and after a held brake from speed, then switches forwards, holds both pedals and the handbrake, uses R, loses focus and resets; the same drive runs on Linux in `tests/check-reverseinput.sh`. The test compares the matching approach frames and checks each exit against its mapped road. Tick numbers refer to the 120 Hz physics trace. Still rendering and file writes are outside the timed draw intervals.
