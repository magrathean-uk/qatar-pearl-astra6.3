# Street 110 to the St Regis Marsa Arabia

Press **J** to drive to the hotel. Press it again to restart. The Land Cruiser
starts on Hayr Umm Al Shawaheen, crosses the paved circle on the eastbound
through lane and passes beneath the arch. It crosses the bridge between the
yellow kiosks, rounds the lower fountain and climbs to the eagle. After
passing the canopy it pulls in beside the island and holds the brake, leaving
the lane to the right for cars heading towards the exit.

Take over with the accelerator, brake, steering, handbrake or reverse. A tap
of **R** alone releases guidance. To back away from the stop, hold **S**
or **↓**. The gamepad uses the normal left stick, triggers and A/B buttons.

The drive keeps the selected camera. As the car reaches the top, the
driver looks up slightly at the falcon and left towards the canopy.
Dragging to look, using the right stick, centring the
view or changing camera cancels that glance for the rest of the drive.
Looking around leaves the car under guidance.

**P** ends the drive: the car brakes to a stop in its lane and waits for
you. Press it again for ordinary hands-free driving. **I** starts the Isola Dana crossing and **T** starts the Qanat tour.
**Delete** puts the car on the nearest lane, **Shift-Delete** returns to the last
numbered start or the launch start and **0–9** select the numbered starts.

## Capture

Use `--arrival` on the command line. For a [shot manifest](Capture.md),
put it before `--shots` and give each line its own `--time`. Each shot
starts a fresh drive. The route supplies the start, so omit `--pose`,
`--causeway` and `--tour`. The video and stereo WAV are separate files.

```sh
pearl="./The Pearl Qatar.app/Contents/MacOS/Pearl"
"$pearl" --arrival --time 33.6 --shot arch.png
"$pearl" --arrival --time 99.6 --shot eagle.png
"$pearl" --arrival --time 52 --benchmark 120 --fps 30
"$pearl" --arrival --video arrival.mp4 --audio arrival.wav --seconds 150 --fps 30
```

Allow 150 simulation seconds for a recording. Traffic affects every arrival
time. These are landmarks from a default Linux run with normal traffic.
Positions are the centre of the car at road level, in map metres.

| Place | Seconds | X | Y | Z | km/h |
| --- | ---: | ---: | ---: | ---: | ---: |
| Start | 0 | −1134.21 | 0 | −92.99 | 0 |
| Street 110 west junction | 19.58 | −1013.79 | 0 | −51.64 | 18.1 |
| Street 110 east junction | 28.46 | −972.64 | 0 | −38.40 | 17.1 |
| Under the arch | 33.60 | −952.01 | 0 | −32.32 | 14.6 |
| First kiosks | 42.53 | −913.17 | 0 | −20.90 | 23.9 |
| Bridge crest | 52.12 | −843.64 | 2.73 | 2.08 | 27.9 |
| Bridge landing | 65.80 | −753.03 | 0 | 32.29 | 15.6 |
| Lower fountain | 72.93 | −728.40 | 1.24 | 49.39 | 15.9 |
| Climbing bend | 84.13 | −680.80 | 6.32 | 68.61 | 17.3 |
| Q5256 | 89.43 | −658.02 | 8.90 | 59.14 | 15.9 |
| Q5268 | 94.39 | −640.62 | 11.03 | 51.22 | 13.2 |
| Q5288 | 99.64 | −624.16 | 12.45 | 60.39 | 12.4 |
| Q5296 | 102.13 | −619.39 | 12.45 | 67.06 | 11.7 |
| Canopy | 108.43 | −607.38 | 12.45 | 81.42 | 11.6 |
| Q5331 bearing | 114.28 | −598.28 | 12.45 | 67.88 | 8.6 |
| Brake held | 117.83 | −599.38 | 12.45 | 65.01 | 0 |

## Route fit

The arrival checks the mapped street, plaza, passage under 489870262, paired
bridge, graded ways and hotel footprint before enabling J. A missing route
leaves free drive alone. An explicit `--arrival` reports an error.

