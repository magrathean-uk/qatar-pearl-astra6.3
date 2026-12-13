# PoolSplash: water at the foot of the slides

Drive 23 pool (OSM park 1033522181, Beach Centrale). `src/PoolSplash.hpp`,
`pearl::poolsplash::build(Scene&, const MapData&)`, called after
`poolslides::build(scene,map)`.

## What it adds
Original in-engine geometry in the PoolSlides venue frame (u, y, v), on the
PoolSlides origin and yaw, compared against survey/park31/ref-0.jpg:

- Two spill curtains either side of the central front stair. A 30 mm
  turquoise lip plate under the low tower deck front edge (u .05-.39, v 2.0,
  between the inner blue twin and the stair) and under the east deck front
  edge (u 4.62-5.78, v .6). 9 and 14 fine filaments leave the plate edge at
  .22-.38 m/s and fall under gravity (g 9.81) to the water at y .045; time of
  flight .61 s and .81 s. Filaments run unbroken for the upper 62-72 % of the
  flight, then break into fine drops.
- A thin moving film down both blue twins (u -1.3, -.45) from 0.2 m to the
  lip, following the trough floor, and down the last metre of the fast and
  flank runs. Film speed walks the chute: gravity on half the drop, 0.08 slide
  friction, clamped .4-3.2 m/s.
- The sheet slipping off each of those four lips: three filaments leave the
  trough end at the film's own speed and clock (flight continuity), landing
  .3-.6 m past the lip after .13-.19 s. These run to the water, so their drops
  share one break-up time (.985 T): one drop each, the largest radius, not a
  nest of four shells on the same clock.
- Filament ribbons face the flight direction turned 90 degrees up in its
  vertical plane: up where a spill leaves the plate level, towards the flight
  as it falls. Before 13 December 2026 the level first ring of each spill
  faced down and its first triangle wound against the normals (12 in the near
  band, mesh 339 in Landmarks).
- Fizz at every landing: low foam flecks (near band) and short ripple arcs
  spreading on the same clock.

Nothing leaves mid-air, crosses a post, arm, deck, stair or other chute, or
lands outside the pool; the test proves it against PoolSlides' own plan.

## Clock and admission
All marked vertices are Paint with medinaSpray::mark encoding, but U carries
`Flume` (3304) plus elapsed seconds, span `FlumeSpan` (5 s), disjoint from the
pools (3296), court (3298) and Boulevard (3300) clocks. `medinaSpray::flume()`
(portable, in MedinaSpray.metal.h) admits only: the two curtain columns, their
landing patches (y <= .12), a profile-following band over each blue twin, the
last metre of the fast and flank runs (clear of their posts) and a .7 m disc
half a metre past each of the four lips (y <= .34). Admitted volume is 0.25 %
of a 26 x 26 x 3.3 m box round the apparatus. No other mask changed.
animate() gains only the `pool` clock branch; no new pass, no Pearl.metal edit.

## Bands and budget
Near 0-95 m: 2,655 vertices, 155,928 B. Mid 95-240 m (every other filament,
no drops or foam): 513 vertices, 28,608 B. Total 184,536 B against the
260,000 B cap; nothing past 240 m. Both bands share one AABB
(pooldetail::shareBounds) so the LOD centres match.

## Fail-closed
Adds nothing unless poolsite::valid(map) holds, the slide plan still matches
the outlets (chute order and names, lip heights, deck levels and edges), and
both bands build complete within their caps. A triangle whose vertex normals
do not clearly agree with either winding (Geo::validate's .3 rule) fails the
build closed.

## Check
`bash tests/check-poolsplash.sh` (Linux, ulimit -v 1600000, timeout 100):
guard (empty, each control missing/duplicated/moved/retagged, altered plan),
determinism, origin/yaw/bands, projection against poolsite::world, ballistic
fit and flight-time progress for every filament, landing on y .045 more than
3 m inside the surveyed water edge, film-to-lip continuity, clearances,
film on the trough floor, Geo::validate on each band (as Landmarks), winding
stricter than it (summed normal above .3 and every corner normal in front of
its face), no degenerate, duplicate or coincident triangles, no drops nested on
one clock, materials,
heights, admission of every marked vertex and rejection of stair treads,
posts, deck tops, chute walls, other exits and other spray sites.
