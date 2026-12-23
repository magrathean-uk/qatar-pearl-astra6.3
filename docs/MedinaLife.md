# MedinaLife layer

Owner: MedinaLife worker. Files: src/MedinaLife.hpp (header only, portable C++23), tests/MedinaLifeTest.cpp and tests/check-medina.sh (lane test), this file. One include, one block and one sweep term in src/StreetLife.cpp.

## Integration
- `medina::build(scene, map, roadFootprint)` runs inside `streetlife::buildStats` right after `quays::build` and before the pedestrian sweep. World build order is unchanged.
- StreetLife turns `medina::paths()` into routes and `medina::walkers()` / `medina::standers()` into ordinary animated pedestrians (same gait, outfits and LOD). The sweep's walkable test also rejects `medina::blocked(x, z)`, so any schedule that would cross a terrace (generic walkers on mapped footway 771591903 included) is dropped.
- It reads the map (Sammach way 771591886, former TGI Friday's way 771591887, buildings, land and water), the Roads footprint, and the low parts of earlier static instances within the walk (Districts facade bays and plinths, Landscape trunks and lamp posts). It appends meshes and instances and never edits earlier ones.
- Read-only queries for tests: `items()`, `discs()` (blocking footprints), `paths()`, `walkers()`, `standers()`, `blocked()`, `cameraTracks()`. State is process global, rebuilt by every build.

## What it builds (restaurant walk, x 85..108, z 195..256)
Measured on the footprints: the clear walk runs 3.9 m off the shopfronts; facade rows sit at the nearest offset from 1.2 to 2.4 m that clears the Districts bays (in practice about 2 m), keeping at least 1.25 m to the walk centre line; nothing goes on the Roads kerbside pavement, carriageway, trunks or lamp posts, and nothing within 1.6 m of the townA, townB and townC eye paths (parasols 4 m).
- Sammach (seafood, west face, 26 m): ten teak two-tops in dark rattan chairs under the awnings, laid with grilled fish, lemon, bread basket, water, or laid with plates, napkins, cutlery and a rose (v05-0559). Door gap with walnut host stand, a waiter with a tray and a brass menu lectern; olive trees in terracotta pots at the ends.
- Sammach terrace island across the walk, south of the plaza tree: teak four-tops with mezze and kebab plates and two-tops, pyramid gas heaters on the outer side, gilded lattice boxes of bougainvillea at both ends and a chalk A-frame (v05-0240, v05-0037). No parasols there: townC looks straight across it.
- Coffee house in the former TGI Friday's unit (OSM marks it vacant; dressed so the townA/B frontage is not dead): marble bistro tables with scroll iron chairs, cups and croissants; brass-rimmed marble with natural rattan, karak tea glasses, a brass dallah and dates; three-tops with bentwood chairs, cake and water. North plaza: teak four-tops under an ecru square parasol and a cream round market umbrella, bougainvillea boxes, heaters, sago palm urns, a ficus standard, a stone urn topiary and an A-frame.
- About 38 seated diners (own static meshes, about 1000 triangles each): white and cream thobes with ghutra and agal, abaya and shayla, coral blouse and jeans, navy polo and chinos, T-shirt and jeans; forearms on the table or a cup raised. Roughly half the chairs taken, never all.
- Walkers on the clear walk: a Qatari couple (thobe and abaya) side by side, a visitor pair (T-shirt and polo) the other way, a resident in a cream thobe; on the north plaza footway a visitor couple and a woman in an abaya; two residents chatting by the coffee terrace.

## Budgets (check-medina, real map over Terrain, Roads, Districts, Landmarks, Landscape)
- 53 meshes, 2.19 MB unique geometry, 128 static instances; 27 table sets, 38 diners, 2 parasols, 5 planters, 4 potted trees, 3 menus, 4 heaters, 1 waiter, 1 host stand; 8 walkers, 2 standers.
- LOD: table sets detailed (tableware) to 55 m and simple to 200 m, diners and the waiter to 110 m, menus and the host stand to 120 m, canopies to 480 m.
- Medina triangles in shot along the film tracks: townA up to 59k, townB 60k, townC 74k; at least 14 table sets in every sampled frame.
- check-streetlife key views (Street 201, Abraj, Porto Arabia, Qanat) are unchanged; sweep drops 17 against 16 before (one generic walker on footway 771591903 now crosses the Sammach row).

## Checks
`bash tests/check-medina.sh` (lane test): minimum counts, at least six set designs and four diner outfits, every mesh validates, no atlas materials, geometry and instance budgets, deterministic rebuild, every footprint outside buildings and off carriageway and kerbside pavement, clear of trunks and posts, no coincident items, the walk and plaza footway clear for 1.2 m each side, film tracks clear and in-shot counts and triangles per sampled frame, four minutes of pedestrians on the walk never within 0.2 m of furniture or off walkable ground.

## Caveats
- Ground is taken as -0.03 for furniture and -0.018 for walkers (the Terrain path level); legs reach 7 cm lower.
- Parasols are kept 3.3 m off facades by footprint distance, not by the Districts awning geometry.
- Diners and the waiter are static; standers and walkers use the StreetLife animation.
- Software checks only; native Metal look at townA/B/C is for the lead.
