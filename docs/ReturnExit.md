# Return exit from a closed service loop

Hands-free route choice only (`Motion::Impl::pickNext`, goal mode). No visible change.

## Fault
On 4f19dfe the hands-free driver from start V, seed 12345, density 1 reaches The Diplomatic Club customer turning circle by Al Safliya Street at about 850 s and keeps going round it (55 to 72 m a lap) for more than 15 laps until a traffic queue closes it. Linux 7/3201 and V/12345 end in the same loop after 30 minutes. The odometer counts the laps as progress.

The circle is OSM 548147990: one closed two-way `highway=service`, `access=customers` way. Motion builds it as a self edge, so each of its two lanes (2340 and 2341 on the current map) ends at the node it starts from, with a connector from its own end straight back onto its own start (turn 0) and a second connector onto the access road 1258955844 (lane 5032) back to 1258955840.

Goal mode prices a connector by how far its end heading is from `ap.goal`. The goal was last set by the turn into the circle, and the straight return onto the loop always points nearer that heading than the exit, so every arrival chose the loop again. The return connector turns less than 0.5 rad, so the goal never moved. Traffic is not involved; the queue only ends the circling.

## Rule
In goal mode, when a lane's connector leads back onto the same lane (a closed loop mapped as one way, not a roundabout ring), it costs 6 more while another non-ring exit leads to a lane that has exits and lies in the through network (`mainNet`). The penalty is stateless. A car entering from the access road goes round once and leaves at the node. A car placed inside the loop leaves at its first arrival there. A loop with no exit to the network, or only dead ends, keeps its old choice.

- No ids, no new state, no random draw, no goal change, no map change. Traffic calls `pickNext` only with goal mode off, so traffic choice and motion are unchanged. Manual driving and collisions are untouched.
- Tight exits stay governed by the existing rule. Lane 2341 (against the way's order) has only the tight exit 10735 (136 deg, flagged tight). Before the fix the car took it only when the start heading happened to favour it, otherwise it went round for ever. Now it always takes it. The car drives it with no hit and no kerb; see the limit below.
- Entry is unchanged. From the access road the car still enters lane 2340 by the existing heading rule (connector 10736). Lane 2340's exit 10733 is gentle (0.77 rad).

## Map census
37 lanes have a self-return connector. 31 also have an exit to the network, so the rule applies to them; 2 of those exits are tight only (2341 here, and 2861 at 1421,184, a driveway loop). The other 6 lanes (3 closed loops with no exit: -3042,723; -3851,-196; -2215,546) keep their old behaviour.

## Evidence (Hostman Linux, 4 cores, 11170 wall faces, 17466 fixtures)
`bash tests/check-returnexit.sh` (about 60 s). Eight 150 s runs, deterministic. Each must have at most one pass of the far side, a crossing 30 m clear of the node, at least 300 m driven after it, at least 100 m from the node at the end, under 2.5 perimeters inside the loop, no hit, no off-road time and no fixture contact (one run allows the measured 28).

| run | before (4f19dfe) | after |
|---|---|---|
| access road, no traffic | FAIL 6 passes, 416 m in loop, no exit | PASS 1 pass, out at 42.5 s, 769 m on |
| inside, near node, forward | FAIL 6 passes, 440 m | PASS out at 28.6 s, 864 m on |
| inside, just before node, reverse (tight exit) | FAIL 6 passes, 324 m | PASS out at 14.6 s, 959 m on |
| access road, traffic 1, seed 12345 | FAIL 5 passes, 386 m | PASS 1 pass, out at 49.4 s |
| access road, traffic 1, seed 3201 | FAIL 6 passes, 401 m | PASS 1 pass, out at 53.0 s |
| near reverse, far forward, far reverse (controls) | PASS (start heading favours the exit) | PASS, identical |

All after-fix runs: 0 hits, 0.00 s off road, 0 fixture contacts except far reverse.

30-minute drives, `tools/measure/drive.cpp` with `-DPEARL_WORLD_MEASURE`, density 1, 1860 s. Before is `builds/newTraffic24.log` (Linux, 4f19dfe).

| start/seed | before | after | loop visits after |
|---|---|---|---|
| V/12345 | 8317 m, held in the loop to 1860 s | 5993 m, one pass 861-889 s, out, then held from 903 s at the access mouth (below) | 1 |
| V/3201 | 8364 m, stop ended 1403 s | 12563 m, longest stop 6.1 s | 3, one pass each |
| 7/3201 | 8298 m, held in the loop to 1860 s | 12576 m, longest stop 3.9 s | 3, one pass each |
| 7/12345 | 8582 m | 12713 m, longest stop 3.2 s | 3, one pass each |
| G/12345 | 10565 m | 10565 m (identical: no self-loop choice on the route) | 0 |
| 2/12345 | 9971 m | 9971 m (identical) | 0 |

All six: 0 hits, 0.000 s off road, 0 fixture contacts.

## Limits
V/12345 after the fix: the car leaves the loop at 889 s and stops at the end of the access road (-2041.36, 432.71, lane 5032) to turn left onto 1258955840. Car 1178 turning into the access on connector 13515 stops 10 m away with the player as its leader, and the player waits on 1178 (`cycle=2`). Neither moves for the remaining 957 s. That is a give-way deadlock between two drivers at the access junction, a traffic clearance fault, not route choice. Traffic and clearance are out of this scope, so it is reported, not fixed.

Leaving lane 2341 by its tight exit at speed from the far side, the body brushes a roadside fixture on the access road 23 m on (28 resolved contacts, no hit, no off-road). The original code, which takes the same exit from that start, shows the identical 28 contacts, so this belongs to the bend and the pursuit, not to route choice. Fixing it needs motion or connector shape changes, outside this scope. The test allows exactly that run up to 40 contacts.
