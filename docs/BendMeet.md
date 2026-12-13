# Bend meet: the 2241/2242 taper jam

Owner files: `src/BendMeet.inl`, `tests/BendMeetTest.cpp`, `tests/check-bendmeet.sh`.
Integration: two lines in `src/Motion.cpp` (job `hook.patch`): `#include "BendMeet.inl"` after `TurnFork.inl`, and
`bendMeetPass(c, o);` right after `sideLockCheck(c, o);` in `stepTraffic`.

## The measured jam
Linux and Mac, key 4, seed 3201, density 1, 120 Hz: the Cruiser stood at 669.48,-102.40 from 253.4 s to the end of the
952 s drive. Ahead of it the queue on 2234 ended in a wait cycle in the taper east of 682.5,-106.2.

## Physical cause
Lanes 2241 (westbound, edge 1931) and 2242 (eastbound, edge 1932) are the two directions of one road drawn as one-way
ways that meet in a single node (682.49,-106.23). From that node their centrelines diverge by only 0.25 m per metre:
0.5 m at 2 m, 1.0 m at 4 m, about 2 m at 8 m. Two cars cannot pass each other in the first 8-10 m.

At 253.5 s car 285 stood on 2242 s 3.9, 0.98 m from 2241's centreline, nose to nose with car 303 on 2241 s 18.4.
Neither swept path cleared the other body (303 blocked even at zero margin; 285 cleared by under 5 cm), so they formed a
two-car wait cycle (285 -> 303 -> 285). The withdrawal that exists for that (easeBack: 303 and 219 behind it back 1.5 m
together, after which 285's sweep clears 303 by 0.4 m) was refused: 303's reverse poses at 0.5-1.0 m come inside the
0.3 m planning cushion of car 147. Car 147 stood beside 303 on 2242 s 11.7, at the head of 285's queue, waiting on 303
through the lane corridor (broad phase), although its own swept body clears 303 by 0.24 m and its lane ahead is empty.
147 is not in the cycle, so no existing pass rule applied (they need the cycle, a 0.4 m sweep or 303 leading on 147).

## Resolution
`bendMeetPass` gives that one car (147) the pass of the cycle member beside it, using the existing pass mechanism
(`passId`, which only removes that body from the lane corridor). All of the following must hold:
- both cars stopped in this wait for at least 5 s (`kBendMeetDelay`, measured physics time `stoppedFor`), neither
  backing, giving way or already passing, both on their lane centres, on lanes not connectors, on different lanes;
- heading opposite (dot < -0.5) and alongside (`sideBy`);
- the passer is outside any wait cycle; the other car is in a two-member cycle whose other member (a car or the standing
  Cruiser) is stopped behind the passer on the passer's own lane and head-on with the other car;
- the passer's swept body clears the other car by the standard pass margin (`sweepClear`, 0.15 m).

No clearance changes: `brakeForPair`, `sweptBlocker` and the reverse checks run on every step against real bodies.
Once 147 leaves, the existing easeBack withdraws 303 and 219 by 1.5 m and the existing side-lock pass takes 285 (and then
277, the Cruiser) past. Nothing is removed, moved or randomised; no places, ids, seeds or paths appear in the rule.

With the fix the same natural drive later stands the Cruiser itself in 285's place (car 277 beside 303, cycle Cruiser
<-> 303, 281 s). The rule covers that case through the same "other member" clause.

## Tests
`bash tests/check-bendmeet.sh` (real map, 120 Hz Cruiser, scenes placed through Motion's private state):
1. Geometry: shared node, 0.98 m between centrelines at 285.
2. Recorded scene (253.5 s): 285/303 sweeps blocked, 147 beside 303 with a clear 0.15 m sweep (0.24 m).
3. Positive replay, 90 s: pass granted to 147 after 5 s standing, 147/285/303 leave their lanes, 0 hits, minimum pair gap
   0.284 m, Cruiser released (x 1060).
4. Danger control: the same scene with 303 0.25 m nearer 147 (147 sweep clears by 0.05 m): no pass, 147 does not move,
   0 hits.
5. Cruiser replay (281-330 s scene of the fixed drive): 277 passes, Cruiser past the taper, 0 hits, minimum gap 0.245 m.
Before the hook (unmodified Motion.cpp) 3 and 5 fail (nothing moves for 90 s); 4 passes.

## Known limitation
A bare two-car cycle in the taper with no car beside (natural fixed drive, 321 s: 298 on 2242 s 9.2 and 303 on 2241 s 17.9,
their queue backed through 10527/3326 onto the Cruiser's route at 740.7,-111.0) is not resolved. easeBack would withdraw
303, 219 and 322 (1 m is enough for 298's 0.4 m sweep) but the first 0.25 m reverse pose of 303 is inside the 0.3 m
planning cushion of 298 (they stand 0.258 m apart), so the plan is refused. Resolving it needs the cushion exemption the
Cruiser already has in `reverseClear` (first 0.5 m allowed while the real gap grows) extended to a car partner. That is a
clearance relaxation and was left to the lead.
