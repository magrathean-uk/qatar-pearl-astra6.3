# Ras Saihan to Isola Dana

Press **I** to start the Land Cruiser about 19 m before the bridge. Press it again to restart. The car drives east, follows the right lane past the islet entrances and holds on the brake at the turning circle. The current camera recentres at departure. Drag the mouse or use the right stick to look around. The drive adds no automatic head turns.

Steering, either pedal, the handbrake or reverse gives you control immediately. A tap of **R** alone cancels guidance. Hold **S** or **↓** to brake, then reverse. From a stop either key backs up straight away. Gamepad driving inputs work the same way, including **B** for reverse.

**P** ends the drive: the car brakes to a stop in its lane and waits for you. Press it again for ordinary hands-free driving. **T** starts the Qanat Quartier tour. **Delete** puts the car on the nearest lane, **Shift-Delete** returns to the last numbered start or the launch start and **0–9** jump to the numbered starts. Each ends the Isola drive.

## Record the drive

Allow **305 seconds** for the default drive, including about 13 seconds stationary. Traffic affects arrival time. Allow 330 seconds for the slower traffic case measured below. These times are simulation seconds.

```sh
pearl="./The Pearl Qatar.app/Contents/MacOS/Pearl"
"$pearl" --causeway --time 12 --shot bridge.png
"$pearl" --causeway --time 140 --benchmark 120 --fps 30
"$pearl" --causeway --video isola.mp4 --audio isola.wav --seconds 305 --fps 30
```

The movie and 48 kHz stereo WAV are separate files. For a [shot manifest](Capture.md), pass `--causeway` on the command line with `--shots`. Each line restarts the drive and advances to its own `--time`. The route supplies the starting pose, so omit `--pose` and `--tour`.

## Route and checks

The driver reads the final outbound segment of way 251205918, the 118 m bridge on 251205915 and all 1,926.8 m of 151514601 up to turning circle 1643270449. The map stores these ways in the opposite direction to the drive. The outbound lane centre lies 1.55 m to the right of the centreline.

`causeway::Drive::start` resets Motion once per departure. At 120 Hz, `step` reads the car and traffic, aims ahead along the lane and returns steering, throttle and brake inputs. Target speed eases from 27 to 18 km/h on the final approach. The driver leaves extra room for other vehicles to clear the turning area and brakes using current speed and distance to the end.

On Linux, run `bash tests/check-causeway.sh` from the source root. The portable test suite discovers the same script. It uses the shipped map, traffic, parked cars and world fixtures. It measures progress and all four body corners against the road, checks bridge height and deck sound, and exercises takeover, reverse, restart and a 15-second hold.

| Hostman traffic | Time to hold | Distance driven | Minimum lane margin | Minimum vehicle gap | Impacts |
| --- | ---: | ---: | ---: | ---: | ---: |
| Default | 291.84 s | 2,062.5 m | 0.417 m | 0.880 m | 0 |
| Seed 2 | 317.13 s | 2,062.6 m | 0.420 m | 1.104 m | 0 |

The default car stopped at (3266.38, −413.22) in map metres, with the front bumper about 0.86 m before the end of the lane. The portable test measures the simulated drive and sound inputs. Keyboard events, rendered views and encoded files require the native app.

## Turning back

After the car stops, steer in either direction and accelerate gently to take over. Use the 38.6 m [turning area](TurningCircle.md) to come back along the causeway. The road surface query recognises the surfaced head and the two tangent entry curves. A different map must include both the correct approach and turning node to enable this surface.

The real-map check drives two slow U-turns from the normal arrival point with steering and pedal inputs. At 120 Hz, each half-turn took 7.61 seconds and covered 19.31 m. The centre and all four corners remained on the modelled asphalt throughout. This check uses an empty turning area. The two full approach runs use normal traffic.
