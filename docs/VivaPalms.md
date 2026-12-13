# Viva Bahriya roundabout palms

The roundabout on Pearl Boulevard at the Viva Bahriya bend (OSM 151530026, three 3.4 m lanes; garden 1037325235) has a 4 x 4 checkerboard on its inner grass island: eight basins with jets and eight date palms. The generic garden pass used to plant a small random forest there. `src/VivaPalms.hpp` removes that planting and places the eight measured dates. The basins, jets, water, paths, hedges and everything else below the crowns belong to a separate pass.

## Frame

Sources: eastCircle26 photogrammetry Q_8928 to Q_8988, the lead's registration on the north-up Qatar satellite, and scripts/basinPlan26.txt.

- Fitted centre (723.945, -215.842), pinned to the OSM ring. The site u axis is turned 36.44° from east towards south, so u = (cos, sin) and v = (-sin, cos) in (x, z).
- Cell i = 4 * row + col. Local u = (col - 1.5) * 7.5 and v = (row - 1.5) * 7.5. Palms stand at cells 1, 3, 4, 6, 9, 11, 12 and 14, and basins at the other eight.
- The feet match the basinPlan26 solved positions to 0.01 m, at radii of 5.30, 11.86 and 15.91 m. The ring's inner kerb is at 24.6 m and the grass island at about 23 m.
- Registration checks the ring road, the ring area polygon and the garden. For each it checks the id, the closed flag and node count, the key tags (roundabout, secondary, 3 lanes, asphalt, 3.4 m lane width, leisure=garden) and an FNV fingerprint of the ordered centimetre coordinates. Every node must also lie within a radius band around the fitted centre. If anything differs, the pass places nothing.

## Pass

The pass runs immediately after `eastdates_place::place`, near the end of `landscape::pack::populate`.

1. It removes generic kit instances rooted within 23 m of the centre: palms, broadleaves, kit lamps, hedge pieces, shrubs, beds and tufts, at every LOD. It then removes the Motion solids at the removed trunk and lamp feet and decrements the layer counters. Benches stay (there are none on the island). Instances that the EastDates median frame also claims are left to EastDates: one shrub at r 21.78 m, s 2199.8. That frame is built from way geometry alone, so the split still holds on EastDates' control map.
2. It seats eight dates on kit stocks 4 (8.4 m) and 1 (7.4 m). Each is scaled vertically to its tip (8.8 to 10.6 m above world zero) with a width of 0.95 to 1.05 and a yaw from the table. The stem seat is +0.08 m, as in EastDates, with the stem running 0.25 x sy deeper. Each palm has one `PalmTrunk` solid of radius 0.33 x width and uses the generic palm LOD bands 0-52, 46-175 and 165-680 m. That makes 24 instances and no new mesh.

## Linux measurements (`bash tests/check-vivapalms.sh`)

| Measurement | Result |
| --- | ---: |
| Dates placed / measured | 8 / 8, no vetoes |
| Generic removed: instances (palms, trees, lamps, low pieces); solids | 71 (13, 5, 0, 14); 18 |
| Instances added | 24 |
| Landscape instances (cap < 64,700) | 64,446 -> 64,399 |
| Mesh count / bytes | 575 / 36,583,668 unchanged |
| Crown tips | 8.80 to 10.60 m |
| Foot error against the formula | 0.0000 m |
| Stem foot vs present Terrain (-0.055 m) | <= -0.089 m (buried) |
| Fronds below 4.5 m, furthest from centre | 18.56 m (kerb 24.6 m) |
| Stocks / yaws | 2 / 8 |

The test also checks the following:

- Moving one node of any of the three guarded ways makes registration fail.
- The control map changes only the surface of the ring area polygon. Every Landscape instance off the island is identical and in the same order on both maps, and the off-island solids are unchanged.
- The difference on the island is exactly the removed generic instances plus our 24. No generic kit mesh is left on the island.
- The only non-bench solids on the island are the eight trunks.
- The EastDates median rows (47 dates and 21 standards) are unchanged. `tests/check-eastdates.sh` stays green.

## Limits

- The tip heights and the split between the two stocks are read from the stills, about 9 to 10.6 m. They are not photogrammetric heights. Adjust `kPalms` if a measured crown cloud becomes available.
- The far skyline chunk meshes (beyond 680 to 730 m) still contain the removed generic crowns, as with EastDates. Removing them would change chunk mesh bytes.
- Terrain inside the ring is at -0.055 m today. When the island is raised to +0.17 m, the stems stay buried (foot <= -0.14 m) and the seat is 0.09 m under the grass.
