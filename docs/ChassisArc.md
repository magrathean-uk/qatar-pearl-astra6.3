# Chassis arc: crawling on short lane-offset connectors (start 7 / 3201, --spillback)

Outcome: no production change. The slow passages are lane-offset S connectors whose lobes are shorter than the
wheelbase, but a rigid chassis with both axles on the trace still needs about the reserve ceiling there. Relief would
have to come from letting the pursuit miss the trace, which is a tracking tolerance, not a geometric error.

Owner files: tests/ChassisArc.hpp (diagnostic helpers, not part of the engine), tests/ChassisArcTest.cpp,
tests/check-chassisarc.sh. No Motion.cpp hook is proposed.

## Reproduction (Linux Hostman, base 9bb8833)

ExitReleaseTest --spillback with an instrumented Motion.cpp copy: exit 1, same end state as capRoad35 (player on 1187
s=35.2 behind car 274), 834 m at 120 s (need 900). Every vSteer crawl (2.0-2.1 m/s) comes from one fs sample 1.5 m
ahead (d - LA = 0.1 m) on a connector:

| t s | connector | len m | net turn | from lane (off, half) | to lane (off, half) | peak point k 1/m | tight |
|-----|-----------|-------|----------|-----------------------|---------------------|------------------|-------|
| 15.2 | 9507 | 6.65 | 1.597 | 1738 | 2523 | - | 0 (real 90 deg turn) |
| 41.6 | 9508 | 6.94 | 1.323 | 2527 | 1739 | - | 0 (real turn) |
| 62.0 | 9564 | 5.59 | 0.215 | 1764 (1.55, 3.10) | 1767 (0, 1.55) | 0.234 | 0 |
| 80.8 | 9544 | 7.32 | 0.534 | 1754 (0, 1.55) | 3092 (1.55, 3.10) | 0.186 | 0 |
| 87.5 | 11863 | 2.42 | -0.091 | 3092 (1.55, 3.10) | 3562 (0, 1.55) | 1.30 | 1 |
| 103.8 | 6622 | 6.03 | 0.126 | 1793 (0, 1.55) | 493 (3.40, 5.10) | 0.446 | 1 |
| 137.9 | 6603 | 6.10 | 0.143 | 481 | 1191 | - | 1 |
| 161.8 | 8274 | 2.47 | 0.063 | 1193 | 3571 | - | 1 |

Cause of the S: makeConnector joins lane ends with different lateral offset (two-lane way into a one-lane way at
the same node). The cubic Bezier between trims of 0.8-2.75 m each side packs the 1.55 m step into the connector:
9564 turns -0.26 rad then +0.46 rad in 5.6 m; 11863 steps 1.48 m sideways in 1.73 m along (lobes of radius 0.8 m).
No duplicated short-path lengths were found: fs distances and path cum lengths are consistent.

## Chassis measurement (tests/ChassisArc.hpp)

A rigid chassis whose axles both stay on the trace yaws with its wheelbase chord. chassisCurvature is the chord's yaw
rate per metre; reverses() flags a trace that turns both ways by at least 0.05 rad within one wheelbase; demand()
returns the chord rate there, never above the planner's value, and the planner value elsewhere.

- One-way bends are unchanged by construction: circles r 5-25 m, a U turn r 5.5 m, polygonal ring corners with 2.5 m
  sides, a 90 deg Bezier connector, and a long S of two r 15 m arcs away from its inflection (test).
- 9564 (witnessed points): chord rate 0.157 1/m against the 0.234 lobe. Front wheel atan(2.85 x 0.157) = 0.420 rad
  against the reserve ceiling 0.85 x 0.5 = 0.425 rad, so steerSpeed still returns the 2 m/s crawl. Same result as now.
- A synthetic 1.55 m shift in a 5.5 m Bezier with parallel ends: 0.125 1/m, 0.343 rad, about 3.4 m/s allowed.
- 11863 steps 1.48 m in 1.73 m: any chassis on the trace needs more than the full lock; the chord cannot help.

So with the body on the lane, the trace demands what the reserve already enforces; the wiggle is not an artefact of
measuring point curvature. The car still drives these at about 0.09-0.12 rad because pure pursuit from the rear axle
(lookahead at least 4.5 m) does not follow them: locDist reaches 0.5 m on 9564. Crawling does not tighten that path
(lookahead 4.5-4.9 m below 2 m/s), but planning from the pursuit path instead of the lane would mean accepting that
lateral miss, a tracking tolerance decision outside this brief, and it would not touch the S geometry itself.

## Where a fix belongs (not done here)

Lane-offset connectors should spread the 1.55 m step over a taper on the wider lane (as the lane clearance fit
already tapers over 10 m) instead of inside 2.4-6 m of Bezier. That changes route geometry for traffic and the
player, so it belongs to the lane/connector owner with the full gates.

## Check

`bash tests/check-chassisarc.sh` (Linux, seconds, no world): prints CHASSISARC PASS/FAIL.
