# Player interlock: Cruiser and one traffic car

Two-party stand-off between the standing Cruiser (autopilot) and one traffic car, each waiting on the other for good.
Code: `src/PlayerInterlock.inl` (members of `Motion::Impl`), wired into `backRoom` and `unlockBack` in
`src/Motion.cpp` by a three-hunk hook. Check: `tests/check-playerinterlock.sh` (Linux, needs the hook applied).

## Case
Key 6, seed 12345, frozen trunk a09f697: from t939 to 1860 the Cruiser stood on its lane next to a car on a kinked
turn connector, 921 s standing, 6658.4 m.

First incorrect decision (120 Hz trace): at t938.28 the Cruiser lost the turning car as its leader (the car's body had
left the lane corridor while its rear was still to swing across) and moved up 1.3 m. The car's next connector starts
60 degrees off the previous one; as it rotated onto it, its rear corner came to rest 0.246 m from the Cruiser's nose.
From then on:

- the car is inside the Cruiser's 0.25 m contact bubble (`collide`, stun) and its own corridor holds the Cruiser;
- the Cruiser holds the car as leader at gap 0;
- the pass (`sideLockCheck`) needs the car's sweep to clear by 0.3 m, and the car is already closer;
- the checked withdrawal (`unlockBack` -> `backRoom`) inflates every reverse pose by 0.3 m, so the first 0.25 m
  step is refused, although backing along the car's own path opens the real gap (0.246, 0.246, 0.92, 1.33 m).

## Change
1. `openingBackStep`: in `backRoom` with the Cruiser as partner, a reverse step may overlap the 0.3 m cushion
   around the Cruiser only when the Cruiser stands and waits on this car, the car waits on the Cruiser and stands,
   the real bodies are more than 0.05 m apart, the step is within the first 0.5 m, and the real gap sampled every
   0.125 m along the car's own reverse path never drops below the present gap. Every other car keeps the full
   cushion. The runtime per-step reverse check (0.1 m), `sweptBlocker` and the Cruiser's contact stop are unchanged.
