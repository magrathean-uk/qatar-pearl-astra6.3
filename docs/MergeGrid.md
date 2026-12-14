# Merge grid: keep a slow car's exit open at node 261

Owner files: `src/MergeGrid.inl`, `tests/MergeGridTest.cpp`, `tests/check-mergegrid.sh`, `tests/GridHoldTest.cpp`,
`tests/check-gridhold.sh`. Test modes: `check` (probes and
witnesses), `check witness off|on key2|G [trace]`, `check drive <key> <seconds> <seed> off|on|scan`.
Integration: two lines in `src/Motion.cpp` (job `hook.patch`, base 1932927): `#include "MergeGrid.inl"` after
`PartnerGap.inl`, and `mergeGridHold(int(i), o);` right after `brakeForPair(int(i), o);` in `stepTraffic`.

## The junction
Node 261 (about -820,-478). Lanes 471 and 472 (edge 313, two lanes, heading 70 degrees) and 1207 (edge 969, heading 57
degrees) all end there. 1207 crosses 472 in its last metres and ends between the ends of 471 and 472. Connector 6583
(471 to 1189) swings 9 degrees right towards 472; 6584 (472) and 6585 (1207) both lead into 1190.

## The measured stalls (Linux, 120 Hz, density 1, world fixtures, base 1932927)
- Key G seed 3201: the Cruiser stood 44.6 s (ending 84.6 s) on 1207 behind 46 (472), which waited on 50 (1207, nose
  over the end of 471). Every car arriving on 471 (2, 22, 14, 18, 104) rolled up to its 2 m standstill gap behind 50
  and stopped inside 50's swept path; 50 had to wait on it, PartnerGap backed 50 0.3-0.5 m, the 471 car passed, 50 crept
  forward again and stopped for the next 471 car. 50 was starved for 45 s. (At 31f609d, before PartnerGap, the same lock
  never broke.)
- Key 2 seed 2011 (check-waitrecovery case 3): 82 stopped 0.03 m into 6583 waiting on 110; 110 then crept on 472 from
  s 29.9 to 32.8 and stood inside 82's sweep (82's sweep is blocked from 110 at s 31.25 even at zero margin). Stop
  42.1 s, 2614 m in 285 s (< 2800, gate fails).

Recorded sweep survey (tests/MergeGridTest.cpp prints the limit): 82's sweep clears a 472 car by 0.4 m up to s 30.25,
by 0.15 m up to s 30.75, by 0 m up to s 31.0. 50's sweep (1207 s 31.29) clears a 471 car by 0.4 m up to s 28.0, by
0.15 m up to s 28.5.

## Physical cause
The arriving car gains nothing from its last metres: the standing car is in its own way (it cannot pass it), so it must
stop before it anyway. Stopping inside the standing car's sweep turns that into a two-car lock that only the slow
withdrawal machinery (easeBack, PartnerGap, unlockBack) can break, a few tenths of a metre at a time.

## Rule (preventive give-way, no recovery change)
`mergeGridHold(self, o)` lowers the arriving car's acceleration so it stops where the other car's sweep still clears
it by the standard 0.15 m pass margin. All of these must hold:
- the arriving car is on an approach lane, moving forward, not backing, passing or giving way;
- the other car is slower than 0.5 m/s (standing or only starting off), not backing, on a different lane or connector
  whose junction node is the arriving car's next node, and not on the arriving car's connector;
- the arriving car cannot pass the other body with the 0.4 m skew pass margin (the standing car creeps back and forth by
  a few tenths, so the narrow 0.15 m test flips too late);
- the other car's sweep clears the arriving car where it is now, and stops clearing it within the arriving car's
  comfortable stopping reach (v^2/6 + 1 m) along its own lane;
- stopping 0.1 m short of that pose needs no more than 4.5 m/s^2; otherwise nothing changes.
It only lowers `o.acc` (and names the other car as leader when the car is not already yielding). Spacing, red lights,
`brakeForPair`, `sweptBlocker` per step, the reverse checks and all pass rules run unchanged on top. No ids, lanes,
places, seeds or start points appear in the rule. `mergeGridEnabled` (always true in the app) and the diagnostic counter
`mergeGridHolds` exist for the test.