Between 28 and 13 m before the first plaza junction, the pilot aims 40 cm
closer to the median to pass the [walking gardener](MarsaCrew.md). It returns
to the mapped line before the ladder. The full body remains in the same lane.

The starting point near Q4962 is about a metre south of the filmed eye on
the centre of the simulated lane, facing 105.37°. At Q5258 the measured eye
would be just 0.72 m from the opposing lane centre. The LC300 stays further
right through this bend. Q5340 lies only 1.18 m from the centre of the exit
onto 1115136741. The car stops around the Q5334 bearing, 7.32 m from that
exit centre, facing −21.43°. Its left side clears the island kerb by 0.31 m.
In trials at the next two bearings cars sometimes queued at the exit.

`arrival::Drive::start` places the player once. At 120 Hz, `step` reads
the current pose and traffic, aims from the rear axle and returns steering,
throttle and brake. The road supplies the grade. The driver anticipates
crossing traffic and adjusts pedal pressure for the climb and distance to
the stop. [RegisDrive.md](RegisDrive.md) describes the flared surface.

## Portable check

Run `bash tests/check-arrivaldrive.sh` on Linux. It uses the shipped map,
real road barriers, world fixtures, parked cars and normal moving traffic.
The five runs use the default seed and seeds 3, 6, 7 and 17. They check
the whole route, the four body corners, passing traffic, bridge sound,
takeover, reverse, restart, capture options and a 30-second brake hold.

Hostman also ran 512 traffic patterns on the widened approach. All reached
the stop in 116.93 to 126.50 seconds without an impact or fixture contact.
The narrowest measured gap to moving traffic was 0.202 m. A moving car passed the stationary Cruiser on the right. The
default run travelled 597.69 m, peaked at 28.52 km/h and slowed to rest
with at most 0.138 g of braking on the final arc. These checks measure
the simulation. Window events, rendering and file encoding use the native app.

## Queue replays

`bash tests/check-arrivalqueue.sh` covers the cars the pilot has to give way
to. It first drives seeds 116351795, 608723301, 659870306, 600161220 and
144171462 as found, with every route, clearance, comfort, timing and hold
check. Traffic changes since 1ef2825 moved the crossing cars away, so those
drives only report any encounter they happen to meet.

The encounters are then replayed from
[ArrivalQueueReplay.inl](../tests/ArrivalQueueReplay.inl). Each was recorded on
Linux at 1ef2825 three seconds before the old witness found its car. When the
Cruiser reaches the recorded odometer, the test clears a 20 to 30 m scene and
places the recorded cars. No other car may enter that scene until the witness
has cleared. Each car keeps its recorded turn at the listed forks. Everything
else uses the present Motion code, including the pilot and every yield. Each
replay is a complete drive with all the usual checks. Only the placed car can
become the witness.

| Encounter | Seed | Placed cars | Gap at 1ef2825 | Replay gap |
| --- | ---: | --- | ---: | ---: |
| Street 110 crossing by 6273 | 116351795 | 3 | 2.834 m | 2.574 m |
| Street 110 crossing by 6273 | 608723301 | 43 | 1.495 m | 1.525 m |
| Street 110 crossing by 6273 | 659870306 | 46 | 1.336 m | 1.370 m |
| Uphill left turn by 11722 | 600161220 | 79, 74 | 1.302 m | 1.317 m |
| Court exit past the entry | 144171462 | 89, 84, 86 | 0.181 m | 0.189 m |

Each car has to drive through its connector. A crossing must clear between
0.35 and 6 m, and the court pair between 0.15 and 2 m. The negative controls
clear the same scenes without placing anything; neither witness fires. When
car 3 instead takes 6272 into the Cruiser's lane, the random draw that broke
the old fixture, it is not counted as a crossing. The test unit includes
Motion.cpp and is built with `-fno-access-control`. Hostman runs it in
about 73 s.
