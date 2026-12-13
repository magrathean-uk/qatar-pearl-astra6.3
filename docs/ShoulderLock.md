# Shoulder lock

Linux full-geometry endurance, start 5, seed 3201, density 1, 120 Hz, at
46a3a82. From 1491 s the hands-free Cruiser stood on lane 661 at
1838.47,1227.94 and car 1939 stood 0.87 m into tight connector 6977 (from lane
660 to 5087, node 364) beside it, facing the other way, until the 1,860 s end.
Each held the other (cycle 2); a queue of four on lane 658 later formed behind
the car.

## What the replay showed

* The car braked at 9.5 m/s2 into its turn as the Cruiser drew alongside and
  stopped 0.016 m from the Cruiser's body, facing -94 degrees against the
  Cruiser's 111.5. Its turn meets the Cruiser at every margin, and the
  Cruiser's sweep meets the car, so no pass applies.
* unlockBack's approach branch did plan the right fix every decision:
  backRoom returned a 0.25 m withdrawal whose end pose clears the Cruiser's
  sweep by 0.4 m, with nothing behind the car.
* The per-step reverse check in stepTraffic then refused the very first
  0.0083 m step. Its box is the car body plus 0.1 m, and reverseClear (called
  with no planning allowance) refuses any overlap with the Cruiser. The two
  stood 0.016 m apart, so the box met the Cruiser by 0.114 m. The step was
  dropped, backLeft cleared, the plan was made again at the next decision and
  refused again, for good. The step itself moves the car away: the gap grows
  by about 0.004 m per step.
* ExitOverlap (exitBackStep) already lets such a step through when the body in
  the box is a stopped traffic partner; nothing covered the standing Cruiser.

## Decision

`ShoulderLock.inl` (decision and box geometry in `ShoulderLock.hpp`) adds
`shoulderBackStep`, a third way past the per-step reverse check, used only
when reverseClear and exitBackStep both refuse. A step of a planned withdrawal
goes when all of these hold:

* the Cruiser is hands-free (a predicted sweep exists) and stands (under
  0.05 m/s), and its wait edge is this car;
* the car stands on a junction connector and its wait edge is the Cruiser;
* the Cruiser is beside or facing it (sideBy or headOn);
* no other traffic body meets the step's 0.1 m box;
* the bodies stay apart after the step and no closer than now (1e-4 m float
  allowance, as exitBackStep).

The swept per-step check against every car (sweptBlocker) still runs after it.
The plan itself (backRoom, 0.4 m sweep clearance), collision margins, passes
and manual driving (no sweep) are unchanged.

## Hooks (src/Motion.cpp)

* `#include "ShoulderLock.hpp"` after `TurnStand.hpp`.
* `#include "ShoulderLock.inl"` after `MergePocket.inl` inside Impl.
* In stepTraffic's reverse step, `&& !shoulderBackStep(int(i), next, yaw, h)`
  joins the reverseClear and exitBackStep refusals.

## Verification

Linux Hostman, endurance.sh flags and world fixtures, 1,860 s, density 1:

* Start 5, seed 3201: 11,855.6 m and a 368.7 s final stop before;
  14,614.5 m, longest stop 3.9 s, 0 impacts, 0 contacts, 0 s off road after.
  The rule let 9 steps through, all car 1939 at 1491.47 to 1491.54 s, the gap
  growing 0.016 m to 0.049 m; from there the ordinary check passed. The
  Cruiser moved off at 1492 s.
* The other 23 drives (starts 0 to 9, V and G, seeds 3201 and 12345) match the
  46a3a82 baseline exactly in metres, stops and impacts.
* `bash tests/check-shoulderlock.sh --adjacent`: the decision table, the
  witnessed geometry, ExitOverlap, TurnStand, ShortCrossing, OpposingTurns
  and the route queue and pair clearance drives pass.