## Evidence (Linux, hostman project pearl-mergegrid, base 1932927 + hook)
| drive | before | after |
|---|---|---|
| Gate G 180 s (key G, seed 3201) | 1429.2 m, longest stop 44.6 s ending 84.6 s, 0 hits | 1646.7 m, 26.0 s ending 71.9 s, 0 hits |
| key 2 seed 2011 285 s | 2614.1 m, 42.1 s ending 147.6 s, 0 hits | 2929.2 m, 16.9 s ending 156.4 s, 0 hits |

- check-waitrecovery: exit 0 with the hook (case 3 key 2/2011: 2929.2 m, stop 16.94 s, 0 hits, fleet gap 0.281 m,
  0 overlapping pair samples; all six cases 0 hits, 0 overlaps). At base the same script exits 123 (2614 m < 2800).
- check-meetproof: exit 0 (bend, merge, Al Safliya natural and replay and control all 1).
- `bash tests/check-mergegrid.sh`: unit checks on the recorded key 2 arrangement (hold acts at -2.2 m/s^2 naming 82;
  refused when switched off, other car moving, already inside the sweep, too fast to stop at 4.5 m/s^2, arriving car
  standing, arriving car on a connector, arriving car able to pass, other car backing), then the two natural drives with
  the hold off and on from the same binary (world fixtures, same seed and start): the hold must act, the Cruiser's
  longest stop must shrink by more than 5 s, 0 Cruiser hits, and every pair of traffic bodies within 15 m of the node must
  stay apart. Recorded run: G 100 s 44.6 s -> 26.0 s, 36 hold decisions, node minimum gap 0.290 -> 0.312 m; key 2 170 s
  42.1 s -> 16.9 s, 39 hold decisions, node minimum gap 0.774 -> 0.302 m; 0 hits in all four. The stop lengths and ends
  match the gate drives above to the 0.1 s. EXIT 0.

## Grid proof on the integrated tree (69ead98, Linux, hostman project pearl-gridproof)
After integration, WatchBend, ParallelPinch and the fleet rotation changed both natural drives: key 2 seed 2011 no longer
meets 82/110 at node 261 at all (no would-hold arrangement there in 285 s), and key G seed 3201 meets 2/50 at 31.20 s
but then queues differently. The old "longest stop shrinks by 5 s" test on the natural drives therefore measured a
different queue (G) or nothing (key 2): turnGrid32 failed it with G 34.1 -> 36.0 s and key 2 3.0 -> 3.0 s at 0 holds.
The original numbers above stay as recorded at 1932927.

`tests/check-mergegrid.sh` now runs three layers:
1. The unit probes (unchanged, all pass).
2. Controlled witnesses through real traffic updates (`Motion::step`, 30 s, spawning off, recorded neighbours and the
   Cruiser on autopilot at its recorded pose), hold off and on from the same binary:
   - key 2: the recorded kKey2 pose (seed 2011, 97.25 s): 110 on 472 at 2.4 m/s, 82 just stopped 0.03 m into 6583;
   - G: this tree's key G seed 3201 arrangement at 31.20 s (hold off, found by `check drive G 180 3201 scan`): 2 on 471
     s 26.67 at 4.29 m/s, 50 on 1207 s 31.32 stopping (0.44 m/s) with its nose over the end of 471; the same two cars as
     the original G stall.
   Off must show the incident (no hold, arriving car inside the waiting car's 0.15 m sweep and a two-car lock of at least
   5 s). On must brake (at most 4.5 m/s^2), never enter that sweep while the other car waits, and let it out at least 5 s
   sooner than off; the 5 s only counts against an off lock of 5 s or more, so it measures this incident in a fixed
   window, not a later queue or a shorter run. Both: bodies apart, no Cruiser hit.
3. Natural drives hold off and on: gate G (seed 3201, 180 s) and check-waitrecovery case 3 (key 2 seed 2011, 285 s).
   On must keep 0 Cruiser hits, all bodies apart (fleet and node), longest stop <= 30 s (the check-waitrecovery cap) and
   distance >= 2800 m (key 2, as check-waitrecovery) or no shorter than off (G). Off/on differences always print.

