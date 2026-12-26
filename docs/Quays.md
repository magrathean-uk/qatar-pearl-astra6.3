# Quays layer

Owner: Quays worker. Files: src/Quays.hpp (header only, portable C++26), tests/check-quays.sh (lane test), this file. One include and one call in src/StreetLife.cpp.

## Integration
- `quays::build(scene, map, roadFootprint)` runs inside `streetlife::buildStats`, right before the pedestrian sweep, so the World build order is unchanged (StreetLife after Terrain, Roads, Districts, Landmarks and Landscape). The sweep drops walkers whose schedule crosses `quays::blocked(x, z)`.
- It reads the map (canal water rings, land, buildings, paths, bridges, cafe and restaurant POIs), the Roads footprint and the static instances already in the scene. Low parts (below 2.2 m) of nearby instances become local-box obstacles: Terrain railing panels and piers, Landscape trunks and lamp posts, Districts pieces, StreetLife props. It appends meshes and instances and never edits earlier ones.
- Read-only queries for tests: `quays::items()` (kind, position, yaw, plan radius), `quays::venues()`, `quays::blocked()`. State is process global and rebuilt by every build.

## What it builds
Canal-front cafe terraces on the Qanat Quartier quays, matched to the canalwalk survey (v04-0138, -0183, -0213, -0258, -0288, -0393) and seen from the Street 201 crest (west, westclose, lcstop) and the Corso Venezia bridges (market3, the south bridge).
- Every canal quay edge is sampled each metre; the land normal is probed to the first facade. Frontage 5 to 45 m deep, unbroken by roads, water or a facade corner, is split into venues of 8 to 15 m with 4 to 13 m between them. A venue within 22 m of a mapped cafe or restaurant (Artist Cafe, Aviator Lounge, Breakfast Club, Roastado, Seventy West and others) is always kept; others about two in three.
- Frontage 7.5 m or more: rail terrace. One or two rows of table sets between the railing and a clear walk in front of the shops, an open square parasol through every other table, brass stanchions with burgundy rope along the walk with an opening, a walnut host stand with a brass lamp, a black iron floor lantern by it, planters closing the terrace ends, sometimes a furled parasol.
- Frontage 5 to 7.5 m: shopfront terrace. One row of tables against the facade under the Districts awnings, no parasols, clear walk by the railing.
- Frontage 14 m or more (the broad plazas): 5.6 m square white or teal umbrellas over groups of four table sets.
- Templates: five table sets (round marble on cast iron with two or three scroll-back iron chairs and cushions; square teak with four or two dark rattan chairs; marble with brass rim and two natural rattan chairs), brass hurricane lanterns on most tables, square parasols in burgundy, teal, marine, Qanat green and ecru with ribs, scalloped valances and white base weights, furled parasols, teak hedge troughs and cream stone urns with topiary balls, host stand, stanchion, floor lantern.
- Never: in or over water (0.85 m off the coping and its railing), inside buildings or within 0.3 m of a facade, on carriageway or pavement, within 6.5 m of a footbridge or road bridge end, across paths crossing the quay, on trunks or lamp posts (parasol canopies 1.9 m off tall ones, 3.3 m off facades so they clear the awnings), overlapping each other. A venue with fewer than two tables that fit is dropped whole. Residential streets get nothing.

## Budgets (check-quays, real map over Terrain, Roads, Landscape)
- 59 meshes, 0.95 MB unique geometry, 963 static instances (limit 10 MiB, 3500). About 190 ms build.
- 44 venues (12 at cafe POIs): 239 table sets, 71 parasols, 21 plaza umbrellas, 40 planters, 40 host stands, 91 stanchions, 40 lanterns.
- LOD: detailed to 70 m, simple table sets to 260 m and canvas to 480 m (umbrellas to 600 m), host stands and lanterns to 140 m, stanchions and ropes to 84 m.
- Quay triangles in view (band and frustum, no occlusion): west 24k, lcstop 22k, market3 28k, canal2 20k. check-streetlife's Qanat key view is 57k in total (limit 100k).

## Checks
`bash tests/check-quays.sh` (lane test): every mesh validates, no atlas materials, geometry and instance budgets, minimum counts, every footprint dry, outside buildings, off the carriageway, no overlaps, no tall trunk inside a footprint, bridge ends clear, items in view at the Street 201 and Corso Venezia poses, triangle budget per view, deterministic rebuild. check-streetlife covers the pedestrian sweep and total budgets with the terraces in place.

## Caveats
- Ground is taken as -0.035 (between city infill -0.105 and paths -0.018); feet reach 7 cm lower so nothing floats on the lower pavers.
- Parasol canopies and awnings are kept apart by distance to the footprint, not by the Districts awning geometry.
- Obstacles come from instances only. Districts or Landmarks geometry merged into large chunk meshes is not seen; building rings cover facades.
- Software look-dev renders only; native renders at the named poses are for the lead.
