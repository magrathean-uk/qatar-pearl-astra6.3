# Controls

| Input | Action |
| --- | --- |
| W or ↑ | Accelerate |
| S or ↓ | Brake. At a stop, back up straight away. Held through a stop from speed, back up after about 0.9 s at rest. Released after a stop, the car stays put |
| A/D or ←/→ | Steer |
| R + W or R + ↑ | Reverse from a stop. R alone creeps backwards. W or ↑ while rolling backwards brakes to a stop before driving forwards |
| Space | Apply the handbrake |
| C | Cycle cockpit, chase and bonnet views, centred on the car |
| X | Look behind while it is held, in every view |
| Left drag | Look around, or orbit the car in chase view |
| Right click | Centre the view |
| Delete or Forward Delete | Put the car on the nearest lane where it is and hold it there. Keeps its direction if such a lane is near |
| Shift-Delete | Return to the last numbered start, or to the start of the launch |
| 1 to 9 | Jump to a district start |
| 0 | Start on Al Safliya Street for the outside approach to the twin towers |
| P | Toggle hands-free driving. Off brakes gently to a stop in the lane and holds the car |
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
| Command-S | Save a picture of the view |
| Control-Command-F | Full screen |
| Command-/ | Open the driving map |
| Command-Q | Quit |

L, N, H and B change the light only. Every launch starts in clear morning light or uses the `--sun` direction when given. L steps through dawn, a low evening sun and the measured Boulevard afternoon, then returns to that first setting. N keeps the selected setting for the second N. L at night returns to daylight on the next setting. B and H stay as they are through L and N, and V, G, E, F, K, jumps and Delete keep the selected setting.

Letting go of every pedal after reversing, or after a stop on the brake, parks the car until the next pedal, so it does not creep. Both pedals together or the handbrake never select reverse.

While you drive, the keys that take the car elsewhere need Shift: T, I, J, V, G, E, F, K and the numbers. A stray E beside W cannot end a journey. At rest and during a guided drive they work without Shift. The app also remembers where your journey was when a drive or a numbered start took you away. Drive → Return to Where I Was goes back there.

W, A, S, D, R, X, Space and the arrows are matched by their position on the keyboard, so they lie under the same fingers everywhere. On a French keyboard they are Z, Q, S, D, R and X. All other letters are matched by the character in your own layout, for example M for the sound. A layout without Latin letters, such as Arabic, uses the positions of the US keyboard. The number row works by position. `src/AppCommands.hpp` holds this table.

Any driving input takes over from P, T, I, J, V, G, E, F or K immediately. You can still look around during a guided drive. P during a tour returns to manual driving: the car keeps its lane, brakes to a stop and waits, unless you drive on. Resets and jumps centre the view and end a tour. If you selected plain hands-free driving with P, it stays selected across a reset or jump.

Click in the view to give it keyboard focus. Switching away, covering the window completely, minimising or opening a menu pauses simulation, drawing and sound. Held keys are cleared. Press them again when you return. Mute survives the pause.

An extended gamepad uses the left stick for steering, right trigger for throttle, left trigger for braking, A for the handbrake and B for reverse: B with the right trigger backs up, B alone creeps backwards from rest. The left trigger only brakes. The right stick looks around or orbits in chase view and springs back to centre on release. The rescaled dead zones are 12% for the left stick, 6% for triggers and 18% radially for the right stick.

The other gamepad buttons act once per press:

| Button | Action |
| --- | --- |
| Y | Cycle the views, as C |
| X | Hands-free driving on or off, as P |
| Left and right shoulder | The numbered start before or after the last one |
| Pad up | The next light, as L |
| Pad down | Night on or off, as N |
| Pad left | Mute or restore sound, as M |
| Menu | Put the car on the nearest lane, as Delete |
| Right stick, pressed and held | Look behind, as X on the keyboard |

The shoulder buttons do nothing while you drive. Stop first, or press X to hand over. The names are those of an Xbox controller. On a PlayStation controller Y is Triangle, X is Square, A is Cross and B is Circle. The layout has not been tried with a physical controller.

## Menus and settings

The menus list every drive, start, view and light with its key, and mark what is on. The key stands in the title of the item: a key equivalent without Command would act before the game sees the key, on every repeat and without the Shift rule. A choice in a menu is deliberate, so it needs no Shift. The app menu shows the credits under About, and Help opens the driving map, the full credits and the short list of keys.

The first launch from Finder shows that list as a sheet. A launch from Terminal, a capture and a benchmark never do.

The game remembers the window, the view, the light, the sound, the field of view, the frame rate and the resolution for the next launch. A launch option wins over what is remembered: `--size` over the window and `--30fps` or `--60fps` over the rate. One option about the view (`--camera`, `--eye`, `--look`, `--vfov`) or the light (`--sun`, `--night`, `--haze`, `--blue-sky`) replaces everything remembered about the view or the light. Only a change that you make while playing is stored, never an option. Captures, films and the benchmark read and write no settings. `src/AppSettings.hpp` holds the values, and `tests/check-appsettings.sh` checks them.

