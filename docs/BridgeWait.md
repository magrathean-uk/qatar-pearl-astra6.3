# Three-way standstill by the Floresta water bridge

Linux capture on 864b553, `check-noseclear` key 4 seed 2011 (`pearl-drive.dAkffBCR/4-1-2011.log`, 40 Hz from 586 to 622 s). From 602.8 s to the end of the 930 s run the Cruiser stood at 1293.89,205.33 (323.8 s slow, 4555.6 m):

| Driver | Where | Waits for | Measured on the captured bodies |
| --- | --- | --- | --- |
| 759 | bridge lane 772 s 2.41 of 4.91, next left 7282 | Cruiser (why 107284) | the Cruiser's body lies in 7282's arc from 2.5 to 8.5 m (no margin) |
| 738 | left turn 7278 s 0.85 of 10.48 | 759 (car-following, gap 1.0) | 759's rear corner lies in 7278's arc 2.0 to 5.5 m on, 0.31 m deep |
| Cruiser | 775 s 24.34, 3 m past its line, next 7283 | 738 | its own sweep meets 738 2.0 m ahead |

All three edges are real: every waiter's path meets a body. 738's body does not block 759 (7282 clears it at 0.15 m), so the cycle was closed by one choice.

The bridge lanes 772 and 773 are 4.91 m, shorter than a car, so the junctions at both ends overlap. 759 entered 772 at 598.5 s and stood for its left turn 7282 (7284 occupied, then 738 approaching). Its rear stays across the start of 7278. At 602.1 s, 738 reached 773 at 6.4 m/s and drew the left turn 7278. `chooseClearTurn` runs exactly then to re-pick a blocked turn, but its test only rolls out an emergency stop (`forecastOverlap`, about 2 m at that speed); 759's corner stood just beyond it, so 7278 counted as clear. 738 turned in, stopped 1.0 m short of 759 inside the box, and the Cruiser, committed behind 738 (front 0.5 m from its line at 3.5 m/s), came to rest in 759's arc.

## Decision

`BridgeWait.inl` (included from `ThirdWait.inl`, inside `Motion::Impl`) adds `bridgeWaitArcHeld(car)`. The hook (`hook.patch`, Motion.cpp only) adds it to the `blocked` test in `chooseClearTurn`. A turn counts as blocked when its swept path from the stop line through the connector, plus the car's length and 3 m beyond (the `exitBlocked` reach, 0.15 m margin, 2.5 m grade separation), meets the body of a traffic car that:

- stands (under 0.3 m/s for 1.5 s, the `blocksBox` test),
- waits at a give-way (yielding, not backing), and
- stands across that arc (heading more than 60 deg off it, the `exitBlocked` test). A car lined up with the arc is a queue and stays with car-following.

`chooseClearTurn` then takes its existing least-turning alternative that passes all its tests, or keeps the drawn turn when none does. Nothing else changes: every give-way, room, exit sweep, conflict, following and pair-braking check still runs on the new turn. No thresholds, timers, reversal, ids, seeds, roads or coordinates are involved, and the Cruiser and manual driving are untouched (`chooseClearTurn` is traffic-only, once per lane arrival). The cost is one loop over the fleet per arrival, plus one walk only when a standing waiter is within reach.

## Replay

`bash tests/check-bridgewait.sh` (Linux; `BRIDGEWAIT_HOOK=hook.patch` applies the hook to scratch copies only) builds one probe twice in scratch copies, with and without the hook. The probe restores the 12 captured drivers at 602.100 s (state, yield, leader, why, gap, stun and braking rows) and the Cruiser at 18.23 km/h. It finds the paths by measured endpoints, replays 738's arrival choice with one `chooseClearTurn` call on the captured draw (7278), then steps 60 s at 120 Hz. Full rectangles are measured at both ends and the midpoint of every step.

Decisions (hook build): held at the capture. Clear for a moving 759, a fresh stop (1.0 s), a car not at a give-way, a withdrawing car, no 759, and the same waiter lined up on 7278's exit lane. Held when that waiter is turned across the exit lane. The spatial edge sits 0.47 m forward along 759's path: held 0.01 m before, clear at it, and the independent arc-to-body gap there is 0.154 m (the 0.15 m margin). 738's other turn 7277 is clear; `chooseClearTurn` takes it, and does so again with the fleet reordered.

Hostman, Linux, 14 Dec 2026:

| Build | 759 out | 738 out | Cruiser 30 m | Min gap key | Key to Cruiser | Step | Braking | Reverse | Hits |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Control (no hook) | never | never | never (stood 55.8 s of 60) | 0.983 m | 1.304 m | 0.115 m | 9.50 | 0 | 0 |
| Fix | 5.600 s | 1.617 s | 4.133 s (never stood) | 1.155 m | 1.155 m | 0.104 m | 9.50 | 0 | 0 |

There are no withdrawal ticks in either build. The 9.50 m/s^2 is 738's captured emergency stop (acc -9.5 at 602.1 s), the pair limit.

Regression on the same box with the hook applied: `check-thirdwait` (all four builds), `check-crosswait` and `check-noseclear` pass. In `check-noseclear`, key 4 seed 2011 now covers 6745.2 m in 900 s with a longest stop of 1.78 s, no hits, a 0.199 m player gap and a 0.167 m fleet gap. The other five drives are unchanged in kind, with no hits and no overlapping pairs.

## Short-link class (14 Dec 2026)

The hold is now limited to short, overlapping links like the bridge. It applies only when the arriving car's lane, and the lane the waiter stands on (or the lane its connector leaves), are each no longer than one standing car: `standingRoom(hl)`, the car's length plus 2.5 m. The bridge lanes are 4.91 m against 7.70 m (738) and 7.30 m (759). Geometry only: lane and car lengths, no places, ids or seeds. The arc test itself is unchanged and is kept as `bridgeWaitArcCrossed(c, shortWaiters)`; `bridgeWaitArcHeld` is the class gate plus that test.

Why: on key 7 seed 12345 the old rule held car 58 on an ordinary 14.25 m lane against a waiter on a 22.12 m lane at 25.8 s, which retimed the plain route into a 112.89 m/s^2 clamp on car 110 at 75.975 s (5 mm fleet gap). In `--routequeue` it also held car 90 on a 9.35 m lane against a waiter on a 36.34 m lane. Both are now outside the class.

The probe adds two ordinary-junction negative controls from those events (lanes found by a measured point and length): the arc still crosses the waiter (the old answer) but nothing holds. The exit-lane queue and across checks now run on the arc test alone, since 7278's exit lane is 111.16 m; a waiter across it is outside the class.

`bash tests/check-bridgeclass.sh --adjacent` (Linux; `NOSECLEAR=1` adds check-noseclear; without `--adjacent` only the fleet drive runs) on hostman, 14 Dec 2026:

- check-bridgewait fix build: every decision, the replay (759 out 5.600 s, 738 out 1.617 s, Cruiser 4.133 s, key gap 1.155 m, braking 9.50) and both negative controls pass.
- `--fleet 7 12345 300` with the motion limits: 2394.2 m, stop 2.58 s, fleet gap 0.231 m, peak braking 9.50 m/s^2 (was 112.89).
- check-routequeue: pass (key 2 3356.7 m, key 7 8558.0 m, braking 9.50).
- check-noseclear: pass; key 4 seed 2011 6743.6 m, longest stop 3.94 s.

Known, not from this change: the hook-free control build no longer reproduces the standstill on 436de0d (759, 738 and the Cruiser get out by 11.6 s), so check-bridgewait exits 1 on its control witness. The fix build's capture decisions still show the hold acting at the bridge.

## Three cells after BendRelief (14 Dec 2026)

BendRelief (src/BendRelief.inl) now unjams the hook-free replay by itself, so the
old two-build control no longer failed. `tests/check-bridgewait.sh` builds three
cells from scratch copies of src:

- **control**: hook removed and `-DPEARL_BENDRELIEF_ABLATE`. The old negative,
  unchanged: 738 keeps the blocked 7278, and 759, 738 and the Cruiser all still
  stand after 60 s (Cruiser stand 55.75 s, no contact).
- **relief**: hook removed, production BendRelief on. 738 still keeps 7278 and
  stands stuck (5.70 s, at least 4 s required) until relief crawls 759 forward
  (119 creep ticks, at least one required); 759 out 10.858 s, 738 10.217 s,
  Cruiser 30 m 11.592 s, all required under 20 s, with the same clearance,
  contact, step, reversal, withdrawal and 9.5 m/s^2 braking checks as the fix.
- **fix**: production with the hook. Every decision, edge, replay and
  ordinary-junction negative check unchanged (no creep ticks: relief takes no
  part in the guarded run).

Numbers match the lead's controlled ablation (bridgeDirect36.log: B off gives
the 55.75 s stand, B alone 10.858 / 10.217 / 11.592).
