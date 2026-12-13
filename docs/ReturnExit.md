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
`bash tests/check-returnexit.sh` (about 60 s). Eight 150 s runs, deterministic. Each must have at most one pass of the far side, a crossing 30 m clear of the node, at least 300 m driven after it, at least 100 m from the node at the end, under 2.5 perimeters inside the loop, no hit, no off-road time and no fixture contact in every run.

| run | before (4f19dfe) | after |
|---|---|---|
| access road, no traffic | FAIL 6 passes, 416 m in loop, no exit | PASS 1 pass, out at 42.5 s, 769 m on |
| inside, near node, forward | FAIL 6 passes, 440 m | PASS out at 28.6 s, 864 m on |
| inside, just before node, reverse (tight exit) | FAIL 6 passes, 324 m | PASS out at 14.6 s, 959 m on |
| access road, traffic 1, seed 12345 | FAIL 5 passes, 386 m | PASS 1 pass, out at 49.4 s |
| access road, traffic 1, seed 3201 | FAIL 6 passes, 401 m | PASS 1 pass, out at 53.0 s |
| near reverse, far forward, far reverse (controls) | PASS (start heading favours the exit) | PASS, identical |

All after-fix runs: 0 hits, 0.00 s off road, 0 fixture contacts (far reverse had 28 until the bend streetlight moved, below).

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

## Bend streetlight
Leaving lane 2341 by its tight exit at speed from the far side, the car cuts the inside of the access road's right-angle bend 23 m on, and its body brushed the procedural streetlight there: 28 resolved contacts, at most 0.6 mm each, no hit (lamp at -2036.763, 436.032, y 0.10, radius 0.22, height 4.5; Linux fixture 9627). The original route code shows the same 28, so it belonged to the bend, not route choice. The real bend is clear (survey lanes17/safliya24.jpg).

The generic verge rule seats that lantern 3.90 m from the centreline, the middle of the 1.5 m implicit paving at the bend apex. `src/DriveLamp.hpp` moves that one lantern, rendered pole and solid together, to the back of the same paving and 2.6 m along the walk off the apex: -2034.171, 435.534, 4.35 m from the centreline, foot 0.99 m behind the kerb and 0.07 m inside the back edge. Same lamp type, yaw, height datum (y 0.10) and radius. Placement order, ids and hashes are unchanged.

- Fitted from the way: it applies only to way 1258955844 with paving on both sides (no `sidewalk` tag, not a driveway or aisle), only to the lamp the generic rule puts within 0.25 m of the old seat, only beside a bend of 69 to 112 deg, and only when the new foot stays inside the paving band and gains at least 0.3 m. Then the usual `tryLamp` checks run on the new seat. Any miss, on this map or another, keeps the generic seat.
- 2.6 m keeps the generic palm behind the paving (-2035.891, 432.876) within the lamp spacing rule (3.04 m needed, 3.17 m kept). At 1.0 m the palm was dropped and three far placements changed.
- Linux, old against new placement: the only differences are this lamp's solid and its two instances. Lamps 6559, solids 17118, instances 72273, fixtures 17466, all unchanged.
- Under the new foot (centre and 12 rim points at 0.22 m) the road layer is Pavers at 0.139 to 0.146 m; the old seat was Pavers at 0.116 m.
- Room: smallest gap between the Land Cruiser footprint and the pole over all eight drives went from 0 (contact) to 0.556 m. Distance from the carriageway centreline 3.90 to 4.35 m.

`bash tests/check-drivelamp.sh` checks the seat, the fallbacks, the moved pole pair and solid, the paving under the foot and the local count (9 lamps, 14 solids within 30 m). `tests/check-returnexit.sh` now requires zero contacts in all eight drives.
