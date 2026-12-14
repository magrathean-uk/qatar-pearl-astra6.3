# Loop pair: two opposing cars halted on a closed service loop

Owner files: `src/LoopPair.inl`, `tests/LoopPairTest.cpp`, `tests/check-looppair.sh`.
Integration: three lines in `src/Motion.cpp` (job `hook.patch`): `#include "LoopPair.inl"` after
`PlayerInterlock.inl`; in `sideLockCheck`, `if (loopPairKeep(self, q)) return;` after the sideBy/headOn keep line of
the pass-keeping loop, and `else if (loopPairPass(self, k, o)) c.passId = q.id;` after the `exitOverlapPass` grant.
No visible change.

## The measured standoff
Mac, real map, key 7, seed 12345, density 1, 120 Hz at 3ac1426 (ringStudio35 motion-arm log, debugState at 772.0 and
838.242 s). On the closed two-way service loop (lanes 2340/2341, OSM 548147990) car 998 stood on 2340 at s 66.36, 6 m
from the loop node, for its exit 10733 onto 5032; car 911 stood on the opposite lane 2341 at s 7.04, just entered
off 5031 (10737). Their bodies were 0.394 m apart at 130 deg, each the other's leader and wait (cycle 2), from 772 s
to the end of the 1520 s run (726.8 s wait, no contact). 910 and the Cruiser queued on 2340 behind 998; 938, 1003, 891
and 1001 queued on 5031 behind 911.

## Why the existing remedies did nothing
- Passes: the skew-queue pass needs `sweepClear(self, q, 0.4)`. Every sweep includes the current pose, and the bodies
  already stood 0.394 m apart, so it failed on the first footprint although driving on only opens the gap. The
  lower-id pass needs sideBy or headOn; at 130 deg the pair is neither, so it never applied (and a granted pass would
  be dropped at the next decision for the same reason).
- easeBack for 998 (partner 911): 911's lane runs past 998, so 911's sweep stays inside 998's 0.4 m margin at every
  withdrawal that 910 and the Cruiser behind left room for (reverse refused at 2 m).
- easeBack for 911: no partner, because 998's own sweep is clear of 911 at 0.35 m.
- unlockBack/backRoom: both stand at 0.394 m; no withdrawal both clears the sweep and fits.

## Rule
`loopPairPass(self, k, o)` grants self the pass over its leader k only when all of these hold:
- the geometry the rule is written for (`loopPairLanes`): k stands on a lane of a closed service way that returns to its
  own node (`returnLane`: not a connector, not a ring, edge from == to) and self stands on the opposing lane of that
  same way (the reverse edge, itself a return lane). Ordinary roads, a lane pair of two different loops, the same
  direction, rings and connectors are refused (Linux key 2 seed 12345 at t99 near -852,-468 an unrelated pair took the
  pass; delta36 ablation);
- the two wait on each other in a two-car cycle; both stand (speed <= 0.05) with no withdrawal or give-way, self holds
  no pass and k is not passing self; self is not yielding; self has stood more than 4 s and k more than 3 s;
- they are on different lanes, within 8 m, and the real bodies are more than 0.1 m apart (the per-step box);
- along self's own swept path (0.125 m steps) the real gap to k never shrinks while it is under 0.4 m, and once it
  reaches 0.4 m every later footprint stays 0.4 m clear of k (`loopPairOpens`);
- one driver in charge: if k's sweep opens the gap too, k goes instead when it holds no pass and has the lower id.
`loopPairKeep` holds the pass only for the same geometry, where self may also be on its actual departure, the
connector leaving that opposing loop lane (not one back onto k's lane), and while k still stands within 8 m, still waits on self, and the remaining sweep still
only opens the gap. passId only ignores k as leader; every other body, the Cruiser and the per-step contact stop
still apply. No ids, map, coordinates, seed, time, random draw, spawn, despawn, margin or threshold changed.

## Checks (Hostman Linux, `bash tests/check-looppair.sh`; set LOOPPAIR_TRACE=1 for a 0.25 s trace of the pair)
Replay of the recorded 838.242 s scene (10 cars, Cruiser on 2340 s 50.9), 120 Hz, autopilot on:
- Scene: gap 0.394 m, cycle 2; stock skew pass refuses; both sweeps open the gap; unit grant goes to 911 (lower id)
  in the clean scene and to 998 when 911 already holds a pass over 910 (as it does in the replay).
- Negatives (refused): partner rolling, no two-car cycle, passer standing under 4 s, partner backing, partner already
  passing self, rule off, real gap under 0.1 m (near-touch 0.078 m), partner ahead on the exit (closing gap).
- Ablation 60 s: 998 and 911 move 0.000 m (standoff reproduced), no hits.
- Remedy 60 s: 998 takes the pass, leaves 2340 by its exit 10733, 911 then goes on round 36 m; the pair gap never
  falls below the recorded 0.394 m; while 998 drives on the pass and 911 stands it only opens until 0.4 m and then
  stays at 0.407 m or more; no hits; every
  traffic pair and the Cruiser stay apart at every substep (minimum 0.253 m, from the existing queue moves).

Scope negatives (additive, same recorded bodies and timings, lanes changed): the pair on an ordinary road's
opposing lanes and with the partner on another loop's return lane is neither granted nor kept; both on one loop lane is
refused; 998 on its exit connector 10733 keeps the scope for 911 on 2341, but a fresh grant from a connector is refused
and a departure against another loop is not kept. `bash tests/check-loopscope.sh` runs the replay under the worker
limits (2.7 GB address space, 240 s).

## Limits
Replay from a debugState snapshot (prevConn inferred from the 5031 entry connectors, leaders taken as the recorded
waits). In the replay 911 picks up a pass over 910 in its first decision, which the live log at 838 s does not show;
the rule covers both orders. Natural 1520 s Mac rerun not done here (Linux only, lead's full gates).