### Result on 69ead98: EXIT 1 (the hold itself, not the witness)
| witness (30 s) | off | on | off - on |
|---|---|---|---|
| key 2 110/82 | inside sweep 9.47 s, lock 7.32 s, 82 out at 14.77 s | 7 holds (hardest -2.34), inside 5.92 s, lock 5.73 s, out at 8.43 s | +3.55 s, +1.59 s, +6.34 s |
| G 2/50 | inside 14.32 s, lock 8.05 s, 50 out at 24.07 s | 10 holds (hardest -4.38), inside 14.13 s, lock 7.41 s, out at 24.20 s | +0.18 s, +0.64 s, -0.13 s |

Both off controls pass (genuine incursion and lock, min gaps 0.298/0.289 m, 0 hits). Both on cases brake but fail
"clear room"; G also fails the 5 s release. Traced causes (`check witness on key2|G trace` prints limit and need):
- G, bail-out cliff: the hold brakes 2 at 4.2-4.4 m/s^2 against a 0.1 m sampled limit; at 0.45 s the limit steps
  0.9 -> 0.7 m and the needed braking jumps 4.18 -> 5.75 m/s^2 > kMergeGridBrake, so the rule drops out entirely and 2
  goes back to +1.85 m/s^2 towards a standing car's sweep, enters it at 28.9 m and stops inside it (emergency brake by
  the other rules). A hold that can no longer stop smoothly should keep braking (at the cap or the pair brake), not
  release.
- key 2, release on start-off: 82 starts once 110 holds; at 0.50 s 82 passes kMergeGridSlow (0.59 m/s), the hold no
  longer applies and 110 accelerates (+0.83) while needing only 2.4-3.9 m/s^2; 82 then yields to 110 again at 0.40 m
  and 110 stops inside its sweep at -9.5 m/s^2. The slow test needs hysteresis (keep holding while the other car is
  pulling away from a standstill it was held for).
No overlap or hit in any case; the failure is lost progress (a lock the hold was meant to prevent), not contact.

| natural drive | off | on |
|---|---|---|
| G 3201 180 s | 1404.3 m, longest 41.2 s ending 107.2 s, node incursion 65.3 s, gaps 0.174 m, 0 hits | 1828.6 m, 36.0 s ending 75.9 s, 45.9 s, gaps 0.174 m, 0 hits, 37 holds: FAIL (stop > 30 s) |
| key 2 2011 285 s | 2928.8 m, 26.4 s ending 250.2 s, node incursion 5.1 s, fleet gap 0.272 m, 0 hits | 2925.0 m, 28.0 s ending 250.2 s, 5.1 s, fleet gap 0.004 m, 0 hits, 87 holds (none at node 261): pass |

Key 2 on passes the floors but its fleet gap falls from 0.272 to 0.004 m (holds at other junctions; still apart, not
located here). G's 36.0 s stop starts at 39.9 s with the Cruiser about 17 m from node 261, where 50 is starved again.

## Not covered / caveats
- The first car-on-car replays (scenes rebuilt from the logged poses without the rest of the fleet) did not reproduce the
  natural sequence (both resolved by existing rules in 10-15 s with and without the hold), so the before/after runs on the
  natural drives instead.
- Key G still has a 26 s stop at this node: 50 is now let out once a 471 car holds short, but 46 (472) and the Cruiser
  still queue behind it while the 471 stream continues. A further cut would mean giving 1207 priority over 471 generally,
  which is retiming and out of scope.
- The 0.4 m "cannot pass" test is deliberately generous; at other junctions it only ever stops a car earlier behind a
  slow car it could not pass anyway.

## Grid hold (committed hold and convergence-only eligibility)
Fixes the two failures traced above. No change to tests/MergeGridTest.cpp or tests/check-mergegrid.sh.