| View menu | Choices |
| --- | --- |
| Field of View | 45°, 50° (standard), 55° or 60° from top to bottom |
| Frame Rate | 60 (standard) or 30 frames a second |
| Resolution | Up to 1920 × 1080, up to 2560 × 1440 (standard) or every pixel of the display |

The resolution is a limit on the number of pixels, so a window of any shape keeps its proportions. The display scales a smaller picture up to the window. A smaller window is never enlarged. At 3840 × 2160 an M3 Pro needed more than 16.7 ms a frame on seven of the eight recorded drives. At 2560 × 1440 at most three of 420 frames a drive did. Those runs drew off-screen.

The title bar names the street and the district, and says when the game is paused. The names come from the map: the nearest named road within 60 m, preferring the one that runs the way the car points, and the nearest district within 1 km (`src/AppPlaces.hpp`, `tests/check-appplaces.sh`). The view itself shows no text.

Command-S saves the view as a 3840 × 2160 PNG in the Pictures folder. The name holds the street, the date and the time. An existing file is never replaced.

## Window and capture

The window opens at once and the island is built behind it on another thread. The game starts when it is complete. The standard window is 1280 × 720 points, typically 2560 × 1440 pixels on a 2× display. It requests 60 Hz by default. Use `--30fps` for lower power or `--60fps` to select the default explicitly. Serious or critical thermal pressure temporarily caps the request at 30 Hz. The simulation still steps at 120 Hz. The live view draws the car, the traffic and the camera between the last two steps, up to one step (8.3 ms) late, so an uneven number of steps in a frame does not shake the picture. A new place is a cut. Captures, films and the benchmark show whole steps (`src/AppBlend.hpp`). These options leave the offline frame rate unchanged.

The resource file `spawns.txt` contains one `x z yaw_degrees label` per line. A hash starts a comment. The first line is the default. Coordinates are metres and yaw is degrees clockwise from north. If absent, the simulator selects a nearby road spawn.

The executable accepts `--pose x z yaw_degrees` for an exact initial position, `--camera cockpit|chase|bonnet`, `--look yaw_degrees pitch_degrees`, `--eye x y z yaw_degrees pitch_degrees` for a free camera without the player vehicle (add `--show-car` to frame the player at its `--pose`), and `--time seconds` to advance the simulation before capture (maximum 600 seconds). Add `--haze` for marine haze. For a clear Gulf sky use `--blue-sky`. Haze, night and low sun hide this setting until bright daylight returns. Start at night with `--night`. Use `--venezia`, `--gateway`, `--eastbound`, `--floresta` or `--safliya` for the five [hands-free starts](DriveStarts.md). Use `--arrival` for the hotel drive. For example, `--arrival --night --time 100 --shot entrance.png` captures the approach to the hotel after dark. Use `--demo` with `--time` to advance hands-free driving. `--size W H` sets the window size in points or the capture size in pixels. `--shot file.png` saves a still. `--benchmark frames` measures offscreen rendering. Headless runs print scene counts, mesh memory and initial player and camera poses.

For deterministic offline video use `--demo --video file.mp4 --seconds N --fps N --size 3840 2160`. Add `--audio file.wav` for a synchronised 48 kHz stereo PCM track. Duration is limited to 600 seconds. Existing video and audio files are preserved: the run stops with a message before the world is built if either file exists, or if its folder is missing or not writable.

## Native input regression

Run from the checkout on a Mac with Metal. To reuse a final build, set `PEARL_OUT` to the matching `tools/build.sh` output directory containing `obj` and the app bundle. The test links this checkout's App.mm with those world and renderer objects and loads the bundle's resources. With no override it builds in its own routed directory.

```sh
hostload run --pool xcode --wait 180 --strict --label pearl-input -- bash tests/native-driverinput.sh
```

The harness keeps the window hidden and delivers local Cocoa events. It substitutes a silent audio device and intercepts the quit action. It reports timed Metal draw callbacks for both cadence settings and lists presentation timestamps separately when available. A hidden window may have no presentation timestamps, but it has to draw: a run without a single timed draw fails.

The printed run directory contains `test.log`, `manual.csv` and full-colour PNGs rendered at selected simulation ticks. Both drives accelerate from rest towards the junction of Streets 182 and 185. One continues straight, brakes, reverses and stops on the handbrake. The other brakes and turns right. A third drive from the same start backs up on S or ↓ alone from the parked start, after a stop and after a held brake from speed, then switches forwards, holds both pedals and the handbrake, uses R, loses focus and restarts with Shift-Delete; the same drive runs on Linux in `tests/check-reverseinput.sh`. The test compares the matching approach frames and checks each exit against its mapped road. Tick numbers refer to the 120 Hz physics trace. Still rendering and file writes are outside the timed draw intervals.

The fixture also checks Shift on a moving car, the return to the previous position, Delete away from a start, the stop after P, X in all three views, a French key event and the blended live view. `tests/check-appinput.sh` runs the key table, the gamepad buttons and the blending on Linux. In the menus the fixture checks that no bare key is a key equivalent, that every command and setting is listed, what is stored, the size of the drawn picture, the title and two saved pictures. It does not show the sheet, because its window stays hidden.
