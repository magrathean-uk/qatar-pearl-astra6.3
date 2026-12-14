# Queue priority: no give-way to a car queued behind your own body

Owner files: `src/QueuePriority.inl`, `tests/QueuePriorityTest.cpp`, `tests/check-queuepriority.sh`.
Integration: two lines in `src/Motion.cpp` (job `hook.patch`, against f336caf): `#include "QueuePriority.inl"` after
`PlayerWake.inl`, and in `mustYield`'s gap-acceptance loop, right after the `dB` distance filter,
`if (queuedBehindSubject(int(i), d.self)) continue;`.

## The measured lock
Linux f336caf, key 2 seed 5762, real world and all fixtures (check-waitrecovery case 4): 2706.7 m at 310 s, below
2800 m. At the Medina shallow fork (151,-182), 481 on lane 713 for connector 7123 (prio 6) stands at its line and gives
way (why 300045, the priority branch of the gap loop) to 423 on lane 1822 for 7124 (prio 4, conflicting, both into
lane 714). 423's leader is 481: its corridor ends on 481's body 1 m ahead, 6.1 m in front of it, 7.9 m short of its own
line. `waitsOn(423, 481)` needs 423 idle 2 s at <= 0.3 m/s; 423 creeps whenever 481 inches forward, so its idle clock
cycles 0..2.4 s, 481 is released for a step at most, and both creep 3 m in 40 s (why 300028 / 300011: 513 and 500
further down 1822, same pattern). Cruiser waits behind 481 on 713.

## Rule
`queuedBehindSubject(a, self)` is true when car a stands (<= 0.3 m/s, waitsOn's bound, no idle clock), is on a lane with
a next connector, holds no pass and is not reversing, and its recorded leader (corridor body or swept-path blocker) is
in front of it on the same deck (1.3 m), at a gap shorter than a's distance to its stop line; and that leader is the
subject, heading the follower's way (cosine > 0: queue, fork or merge, never across or head on), or is held the same
way, hop by hop, at most five hops (as waitsOn). The skip only removes a gap claim that cannot be taken. Every other
check in `mustYield` and the brakes (occupancy, exits, rings, corridor, swept path, merge grid, BackingPeer, waitsOn)
is unchanged. Traffic subjects only; the Cruiser keeps its own recovery. No ids, places, seeds or timers.

A first version also skipped moving followers (513 at 5.8 m/s down 1822): key 2 seed 2011 lost 494 m (3140.3 ->
2646.8 m, one 66.6 s stop), failing mergegrid, medinacapacity and routequeue. Moving approaches now keep the stock check.

## Evidence (Linux, hostman pearl-queuepriority, 14 Dec 2026)
- `bash tests/check-queuepriority.sh`: unit probes pass; case 4 on 2871.5 m / off 2706.7 m (stock control reproduces),
  stop 25.99 s both, 0 hits, player gap 0.169 m, fleet gap 0.238 m both, 0 overlaps; drives 12 s wall, build ~100 s.
- check-waitrecovery (hook on): all 6 pass: 1993 2655.0 m, 2022 1578.6 m, 2004 3209.4 m, 2011 3140.3 m, 5762 2871.5 m,
  key 3 2004 3582.8 m; 0 hits; 124 s.
- Stock vs hook, identical: key 2 seed 2011 3140.3 m (stop 14.77 s), MergeGrid drive G 1965.9 m, routequeue key 2 3320.9 m
  and key 7 8538.3 m (stop 21.20 s). mergegrid, medinacapacity, routequeue pass with this rule; medinacycle and backingpeer were run (pass) only with
  the first, wider version, not re-run on the final rule.