### Committed hold
A hold that has acted for a pair commits to it: owner (arriving car id), other car id, the owner's lane, the junction
node, start time, last refresh and the id counter at commit. While the commit is refreshed by every decision:
- the other car still counts as starting off up to kMergeGridSlowHold (2 m/s) instead of 0.5 m/s (key 2: 82 at
  0.59 m/s no longer releases 110);
- when the sampled edge steps closer and stopping short would need more than kMergeGridBrake, the car keeps braking at
  the cap instead of dropping the hold (G: 2 no longer goes back to +1.85 m/s^2);
- a standing arriving car is held still while the other car's sweep is within its 1 m reach.
The sweep edge is refined by three bisection steps inside the first blocked 0.1 m sample, and the car aims 0.05 m short
of it. When the waiting car is already on its connector (its turn under way) the arriving car aims for the 0.4 m skew
edge where the cap allows: 82's sweep swings towards 472 as it pulls away along 6583, and stopping on the 0.15 m edge
made 82 yield to 110 again.
A commit ends when the turn is clear (no sweep within reach, or the arriving car can pass with 0.4 m), when the other car
leaves the node's connector, after 0.3 s without a refresh (stale or inactive pair), after 12 s (liveness), when the
clock runs behind it, or when the id counter restarts (reset). A different pair replaces it. With hook.patch,
Motion::reset also clears all commits, so a new trip with reused car ids never inherits one.
mergeGridHolds now counts decisions where the hold lowered the acceleration of a moving car, as its comment always said;
a standing car held still is not braking.

### Eligibility: converging approaches only
Before, every pair of cars bound for the same junction node within 14 m qualified (crossing traffic and plain parallel
lanes included; key 2 seed 2011 made 87-224 hold decisions, none at node 261). Now the node must be convergent: two
approach lanes of different edges end side by side (end headings within 0.6 rad, ends between 0.25 and 1.2 lane
spacings apart) and the last 12 m of their centrelines cross, i.e. one road crosses the other's lane and lands between
adjacent lanes. At such a node the two cars' approach lanes must themselves be side by side (same bounds).
`check-gridhold.sh` lists them: 39 of 1994 junction nodes (node 261: 1207 crosses 472, ends 1.70 m from 471 and 472,
13.5 degrees). Y merges meeting at one point, junctions of one road, and crossing traffic are excluded.

### Results (Linux, hostman pearl-gridhold, base ddcb742)
| check | ddcb742 | grid hold |
|---|---|---|
| witness key2 110/82 on | inside 5.58 s, lock 5.48 s, release 8.08 s (off 11.99) | inside 0, lock 0, release 4.58 s (+7.41 s), hardest -4.50, gap 0.287 m, 0 hits |
| witness G 2/50 on | inside 12.07 s, lock 5.48 s (traced earlier: bail-out at 0.45 s) | inside 0, lock 0, release 6.38 s (off 25.93, +19.55 s), hardest -4.50, gap 0.236 m, 0 hits |
| drive G 3201 180 s on | - | longest 10.2 s (off 50.5), 1955.8 m (off 1555.0), node incursion 17.1 s (off 58.7), 0 hits: pass |
| drive key 2 2011 285 s on | - | longest 48.8 s ending 253.9 s, 2836.4 m: FAIL; off identical stop (48.8 s ending 253.9 s, 2785.6 m) |
| check-waitrecovery key 2 5762 | 1591.5 m, stop 187.31 s (FAIL) | 2930.0 m, stop 21.60 s |
| check-waitrecovery key 2 2011 | 2917.6 m, stop 19.26 s | 2836.4 m, stop 48.85 s (FAIL) |
| check-routequeue key 7 | 8535.8 m, stop 4.90 s, peak braking 144.32 (FAIL) | 8668.6 m, stop 2.58 s, peak braking 144.32 (FAIL, unchanged) |
check-meetproof and check-passhold pass. Unit probes 10/10.

Independent red case: key 2 seed 2011 stands 48.8 s ending 253.9 s with the hold switched off entirely (same stop with it
on); the Cruiser queues on 3543 behind 373 near (110,-144), far from node 261. The old all-junction rule retimed traffic
there and hid it (19.3 s); limiting the hold to converging approaches, as required, exposes it. It needs its own fix.
