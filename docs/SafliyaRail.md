# Al Safliya seaward promenade rail past the booth kiosks

Frames Q_12736 to Q_12750 (approach35, archWalk35, archDev35b) show the dark promenade rail along the seaward paving edge
from just before the fork board, behind the board, the arch foot and the right blue booth, until it runs into the throat
rail. The map had no rail upstream of x -2132, so the quay there was open.

## Placement
Frame F of way 618291767 (`src/AbrajApron.hpp`): +s along travel from node 3, +d right (seaward).

- Starts at s -27.5, d 8.5: just before the board (s -25.1, r 1.25; posts d 5.45 to 7.05).
- Held at d 8.5 to s 1.6: behind the arch foot (s -16.05, to d 7.1) and booth (s -0.325, d 6.14, footprint r 1.75 in
  AbrajApron, r 1.5 measured). Clearance from every padded footprint is 0.61 m; from the measured booth 0.86 m. Paving
  ribbon runs to d 9 (`kOut`).
- Eases (smoothstep) to the throat rail's first post at x -2132 (s 14.63, d 6.53), exact point and normal; 43 spans of
  about 1 m. The existing rail is untouched.
- Foot height `abraj::bed(x) + 0.154` m, the throat rail's own offset (0.154 m at both ends; bed is level west of x -2090).
- Same `ironFence(...,0,1.04f,false)` black iron.

## Contact
One `RoadBarrier` per span (top 1.04 m above the foot), added only for this run. The rail's top bar cap (0.05 m wide,
flat, `kUp` normal, iron Metal) is tessellated in two coplanar halves meeting on the longitudinal centreline at exactly
`base + kUp * 1.04` (`ironFence(..., splitCap = true)`, this run only; V runs 0, w, 2w across), so each contact line is
a rendered triangle edge for `tests/check-roadfaces.sh`. Contact lines are unchanged; the other iron rails keep the
single-quad cap. The nearest other contact face is
121.6 m away; the throat rail has none, so none was added to it.

## Guards
Runs only in the draw phase of the real throat branch (`emitSplitter`), only when `abrajapron::frame` registers way
618291767 (exact nodes, 17 tags) and the throat rail starts at x -2132 with the join between s 10 and 20. Any other map:
no geometry, no faces.

## Checks
`tests/check-safliyarail.sh` (Linux): span count, start, hold, clearance, height, join, contact gap, iron present, and an
error control (an 18th tag on the way) with no new geometry and every other contact face identical.
Integration: apply the worker's `hook.patch` to `src/Roads.cpp` (one include, one call, one member, 27 lines).

## Caveat
Only 8 of 43 feet are on road-layer paving within 0.5 m per `RoadFootprint::onPaved`; the forecourt ribbon to d 9 is not
road-layer implicit pavement. Not checked against the Terrain/Landscape surface or on screen.