2. `openedEnough`: a withdrawal that began inside the cushion continues until the car also clears the Cruiser's
   planned path by 0.8 m laterally (pure pursuit drifts off the sampled path; with only 0.3 m the Cruiser crept
   forward and closed on the car's swung rear again). Withdrawals starting at 0.3 m or more are unchanged.
3. `holdForCruiser`: such a withdrawal arms the existing hold (`giveWay` 4 s after the car stands, `yieldTo` the
   Cruiser), because the car's wait edge can drop while it reverses. The Cruiser goes past only while its own sweep
   clears the car by 0.4 m (`sideLock`).

No despawn, teleport, timeout, contact suppression or route choice. The car moves only by its own 1 m/s reverse creep
on its own lane. Car-to-car withdrawals (`k >= 0`) are untouched. Manual driving is unaffected.

## Result (Hostman Linux, -O3, full scenery and fixtures, endurance.sh)
| drive | baseline | with hook |
|---|---|---|
| 6-1-12345 | 6658.4 m, 921.0 s stand to end | 13384.1 m, 0 impacts, longest stop 11.0 s (released t950) |
| 6-1-3201 | 13148.7 m | 13148.7 m (identical) |
| G-1-3201 | 15573.1 m | 15573.1 m (identical) |
| G-1-12345 | 11078.0 m, 525.6 s stand | 11078.0 m (identical; a different issue) |
| 9-1-3201, 9-1-12345 | 14621.0, 14685.4 m | identical |
| 7-1-3201, 7-1-12345 | 13222.3, 13296.0 m | identical |

0 fixture contacts and 0 off-road throughout.


## Second case: turning car at the Cruiser's corner (key 6, seed 3201)
Native ARM capture at e72e48d, 120 Hz, density 1 (log `rc23mac/holdSix32/motion-arm/6-3201.log`, 40 Hz samples).
At t745 car 958 left lane 1302 onto its left turn 8501 across the Cruiser's front at 6.2 m/s, braked at -9.5 and stood at
s 1.5772 (t747). The Cruiser rolled up on lane 1301 and stood at t748 (-2501.30,180.29, yaw -177.87), next 8504. From
t750 the wait is a closed two-party cycle: 958 waits on the Cruiser (leader -1, gap 0 in its corridor), the Cruiser
waits on 958 (leader 958, gap 1.0). It held 482 s to the end of the run.

Measured at the captured poses (snapshot replay on the real map, `six::decisions`):
- real body gap 0.305 m, just outside the 0.3 m planning cushion;
- the Cruiser's pass needs its sweep to clear the car by 0.35 m (0.4 m for the held pass), so it never starts;
- `unlockBack` cannot withdraw 958: reversing along its own turn swings the body to 0.032 m of the Cruiser within
  0.33 m (0.025 m samples: 0.284, 0.263 ... 0.032, then 0.264 ... 0.035 at 0.70 m), below both the 0.3 m planning
  cushion and the 0.1 m runtime reverse check; `backRoom` returns 0. Withdrawal is the wrong tool here and is not
  extended;
- the Cruiser's own planned sweep clears 958 by 0.304 m at worst (d 0.25 to 0.5 m), 0.323 at 0.75 m, 0.459 at 1 m and
  keeps opening.

## Change (opening pass)
`openingPass` grants the Cruiser the pass past the standing car only when the Cruiser stands held 3 s or more and
waits on the car, the car stands (idle 2 s, not withdrawing, not giving way, no pass) with the Cruiser as its leader
and waiting on it, the Cruiser's wait cycle is exactly two, the real bodies are at least the 0.3 m cushion apart, and
`passOpens`: over the whole planned sweep, interpolated every 0.05 m between footprints (position and heading), the
real gap never drops below 0.3 m and from 1 m on never below the normal 0.4 m pass margin. While that pass runs,
`brakeForTraffic` skips the 0.55 m corner allowance for that car only while `passOpens` still holds from the present
pose. The pass keep check (0.25 m) and every other brake, contact and sweep check stay. No thresholds are changed for
any other driver; no body is moved, shrunk or warped; no timer, id, route or coordinate is involved.

Hook (`hook.patch` in the job output, two lines in `src/Motion.cpp`): the grant after the existing pass grant in
`autopilot`, and the `passOpens` exception on the 0.55 m clause in `brakeForTraffic`.

## Replay (`bash tests/check-playerinterlock.sh`, Hostman Linux)
Restores 958 and every logged neighbour at t760 (stable lock) and t748 (Cruiser still rolling at 0.55 m/s), steps real
traffic 40 s at 120 Hz and measures real rectangles at both ends and the midpoint of every substep. Builds twice in
scratch copies: with the hook and with it removed (control). `PLAYERINTERLOCK_HOOK=hook.patch` applies it to the
scratch copies when `src/Motion.cpp` lacks it.

| build | 958 out (6 m) | Cruiser 6 m | min gap Cruiser-car | car-car | max step | Cruiser braking | hits |
|---|---|---|---|---|---|---|---|
| control t760 | never | never | 0.305 m | 4.25 m | 0.072 m | 0 | 0 |
| control t748 | never | never | 0.303 m | 2.05 m | 0.078 m | 4.93 | 0 |
| hook t760 | 3.07 s | 1.83 s | 0.302 m | 1.26 m | 0.072 m | 5.56 | 0 |
| hook t748 | 5.98 s | 4.79 s | 0.301 m | 1.09 m | 0.075 m | 4.93 | 0 |

Car braking peaks at the captured -9.5 cap in every build: 974 (control) and 958 yielding to car 932 about 15 m past
the Cruiser (hook), ordinary car-to-car yields, not the Cruiser. Negative controls refuse the grant for a moving
Cruiser, a hold under 3 s, a moving car, a car not waiting on the Cruiser, a withdrawing car, a car moved 0.08 m into
the cushion, a car 1.5 m ahead in the sweep and a third party in the cycle. The original withdrawal controls stay green.

## Exact replay (seed 3201, t753, unrounded)
The two snapshots above are rounded to the log's 2 to 5 decimals. The unrounded Mac capture
(`rc23mac/corner33/motion-arm/6-3201.log`, "corner gap" and "npc q") has the Cruiser at (-2501.295166016,
180.288543701), yaw -3.1044893265 rad, steer 0.0082073379, and 958 at (-2497.403076172, 178.051589966), yaw
1.0316234827. Real gap there is 0.29999995 m on the Mac (ARM) and 0.30000019 m on Linux x86-64; the sweep dips to
0.299067 m at +0.5 m and opens to 0.455 m at +1 m. The strict 0.3 m test refused it and the full Mac run held 482 s.

`passOpens` now allows `kSlack` = 2 mm on the 0.3 m opening margin only: the present gap and every sweep sample
before 1 m must be at least 0.298 m. The 0.4 m margin from 1 m on, every `openingPass` condition, the reverse-step
cushion, the body and contact checks and the hook are unchanged.

| check (Hostman Linux, `tests/check-playerinterlock.sh`) | result |
|---|---|
| hook t753x replay | 958 out 3.03 s, Cruiser 6 m 1.82 s, min real gap 0.2973 m at any substep (floor 0.297), car-car 1.06 m, hits 0 |
| control t753x (no hook) | lock holds 40 s, min gap 0.3000 m |
| t760 / t748 (old 0.29 m floor) | unchanged: 0.3021 / 0.3005 m, released; control holds |
| 958 moved 3.5 mm closer (present 0.2964 m) | refused |
| 958 moved to present 0.2983 m (sweep dips past the slack) | refused |
| sweep cut before 1 m (never opens to 0.4 m) | refused |
