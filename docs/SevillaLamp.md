# Street 181 mouth standard

Drive 23 (World Driving Tours, Q_8658 to Q_8666, levelled Q_8664) shows a dressed double swan-neck standard on the short raised paver median at the mouth of Street 181, just before the 80/60 disc, column and pins of `src/EastSpeed.hpp`. It is the same standard as the 21 on the east median (`docs/EastDates.md`): two lanterns on swan necks across the road, two balls of hot pink flowers on short chains and the paired flags. It was the one missing from the row. `src/SevillaLamp.hpp` adds it; `src/Landscape.cpp` gains the include and one call after `eastdates_place::place`.

## Seat

Stations are axis26 eastbound stations (docs/EastPaint.md). Before s 1644.28 they run along approach 1083260460, as in docs/EastSpeed.md. d is negative on the driver's left. The optical solve puts the lamp at s 1636.898 but drifts about 2.6 m sideways here, so only its station was used; the offset comes from the game mesh probes (eastTerrain28, eastT28).

| | Value |
| --- | --- |
| Station, offset | s 1635.00, d -4.70 |
| World x, y, z | 149.150, 0.1396, -130.310 |
| Shift from the eye-witness station | 1.90 m back (limit 2 m) |
| Paver top under the plinth (17 probes, built Roads and Terrain) | 0.1393 to 0.1442 m, all Pavers |
| Nearest asphalt, built Roads mesh (180 bearings, 1 cm steps) | 1.220 m |
| Nearest carriageway across the median, RoadFootprint | 1.300 m (eastbound), 1.220 m (westbound) |
| Lowest margin of any vertex below 4.5 m to that asphalt | 0.049 m (basket rim, over the kerb) |
| Mapped centreline clearance (generic Landscape index) | 0.965 m |

The paver strip here is only about 2.5 m between asphalt edges, so 1.22 to 1.30 m is the most the crown gives. The brief's first seat (s 1637, d -4.85) was 1.12 m from asphalt. At s 1637 the right-hand basket crosses the eye rays to the disc from the median lane at 30 m, so the seat moved back to s 1635, where every ray stays clear. The generic mapped-road index overlaps the junction mouth (its half widths are not trimmed there), so the pass vetoes only a seat inside a mapped carriageway and the test holds the built asphalt to 1.2 m.

## Build

- Pole: the undressed kit double swan-neck `Kit::lamp[4]` at 1.25, near 0 to 95 m and far 89 to 560 m, as on the east row.
- Dressing: the two dressing meshes the east median pass added, found on the 1684 standard's own instances. No new mesh, no basket geometry copied. Near 0 to 95 m, far 89 to 420 m.
- Yaw: necks across the road. It is half turned against the 1684 standard, so the flags alternate along the row as filmed.
- Tint: the east row's per-pole shift between pinks.
- Contact: one `Lamp` solid of 0.275 m, as on the east row. Motion takes it and does not count it as in a lane.
- Night: the kit heads carry `Lamp` material, so the night pass gives this pole one pool, as it does on the 1684 standard.

## Guards

The pass places nothing unless the east median pass registered (chain 151530856, 1028088163, 151530016 and opposite ways 151530020, 151530018, with ids, node counts, end nodes and tags) and approach 1083260460 matches: 2 nodes at the surveyed node and joint to 5 cm at height 0, road, secondary, one-way, 2 lanes, 6.8 m, asphalt, no bridge, tunnel, junction or layer. It also stops if the dressing meshes cannot be found, if any Landscape solid lies within 1.2 m of the seat plus its radius, or if the seat is off land, in water, inside a mapped carriageway, within 2 m of a building or beside a parked car.

## Linux check (`bash tests/check-sevillalamp.sh`)

| Measurement | Result |
| --- | ---: |
| Instances added / Landscape total (cap < 64,700) | 4 / 64,445 |
| Meshes and mesh bytes | unchanged, 36,680,052 B |
| Every other instance and solid vs the control map | identical, same order |
| East median standards, dates and counters | 21, 47, unchanged |
| Disc rays blocked, both lanes, 5 to 30 m (26,884 rays) | 0 |
| Disc rays blocked from the median lane, 32.5 to 60 m (of about 600) | 2 to 99 |
| Disc rays blocked from the right lane (none before 47.5 m), 47.5 to 60 m | 1 to 43 |
| Nearest sign contact (near pin) | 4.58 m gap |
| Nearest other Landscape solid | 12.32 m gap |
| Other Landscape geometry below 5 m within 2 m | none |
| Lane runs s 1618 to 1662, both lanes | no contact, no hit |
| Night pools at the seat (1684 standard) | 1 (1) |

The control map changes only the approach's surface tag, which only this registration reads in Landscape. On it the standard is absent and every other placement is the same. Approach node, lanes, bridge, an extra node and a westbound surface change each suppress it.

`check-eastspeed` passes unchanged: 16/20 and 13/20 inks from the median lane at 20 and 25 m, as before (the column hides the rest). `check-eastdates` fails only its two whole-layer comparisons of instances and solids outside its stretch. They count this standard's 4 instances and 1 solid, since it is outside that stretch and placed only when the stretch registers. Everything else in that test passes.

## Caveats

- Beyond 30 m the far basket and pole hide part of the disc from the median lane, as the real standard does in Q_8658.
- The basket rim reaches to 0.05 m of the asphalt line at 2.5 m and above, over the kerb, as the 1684 standard's do over its divider.
