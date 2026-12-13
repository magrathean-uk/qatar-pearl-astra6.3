# Traffic graph

Owner: src/Motion.cpp, src/TrafficGraph.hpp. Check: `bash tests/check-trafficgraph.sh` (graph and synthetic, about 30 s),
`--drives` adds the hands-free world drives (world fixtures; `PEARL_TG_DRIVES` appends "key seconds density seed" lines).

## One record per carriageway
The extractor writes each closed street and roundabout twice under one OSM id: the carriageway (`pearl=road`, every
junction vertex) and its paved surface (`pearl=area`, no `area=yes`, a subset of those vertices). `isDrivable` accepted
both, so 43 rings and closed streets were laid twice: two coincident lanes, every ring vertex a junction, and connectors
from each approach into both copies. `trafficgraph::laneWay` keeps only the carriageway; untagged synthetic ways stay
drivable. The shipped map gives 1860 lane ways, 1860 unique ids, no duplicates. Parked cars use the same rule.

## No reversal round an island nose
A turn sharper than 137.5 deg between two different one-way, non-ring carriageways is a U-turn round the nose of a
central island (Marina Way 22 at -66,165: 1001042070 into 1001042069 is 145 deg about a 1 m nose; the autopilot took it
from spawn 5 and met the lamp at -59.9,168.4). It is left out only where the inbound carriageway keeps another way on
and the outbound carriageway another feeder within 137.5 deg, so no connected part of the network loses a link.
Ring links are exempt (a polygonal ring exit such as Marsa Malaz 19143 turns 141 deg round the ring, not an island);
two-way ways are exempt (their own reversal was never a connector). The shipped map loses 88 such connectors
(`island=` in the debugState route line).

## Measured (Hostman, 13 Dec 2026, one stage per batch; logs in the job directory)
Variants: A = carriageway rule only (the 43-twin guard), B = A plus the island rule (this commit), E = island rule on
the old twin topology, C/D = B plus a junction at every roundabout (C) or every closed-way (D) vertex, the old twins'
segmentation.

| check | A | B | E | C | D |
|---|---|---|---|---|---|
| check-flow | fail | pass | pass (key 7 145 s, not gated) | fail (key 2 118 s) | fail |
| check-queue-recovery | fail | pass | pass | pass | fail |
| check-meet | fail | fail (key 6: no encounter) | fail (key 1) | fail | pass |
| check-pairclear | fail | fail (key 0: player never within 12 m of traffic) | pass | fail | pass |
| check-routequeue | fail | fail (key 2: one sweep stop 6.05 m/s to 0 at 38.2,-167.0) | fail (key 7 stood 1105 s) | fail | fail |
| check-causeway | fail | fail (held 307.8 s > 305, brake 0.37 g) | pass | fail | fail |
| check-motion, check-junctions | pass | pass | pass | - | - |
| 20 world drives (spawn 5 x3, 9 incident drives, keys 0-9 seed 3201) | not run (lead's 40 endurance drives: 10 fail) | 1 stall (key 4, d1, 12345 from 459 s) | 3 stalls | 2 stalls, 1 hit | 2 stalls, 1 hit |

Every B drive: 0 hits, 0 fixture contacts, 0 s off road. Spawn 5 at both densities and seeds 12345/451/3201: no
reversal, no lamp contact.

## Open
- check-meet key 6 and check-pairclear key 0 need an encounter (player within 12 m of traffic) that the new routes
  no longer produce; the safety figures in those runs are clean. Needs the lead's call whether the scenarios move.
- check-routequeue key 2: car 387 on connector 9641 met car 320 standing 2.9 m into lane 3806 at the diverge
  (39.5,-166.1: 1275688498 into 256499038 / 1034261944) and was stopped by the sweep (peak 726 m/s2). Neither the island
  rule nor a roundabout is involved there; the planner's leader search misses a car on the target lane short of the
  connector's out-trim. Not fixed.
- check-causeway: arrival 2.8 s late and one 0.37 g brake in the default run under the new traffic pattern.
- Key 4, density 1, seed 12345 stands from 459 s near -40,265 (service 668738421 into 151536598, cycle wait).
