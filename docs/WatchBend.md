# BrakeWatch on two neighbouring short doglegs

Fix in `src/BrakeWatch.inl` (see docs/BrakeWatch.md). Tests:
`tests/check-watchbend.sh` (`tests/WatchBendTest.cpp`) and, for its scope,
`tests/check-watchscope.sh` (`tests/WatchScopeTest.cpp`). No Motion.cpp change.

## Regression

`tests/check-lanepinch.sh` and `tests/check-pinchbend.sh` (the G 7 paired
dogleg, docs/LanePinch.md) passed at 06ad519 (4.700 s, 0.2959 m, no
recovery). From 0c704d1 (BrakeWatch) they failed "clear without a pass or
withdrawal" (9.283 s, then 9.717 s at 1932927).

## Cause (measured, staged trace of the replay)

The leading car (id 2) approaches its 2.5 m tight connector at about 2 m/s.
The follower (id 1) stands about 2.2 m back on the parallel lane, facing
the approach (yaw 1.227). BrakeWatch's fine walk across the leader's dogleg
reaches a sample 1.25 m ahead where the corridor tangent has swung to 1.734
or 2.037 rad (0.5-0.8 rad off the approach). There the two-axis corridor
envelope (`brakeWatchHit`) reported the follower; no coarse sample did, so
BrakeWatch set gap 0.25 m, then 0. The leader braked at -9.5 and stopped
at s 34.42, the follower held for it, and the pair stood until a pass
started at 3.5 s.

The envelope tests only the corridor's own two axes and projects the other
body onto them, so a body turned 0.5 rad and more against the corridor is
reported inside the projected corner region. A full box test (all four
axes) of the leader's body at that sample, turned to the corridor heading
or to its present heading, with the same 0.1 m / 0.25 m margins, does not
overlap the follower at the first hit (and not at all without margins).
So: BrakeWatch mistook a body the actual curved sweep never touches.
The second hypothesis (a forced stop that cannot see an escape) is a
consequence, not a separate cause: removing the false hit restores the
06ad519 behaviour.

## Rule

Inside the scope below, a fine BrakeWatch hit stands only if, in addition to the envelope, the
driver's box (half sizes plus 0.1 m along, 0.25 m across, as in the
envelope) overlaps the body when placed at the fine sample with the
heading it really has there: the traffic heading filter (time constant
0.10 s, Motion step) run along the fine walk from the present heading at
the present speed. A slowing driver lags less, so the box turns further
with the corridor; at a crawl it is the corridor heading itself. Outside the
scope the envelope alone stands, exactly as before the fix. Everything else
is unchanged: sharp intervals, near stretch, unseen
bodies only, side lock, deck, gap and leader speed formulas, the coarse scan
and every other guard.

## Scope

At 4f76541 the box confirmation applied at every sharp bend. That was too
broad: `check-passhold.sh` (the stale-holder release) and
`check-routequeue.sh` (key 2: 42.8 s stop, 2,944.9 m of 3,000 m) failed,
because ordinary bends changed decisions and the recorded drives diverged.
A staged trace of the routequeue drives found the box dropping hits with the
neighbour up to 35 m ahead of the driver.

The confirmation now applies only when all of these hold (`watchScope`,
`doglegPair`); the fine sample must also lie in a coarse interval of the
driver's own half of the pair:

- Driver and body are traffic cars: not the player as driver or body, not a
  pedestrian, not a look-ahead ghost.
- Each car is on its connector or on the lane leading into it
  (`watchConn`), keeps its lane (`lat == latTarget`, the driver's corridor
  at its own `lat`) and is not backing off (`backLeft`).
- The two connectors carry lanePinch's connector data: both tight, neither
  a ring, each no longer than its car, distinct exit lanes of one edge.
- They leave neighbouring lanes (`laneIdx` differs by 1) of one edge at one
  node. Opposing flows (another entry edge) are out.
- Entry and exit axes of each, and entry and exit axes of one against the
  other, are within `kScopeAxis` = 0.20 rad: a sideways shift, not a turn.
  The G 7 pair measures 0.006 rad in-out and 0.001 rad between neighbours.
- Neither crosses the other's trajectory: the lateral order is the same at
  both ends and no centreline segments intersect.
- The neighbour's centre is not ahead of the driver's along the pair's entry
  axis. Beside or behind, only the driver's swinging side can reach it, and
  the turned box models that. A neighbour ahead has a rear the driver's nose
  can meet, the case BrakeWatch exists for (car 641 behind car 578).

No timing, id, coordinate or road special case. The stock unseen-body scan,
side lock, deck, gap and leader speed formulas and thresholds are unchanged.

`WatchScopeTest` (Linux):
- The G 7 pair is in scope both ways. Breaking one condition at a time on
  a copy of it (not tight, ring, longer than the car, same exit, exits on
  different roads, other node, entry lanes not neighbours, opposing entry,
  exit turned 0.25 rad, neighbour turned ±0.25 rad, exit swapped across)
  takes it out; turned 0.10 rad stays in.
- Census of the map: 1,732 ordered neighbour-lane connector pairs, 140 in
  scope; out: 1,424 not tight, 96 longer than the car, 54 same exit, 18 exits
  on other roads.
- A corner pose (envelope reports it, no coarse sample sees it, the turned
  box never touches it) behind the driver is dropped on the G 7 pair and
  still named with the player driving, a ghost body, a lane-shifting
  neighbour, a neighbour on a through lane, ordinary tight turns, crossing
  turns, turns into one exit lane and an opposing flow; a pose ahead of the
  driver on the G 7 pair is named. A gentle through connector has no sharp
  interval, so BrakeWatch does not run there at all.
- `watchScope`: neighbour 3 m or 0.1 m behind in, 0.1 m or 3 m ahead out;
  player driver, player or pedestrian body and a neighbour backing off out.

Linux runs on the scoped change: watchscope, watchbend, lanepinch, pinchbend,
passhold, brakewatch, tightwatch and routequeue all exit 0. Routequeue key 2
3,320.9 m, longest stop 6.0 s; key 7 8,852.1 m, 6.8 s (stock 5100e13:
3,350.2 m, 7.4 s; 8,813.1 m, 2.6 s).

## Evidence

Mac smoke, staged copy: lane pinch 5.425 s, gap 0.2959 m, no recovery,
diverge unchanged. Linux results are in the job result.

`WatchBendTest`:
- Replays the dogleg pair from the LanePinch start. The envelope-only hard
  case (fine envelope meets the follower, no coarse sample does) occurs on
  63 ticks; the leader never names the follower; both exit without a pass
  or withdrawal.
- Adjacent negatives at the first hard-case pose: the follower moved 0-1.5 m
  along and 0.2-1.6 m across towards the leader, stalled and at 1 m/s.
  Every position where the leader's own path, swept bare at the corridor
  heading (`sweepClear`, margin 0, 0.125 m), touches the follower (62) is
  found by `evalDrv`; 16 of them only by BrakeWatch.
