# Opposing turns at a split street

Both queues formed where two one-way arms meet a two-way street. The
right turns have separate centrelines. Their cars still need some of the
same space as their bodies rotate. The driver on one side had already
stopped for the other. The moving driver's lane search lost sight of
that body for several decisions. By the time the ordinary pair brake
held both cars, neither could pass or start backing up.

## What the two replays showed

* **V on ARM64.** Car 758 was waiting on lane 3283 for turn 12127.
  Car 773 on 12128 briefly saw 758 as its leader, then accelerated again
  as its heading changed. It stopped 5.27 m along the connector. The
  first 0.25 m withdrawal sample failed the 0.30 m planning margin in
  both directions. The Cruiser stopped behind 758 at 522.5 s.
* **Start 2 on Linux.** On Street 178, 855 was stationary 0.47 m into
  9941. Car 874 stopped 2.59 m into 9940. The planner could find a
  0.50 m withdrawal for 855, but its first physical step failed the
  0.10 m reverse clearance. The Cruiser arrived at 1233.6 s. Extending
  the wait could never create that initial space.

## Decision

`OpposingTurns.inl` is private to `Motion::Impl`. At least one car must
be on a connector. Both right turns must share a node, use opposite
directions of the same two-way edge and have one-way arms on the other
side. Roundabouts are excluded. On an approach, the car's chosen
connector identifies its intended movement, including after a retreat.

* In `brakeForPair`, a stationary opponent waiting for this driver can
  trigger the existing turn forecast immediately. The older exit-queue
  condition still applies elsewhere. The cars must face each other and
  the forecast must predict overlap. It follows the arriving driver's
  chosen path through the next decision, braking and heading relaxation,
  with the existing 0.15 m margin. On Street 178 the risk was already
  present less than a second after the opponent stopped.
* In `meetingStep`, keep the 0.125 m sweep used for two occupied
  connectors when one of these drivers is still on the approach. With
  earlier braking alone, half-metre samples missed a corner of 758 and
  accepted a 0.25 m withdrawal. The finer check required 0.50 m for
  773's prospective path. The existing pass, handover, reverse and
  per-step collision checks still decide every movement.

## Verification

The full drives used 120 Hz, density 1, the shipped map and world
colliders. The original V trace remained at 3,737.2 m through 1,320 s.
The original start 2 trace remained at 7,354.5 m through 1,860 s.

| Platform | Start | Seed | Replay (s) | Travel (m) | Longest stop (s) |
| --- | --- | ---: | ---: | ---: | ---: |
| ARM64 release settings | V | 12345 | 800 | 5,578.3 | 7.9 |
| Linux | 2 | 3201 | 1,450 | 8,249.5 | 2.4 |
| Linux control | V | 12345 | 800 | 5,486.9 | 0.2 |

All three recorded zero impacts, fixture contacts and time off road.
The Linux V control matched the baseline summary. The independent
fleet observer on start 2 measured 0.153 m minimum traffic separation
and 0.926 m minimum player separation, with no overlapping samples.

Run `bash tests/check-opposingturns.sh` for a short, isolated replay
of both decisions on the real graph. It exercises the approach corner,
clear braking space, moving traffic and unrelated waits. Both drivers
must reach their original exits. The test measures full-size rectangles
at ticks and midpoints, displacement and peak braking. The full Linux
journey uses `bash tools/measure/endurance.sh 1450 "3201" 1 2 "2"`.
The ARM64 replay uses the release world measurement binary with
`V 800 1 12345`. The two platforms produce different arrival sequences.
