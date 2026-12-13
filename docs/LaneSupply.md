# Lane supply: dead-end stubs too short to take a car

## Observed jam
Linux full-geometry endurance, 120 Hz, key 2, seed 3201, density 1 (baseline cruiseBack25-snap at 009c793,
`2-1-3201.log`): the player stood at x 298.7 z 188.4 from 960 s to the end, longest stop 900.1 s, 8519.3 m.

Chain: player (path 3389) behind car 1289 (3389, why 2, no room) behind car 1295 on lane 2399 at s 12.6/22.0,
next connector 10835, why 4 (dead end full), no leader.

Connector 10835 runs straight on into lane 5205: a 3.7 m dead end (outside the through network, no way on) with a
0.8 m trim, so 2.9 m of standing space. `deadEndFull` needs the car's standing room, 2 * half length + 2.5 m
(6.7 m for car 1295), so it reports the stub full while it is empty, for every car, for ever. The only other exit,
10834 (right, 1.37 rad) into lane 2401 (41 m, two ways on), is not in `mainNet`, so `avoidFullSpur` (which only
redirects to a through-network exit) never moved the car. Nothing else re-picks a non-mainNet exit. Straight on carries
most of the random turn weight, so most cars arriving on 2399 picked the stub.

The same kind of stub exists elsewhere on the map (connectors 12502, 12778, 12784, 7153 in other drives).

## Rule
`src/LaneSupply.hpp` (pure) and `src/LaneSupply.inl` (inside `Motion::Impl`). `avoidFullSpur` first looks for a
through-network exit as before. If there is none, a car must have spent at least 1.5 s idling and be yielding
to the full spur at a standstill. In guided mode, require at least three seconds of waiting and trace the
stationary queue from the Cruiser to this driver. The manual driver has no such queue, so the rule applies
within 32 m of the stopped Cruiser. This preserves unrelated traffic elsewhere on the island.

Only then does `laneSupplyExit` check whether the chosen dead end can ever
hold this car (room beyond the trim less than the car's standing room). If it cannot, the car takes another legal exit
from the same lane:
- never one whose connector start the car has already reached (0.25 m margin, as leaveQueue),
- never a U-turn back onto the same lane,
- never another stub that cannot hold the car,
- straightest first, a tight bend only when nothing else leads away.

A full dead end that could hold the car keeps the existing wait. A lane whose only exit is such a stub keeps the
existing hold (no alternative). The new connector is then judged by the normal give-way, room, conflict and
full-spur checks; no motion is forced, no contact check is relaxed. The decision itself uses no random numbers.

## Hook (src/Motion.cpp)
Three lines: `#include "LaneSupply.hpp"`, `#include "LaneSupply.inl"` beside `PilotTravel.inl`, and
`if (r < 0) r = laneSupplyExit(c);` in `avoidFullSpur`. Cost: a list of the lane's exits, built only when a dead end
ahead is already full and no through exit exists. The queue walk is bounded by the number of live cars.

## Checks
`bash tests/check-lanesupply.sh` (Linux): 16 pure decision checks (observed fork, controls for every unchanged wait,
ranking), then a 1100 s full-geometry drive, key 2 seed 3201, limit 120 s longest stop, no hits or fixture contacts.
`--unit` skips the drive, `--full` drives 1860 s. On the baseline Motion.cpp the drive fails (140.1 s stop at 1100 s).
