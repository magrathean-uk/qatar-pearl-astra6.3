# BrakeWatch on two neighbouring short doglegs

Fix in `src/BrakeWatch.inl` (see docs/BrakeWatch.md). Test:
`tests/check-watchbend.sh` (`tests/WatchBendTest.cpp`). No Motion.cpp change.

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

A fine BrakeWatch hit stands only if, in addition to the envelope, the
driver's box (half sizes plus 0.1 m along, 0.25 m across, as in the
envelope) overlaps the body when placed at the fine sample with the
heading it really has there: the traffic heading filter (time constant
0.10 s, Motion step) run along the fine walk from the present heading at
the present speed. A slowing driver lags less, so the box turns further
with the corridor; at a crawl it is the corridor heading itself. The player
(`d.self == cars.size()`) steers by its own model and keeps the envelope
alone. Everything else is unchanged: sharp intervals, near stretch, unseen
bodies only, side lock, deck, gap and leader speed formulas, the coarse scan
and every other guard.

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
