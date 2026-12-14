# Partner gap: first withdrawal step of a two-car stalemate

Owner files: `src/PartnerGap.inl`, `tests/PartnerGapTest.cpp`, `tests/check-partnergap.sh`.
Integration: two lines in `src/Motion.cpp` (job `hook.patch`): `#include "PartnerGap.inl"` after `BendMeet.inl`, and
`&& !partnerGapClear(j, partner, line, x)` appended to easeBack's per-member reverse check
(`if (!reverseClear(...) && !forkLineClear(j, line, x)) return;`).

## The measured stalemate
Linux, key 4, seed 3201, density 1, 120 Hz, the natural drive at 95a6b8b plus the BendMeet hook (the commit that
reproduced it; at 31f609d the BrakeWatch and PassCreep merges change the drive and the Cruiser never reaches this
taper by 450 s). From 302 s car 303 stood on 2241 s 17.90 and car 298 on 2242 s 9.17, nose to nose in the 2241/2242
taper, 0.258 m apart, each waiting on the other. 219 and 322 queued behind 303; the queue backed through 10527/3326
onto the Cruiser's route, which stopped at 740.7,-111.0 from 309 s to the end (baseline: 1658.5 m in 480 s, longest
stop 167 s, ending at 480 s).

## Physical cause
easeBack plans 303's withdrawal with 219 and 322 behind it (1 m clears 298's 0.4 m sweep). Every reverse pose is
inflated by the 0.3 m planning cushion. 303 already stands 0.258 m from 298, so the first pose (0.25 m back) is inside
298's cushion even though the real gap there is 0.340 m and grows linearly (0.275 m at 0.05 m, 0.422 m at 0.5 m).
easeBack returns at the first refused pose, so nothing ever moves. reverseClear already lets the Cruiser's partner
out of exactly this (first 0.5 m while the real gap grows); a car partner had no such exemption.

## Rule
`partnerGapClear(j, partner, line, x)` runs only after reverseClear and forkLineClear refused a pose, and passes it
only when all of these hold:
- j is the head of the withdrawal (line[0]), x is within the first 0.5 m, and the partner is not in the line;
- head and partner wait on each other in a two-car cycle (`cycleLength == 2`); the head stands (speed <= 0.05),
  is not backing or passing; the partner stands (speed <= 0.05), is not accelerating, backing or passing, and has
  stood at least 1 s;
- the real bodies are apart by more than 0.1 m now (the per-step reverse box), and the real gap to the partner
  grows by more than float noise at every 0.05 m sample of the head's reverse path up to x;
- every other car (line members at their own reverse pose) and the Cruiser stay outside the full 0.3 m cushion of
  the pose, and the pose's ground matches the car's height.
Unchanged: the per-step reverse check (0.1 m box, exitBackStep, shoulderBackStep, sweptBlocker), the 0.3 m cushion of
every other body, the full cushion for poses past 0.5 m, the follower checks, the Cruiser cut-out in reverseClear and
the sweep tests that end the plan. No ids, lanes, places or seeds appear in the rule.

## Evidence (Linux, hostman project pearl-partnergap)
- Natural drive, 95a6b8b + BendMeet + this hook, 480 s: exemption used once (315.995 s, car 303, partner 298, pose
  0.25 m); 303, 219 and 322 back 1.0 m at 316 s; 298 leaves at 317 s; Cruiser moving again by 327 s, x 1025 at 372 s;
  3145.1 m, 0 hits, longest stop 19.5 s. Same drive without the hook: 1658.5 m, stalled 167 s to the end.
- `bash tests/check-partnergap.sh` (recorded 312.0 s scene of that drive): stock planning refuses the 0.25 m pose;
  the exemption passes 0.25 m and 0.5 m and refuses 0.75 m, a follower as judged car, a rolling, accelerating or
  backing partner, no cycle, a moving head, a third car in the cushion, the Cruiser in the cushion, a real gap under
  0.1 m and a partner behind (closing gap). Replay 90 s: 303/219/322 withdraw from 4.27 s, 298 leaves 2242, the pair
  gap only opens while 298 stands (minimum 0.258 m), 0 hits, Cruiser x 1231. Near-touch replay (gap 0.078 m): no
  withdrawal, 303 does not move, 0 hits.

## Not covered
check-waitrecovery key 2 seed 2011 (42 s stop at -821,-480; 82 on 6583 s 0 and 110 on 472 s 32.8 wait on each
other) is unchanged with the hook. It is not this shape: the pair stand 3.8 m apart and the plans fail at 1.75-2.0 m
on a follower (110's line: 180/220 against cars 189/274 behind; 82's line: 102 against the standing Cruiser). Freeing
it would mean relaxing the cushion against non-partners, which this rule deliberately does not do.
