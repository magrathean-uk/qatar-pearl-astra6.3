# Marsa Malaz Kempinski arrival

Scope: the street-facing arrival of way 10705010 only. `src/MalazArrival.hpp` (namespace `pearl::landmarks::malaz`) is included by `src/LandmarksHotels.hpp` and called once from `marsa()` inside the existing 88-point survey guard, before the ring is edited. The palace shell, portico, flags, domes, shore grounds, map and roads are unchanged. The separate bronze horse court is described in [MalazHorse.md](MalazHorse.md).

## Evidence
- Film frames `survey/marsa16/v01-705..750` and `789..807`: from the bridge the copper water steps sit on the forecourt island, on the axis of the main arch, about 30 m in front of it (urn and arch scale in v01-735). Three copper treads fall towards the arriving car between cream diamond-tiled cheeks; clipped box balls stand in wide cream bowls on stepped tiled tiers; date palms and frangipani stand behind. v01-741 shows palms in round raised tiled planters, v01-744 to 750 low tiled beds with a row of box balls, a clipped hedge and brass bollard lights in front of the arched ground floor, v01-747 the scalloped stone bowl fountain beside the portico pier.
- Captures `builds/rc16bmac/drivegrid16/k7t0,8,22,36`: the island and crescent were bare paving and water, and the vestibule a flat bronze and glass wall.
- Map: the island carries the mapped fountain 771916807 (a butterfly-shaped pool that Terrain draws at y 0.34 with a 0.44 kerb). Its pinch at (-134.2, -665.2) is the cascade centre. The drop-off lane is 718313710, covered way 771886317 under the portico and 771886318 out.

Inference: the double-sided cascade spills into both lobes of the mapped pool. Only the bridge-facing side is filmed; the portico-facing side mirrors it so the departure view is not a blank back.

## What is built (world metres, +x east, +z south)
| Part | Where | Notes |
|---|---|---|
| Copper cascade | island (-134.2, -665.2), yaw of the portico wall p86-p1 (1.441 rad) | raised basin top 1.665 m, three treads each way (tops 1.25, 0.88, 0.51 m, run 1.2 m, widths 4.5 to 7.5 m), cheeks, planted tiled tiers and the gold sculpture. One mesh, band 0-1500 m |
| Urns with box balls | 6 on the cascade tiers | one Lod pair, near 0-190 m with hedge-card tufts, far to 900 m |
| Date palms in tiled planters | (-112.8,-660.6) (-112.8,-669.6) (-112.4,-651.2) (-112.4,-678.8) (-115.9,-643.4) (-116.1,-686.4) | Original six axes retained. See [MalazCourt.md](MalazCourt.md) for the other planters, shelf palms, spreading trees and distance bands |
| Facade beds | south of the portico (centre about -95.96, -652.03, 7.4 x 4.6 m) and north (about -96.7, -678.6, 5.4 x 3.7 m) | 1.45 m clear of the facade line, aligned with it; hedge, box balls, two bollard lights each |
| Bowl fountain | south bed, beside the portico pier | scalloped bowl on a stem in a tiled pool, batched with both beds to 620 m |
| Vestibule door screen | main portico frame (rear midpoint of p86-p1), local z 1.15-1.95, x +-4.9, on the 0.42 m threshold | three round arches 2.72 m wide, 0.8 m reveals, cream archivolts, bronze lattice heads, two torch sconces; existing door glass stays behind. 0-480 m |

The original 60 contact faces are unchanged. The octagons around the six planters reach 0.74 m, the bed outlines reach 0.48 m and the rectangle around the cascade reaches 1 m. The 21 new round planters each add eight faces. The two low planting shelves use three new faces each and share their back with the existing rectangle. All 234 faces start 0.2 m below grade.

## Cost and checks

The arrival uses ten meshes and 104 instances. The two beds and the little bowl share one static mesh with the original dimensions and world transforms. This keeps two mesh slots available for the spreading trees. The bowl now uses the 620 m bed cutoff. See [MalazCourt.md](MalazCourt.md) for measurements and the camera checks.

`tests/check-malazarrival.sh` covers the footprint guard, mesh validity, leaf UVs, instancing, finite bands, placement relative to the carriageway, flag bases, other fixtures and the hotel, planted foundations, contact heights and the glazed screen. It retains the ten mesh, 3 MiB and 220,000 near triangle limits. It includes the closing segment of each mapped ring. The 65 m route query radius leaves at least 10 m beyond every tested vertex.

## Approximations

- The facade beds and some planters sit on implicit paving, with collision faces around the masonry. The mapped paths remain open.
- The copper uses Tile and a thin Metal sheen and riser. The basin and bowl use horizontal Water.
- The planting layout follows the filmed silhouettes and mapped access. Individual species, the concealed side of the cascade and exact tree positions are inferred.
