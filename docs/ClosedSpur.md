# ClosedSpur

A through-road driver must not hold the road for good waiting to enter a
short side branch whose only ways on are full dead ends.

## Incident

Street 110 side branch at 764,-610, key 2, density 1:

- seed 12345 at 0c704d1, player stuck from 366 s (hostman pearl-drive.rBJkeQuq);
- seed 3201 at 06ad519, player stuck from 484 s (wave30a-passcreep pearl-drive.bMiqx1JX).

Graph (tests/ClosedSpurTest.cpp finds it from position and checks the ids):

| path | role |
|---|---|
| 1517 | through lane, 36.15 m, eastbound |
| 8959 | turn into the spur, starts at 29.27 m |
| 8958 | straight on into mainNet, starts at 35.35 m (6.1 m later) |
| 4153 | spur, 25.39 m, outside mainNet, two ways on |
| 12844 to 4155 | dead end 11.5 m, out trim 2.59 m |
| 12845 to 4157 | dead end 13.0 m, out trim 5.84 m: 7.16 m usable, a 4.8 m car needs 7.30 m |

The car in 4155 never leaves while the player is within 40 m (despawn
rule). The spur car(s) wait for 12844 with why 4 (deadEndFull); 4157 can
never take them. The through-road waiter (car 625 / 632) stands at the 8959
line with why 2 (noRoom) and blocks 1517; the player wanting 8958 queues
behind it. No cycle of waits exists, and leaveQueue's terminal case did not
apply because the car in the way stands on 4153, which has ways on.

## Rule (src/ClosedSpur.inl, one hook in leaveQueue)

`closedSpurStalled(c, room)` is true only when all of these hold now:

1. the waiter's next lane is outside mainNet and has ways on, and every one
   ends in a dead end (outside mainNet, no way on);
2. the car in the way (the decision's `reason.car`) stands on that spur lane;
3. for every car on the spur lane, each dead end is full both by nominal
   storage (`deadEndFull`) and by the space actually left between the dead
   end's entry and its rearmost body (`closedSpurSpace` < 2 hl + 2.5 m);
4. every car on the spur lane, its exit connectors and the dead ends has
   stood (speed <= 0.1 m/s, idle >= 3 s, not backing).

It is evaluated only inside leaveQueue's existing late gate: the waiter
yielding for room (why 2), stopped, idle >= 3 s and the player held >= 1.5 s.
leaveQueue then treats it as its terminal case and judges every other exit
as before: still ahead of its start (the last physical through turn), not
tight, into mainNet, not yielding, gap for the whole car, positive
acceleration. Otherwise the choice stands.

No random draw, no position, speed or body change, no car, seed or place
special case. A turn already in progress (car on the spur connector) is
never changed: connectors have no alternative exits.

Hook (`hook.patch` in the job dir, Motion.cpp):

```
#include "ClosedSpur.inl"            // after BrakeWatch.inl
...
const int room = ...;               // the car in the way, -1 without one
bool terminal = ...;               // existing
if (!terminal) terminal = closedSpurStalled(c, room);
```

## Checks

`bash tests/check-closedspur.sh` (Linux, lane test; `--decisions` for the
decision checks alone). Staged on the shipped map from the two witnessed
states, real evalDrv/leaveQueue, then 120 Hz drives with the hands-free
player and density 0, so the result does not depend on the global draw:

- seed 12345 state (one car on the spur, one in 4155): proven stalled,
  waiter takes 8958, no move, no draw; drive: waiter leaves by the through
  road, player past the junction at 5.24 s, max per-tick step 0.093 m,
  max speed change 9.50 m/s2, no hits; second run identical;
- seed 3201 state (two cars on the spur): same, player past at 5.20 s;
- controls: free dead end (choice kept, the waiter turns into the branch
  as drawn), spur car still moving (kept), turn in progress on 8959 (kept,
  no jump), player not held (kept).

Real drives (endurance.sh, barriers and fixtures, key 2, density 1, 600 s):
seed 12345 player track identical to 0c704d1 up to 368 s, then moves at
369 s through the former jam (longest stop 11.0 s, 0 impacts, 0 contacts);
seed 3201 track identical to 0c704d1 for all 600 s (longest stop 18.5 s).
The 06ad519 seed 3201 jam does not form on the current head's draw; its
state is covered by the staged two-car case.
