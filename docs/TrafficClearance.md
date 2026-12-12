# Traffic clearance on bends and merges

The regression is the normal Qanat start, including the right turn into way 618352038. On the
original build the driver reported an empty road at 291.367 s while the front corner hit car
362 on the opposite lane. The same problem occurred on Gewan's two-way service loop 548147990.
The player followed a curve with the rear axle. The traffic check placed the whole car parallel
to a lane sample. The nose can reach almost four metres ahead of the rear axle and swing across
the other lane even when those lane samples are clear.

## Driver decisions

* Predict the Cruiser's oriented footprint at quarter-metre intervals from the actual rear axle,
  wheel angle and pursuit target. Apply steering rate and speed-dependent lock along the route
  selected by the existing driver. Look ahead at least 20 m, further at speed for braking.
* Before giving way, check the opposing car's approach and chosen turn against that sweep.
  Leave space before the bend. Once committed to crossing, avoid reserving a distant space
  behind a car already in the junction. Existing junction priority and queue decisions remain.
* Check a stopped car where it stands, including its rear corners. For moving traffic at a
  merge compare simultaneous positions along each route for the next second. The forecast
  assumes constant longitudinal speeds for that second and is renewed on each driver update.
  Compare road heights with the 1.3 m tolerance used for vehicle contact.
* The smaller acceleration wins. Reserve 0.22 s for pedal and decision delay and 0.8 m at
  rest, using the existing controls. Yield reason 6 in debugState identifies this check.
  Validate an alongside pass against the driven sweep even if the lane corridor would allow it.
* An opposing driver already stationary in the predicted path can use the existing 1 m/s
  reverse manoeuvre, up to 6 m on its own route, to find a waiting place clear of the turn.
  Check the space behind and the player's actual position before requesting the manoeuvre.

These changes are private to Motion.cpp. The public API, manual controls, steering commands,
route choice, geometry, vehicle population, contact solver and statistics are unchanged.

## Reproduction

Run `bash tests/check-meet.sh` on Linux. This drives 300 s from the shipped first start at the
default seed and density using the real 120 Hz step. It checks for an opposing encounter,
full-size body separation, travel past the bend, standstill duration and hits. Against the
original Motion.cpp at ffe196b the test fails with three hits and zero measured clearance.

For the full comparison, use the same world fixtures as the app and keep the per-start logs
with debugState at first contact and after eight seconds stationary.

```sh
export PEARL_TRACES="$PWD/result"
bash tools/measure/endurance.sh 1200 '12345' '0 1' 20
bash tools/measure/endurance.sh 600 '451 3201' '1' 20
```
