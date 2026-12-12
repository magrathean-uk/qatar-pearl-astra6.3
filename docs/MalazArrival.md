# Marsa Malaz Kempinski arrival

Scope: the street-facing arrival of way 10705010 only. `src/MalazArrival.hpp` (namespace `pearl::landmarks::malaz`) is included by `src/LandmarksHotels.hpp` and called once from `marsa()` inside the existing 88-point survey guard, before the ring is edited. The palace shell, portico, flags, domes, shore grounds, map and roads are unchanged. The giant horse is not modelled yet.

## Evidence
- Film frames `survey/marsa16/v01-705..750` and `789..807`: from the bridge the copper water steps sit on the forecourt island, on the axis of the main arch, about 30 m in front of it (urn and arch scale in v01-735). Three copper treads fall towards the arriving car between cream diamond-tiled cheeks; clipped box balls stand in wide cream bowls on stepped tiled tiers; date palms and frangipani stand behind. v01-741 shows palms in round raised tiled planters, v01-744 to 750 low tiled beds with a row of box balls, a clipped hedge and brass bollard lights in front of the arched ground floor, v01-747 the scalloped stone bowl fountain beside the portico pier.
- Captures `builds/rc16bmac/drivegrid16/k7t0,8,22,36`: the island and crescent were bare paving and water, and the vestibule a flat bronze and glass wall.
- Map: the island carries the mapped fountain 771916807 (a butterfly-shaped pool that Terrain draws at y 0.34 with a 0.44 kerb). Its pinch at (-134.2, -665.2) is the cascade centre. The drop-off lane is 718313710, covered way 771886317 under the portico and 771886318 out.

Inference: the double-sided cascade spills into both lobes of the mapped pool. Only the bridge-facing side is filmed; the portico-facing side mirrors it so the departure view is not a blank back.

## What is built (world metres, +x east, +z south)
| Part | Where | Notes |
|---|---|---|
| Copper cascade | island (-134.2, -665.2), yaw of the portico wall p86-p1 (1.441 rad) | raised basin top 1.665 m, three treads each way (tops 1.25, 0.88, 0.51 m, run 1.2 m, widths 4.5 to 7.5 m), cheeks, two tiled tiers per side. One mesh, band 0-1500 m |
| Urns with box balls | 6 on the cascade tiers | one Lod pair, near 0-190 m with hedge-card tufts, far to 900 m |
| Date palms in tiled planters | (-112.8,-660.6) (-112.8,-669.6) (-112.4,-651.2) (-112.4,-678.8) (-115.9,-643.4) (-116.1,-686.4) | reuses `resort::datePalm` near/far, 0-310-1450 m; planter 0-700 m |
| Facade beds | south of the portico (centre about -95.96, -652.03, 7.4 x 4.6 m) and north (about -96.7, -678.6, 5.4 x 3.7 m) | 1.45 m clear of the facade line, aligned with it; hedge, box balls, two bollard lights each |
| Bowl fountain | south bed, beside the portico pier | scalloped bowl on a stem in a tiled pool, 0-260 m |
| Vestibule door screen | main portico frame (rear midpoint of p86-p1), local z 1.15-1.95, x +-4.9, on the 0.42 m threshold | three round arches 2.72 m wide, 0.8 m reveals, cream archivolts, bronze lattice heads, two torch sconces; existing door glass stays behind. 0-480 m |

Hard contacts (`Scene::barriers`, 60 faces): an octagon round each palm planter (top 0.74 m), the outline of both facade beds (0.48 m) and a rectangle round the cascade (1.0 m). Faces start 0.2 m below grade.

## Cost
10 meshes, 35 instances, about 0.44 MB, 6.1k mesh triangles, 11.4k near-band instanced triangles. All bands have a finite cutoff.

## Checks
`tests/check-malazarrival.sh` (portable, Linux lane): mesh validity and leaf UV guard; instancing; no vertex below 4.6 m on a carriageway; 1.77 m to the nearest mapped carriageway edge and drop-off lane; nothing inside the hotel ring (vestibule excepted); 0.73 m to the nearest existing flag, tree or post base; bases 0.09 m or more below terrain; cascade 6.2 m inside the roundabout lane edge; barrier heights 0.3-1.2 m above grade and off the carriageway; vestibule inside the column line, on the threshold. Regression: `check-landmarks.sh`, `check-resort.sh`.

## Approximations
- The beds stand on Roads' implicit pavement in front of the facade (290 vertices report onPaved); they are fenced by barriers and stay 1.77 m or more from the lanes.
- Wet copper is Tile plus a thin Metal sheen and riser, not Water, so the falling sheets read on slopes. The top basin and bowl are horizontal Water.
- Frangipani, the brand sculpture and the cloud-pruned topiary are not modelled. The giant horse is out of scope.
