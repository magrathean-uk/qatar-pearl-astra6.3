# Street 100 right park edge

Drive 23, eastbound on Pearl Boulevard (Street 100) after the Viva Bahriya water garden, frames Q_8976 to Q_9149. Terrain adds a warm pale pink paver extension behind the kerbside walk, a narrow planted soil strip in the three flower runs and the muted teal-green lane behind the beds. It adds no plants, lamps, cars, solids or road surface. Roads, the existing walk, lane marks, access and junctions are unchanged. Only the right-hand side of this one street is touched.

## Set-out for the other layers

Stations are metres along the mapped eastbound centreline; way 151530016 starts at s = 2259.4 (the EastLawn stations). Signed d is positive to the driver's **right**. The modelled asphalt edge is at d = 3.39 to 3.40 and the outer edge of the existing 1.5 m walk at d = 5.13 to 5.14, top +0.1464.

| Band | d (m) | Finish | Grade (m) |
| --- | --- | --- | --- |
| Paver extension | walk edge - 0.04 to 7.96 | Pavers, warm pale pink | +0.150 at the walk, rising 0.7 % to +0.170 |
| Planted strip, flower runs only | 7.96 to 8.74 | Sand, dark soil tint | +0.170 level |
| Teal-green lane | 8.74 to 10.85 | Concrete, muted teal tint | +0.170 level |
| Outer return | 10.85 (or the tapered edge) | Concrete, vertical | down to -0.130 |

The paver extension runs from s = 2302 to 2734 and tapers smoothly into the walk over 4 m at each end (see the end section below). Each lane runs 1.5 m past its flower run, with quarter-round ends of 2.5 m back into the paver edge. Outside the runs, where there is no bed, 7.96 to 8.74 is paver.

**Supported flower intervals** (planted soil, d 7.96 to 8.74, top y = +0.170, centre d 8.35), as measured from the rendered mesh and TerrainField:

- s 2311.31 to 2362.66
- s 2485.33 to 2509.65
- s 2531.33 to 2626.67
- s 2627.32 to 2677.67 (end section; soil only until ParkPetals adds this span to its measured list)

Use d 7.97 to 8.73 for plant stems so that the pink and teal borders stay visible. Sink feet slightly below +0.170. The lawn and palm break from s 2365 to 2483 and the gap from s 2512 to 2529 stay open beyond d 7.96. TerrainField returns Ground::Paved on paving and lane, and Ground::Land on the soil, with the exact height of the rendered triangles.

## End section to the Floresta sign (s 2638 to 2734)

Drive 23 frames Q_9156 to Q_9186, the garden33 driver stills and the treeBed33 top-down survey. Stations carry on past the end of way 151530016 (s = 2688.4, computed from the way) along way 1293795419 from their shared node. `src/WalkEnd.hpp` holds that axis and its guards.

| s | Pavers | Soil | Lane |
| --- | --- | --- | --- |
| 2627.0 | to 8.74 (0.6 m paver joint) | none | 8.74 to 10.85 |
| 2627.3 to 2677.7 | to 7.96 | 7.96 to 8.74 | 8.74 to 10.85 |
| 2678 to 2690 | to 8.74 | none | 8.74 to 10.85 |
| 2690 to 2700 | outer edge eases 8.74 to 7.96 | none | eases off the pavers onto park path 911504874, 2.11 m widening to 2.8 m |
| 2700 to 2730 | to 7.96, grass between | none | 2.8 m centred on path 911504874 (d 10.9..13.7 at 2708, 15.3..18.1 at 2718, 17.75..20.5 at 2726), pushed to d 15.3 or more within 3 m of the sign at s 2717.6 (4 m ease); quarter-round end 2727.5 to 2730 |
| 2730 to 2734 | taper into the walk | none | none |

The 2627 joint keeps the third ParkPetals run at exactly 2531.33 to 2626.67, so its plan and test are unchanged. The lane covers the 2 m OSM footway 911504874 behind the sign instead of running beside it. The sign feet (x 1139.376 z 4.603 at d 10.0 and x 1135.827 z 7.574 at d 14.6) and everything within 0.5 m of them stay on the old ground; between the pavers (7.96) and the lane the old ground is untouched. The transverse footway 911504879 crosses at s 2699 under the pavers and lane. The lane's top and returns follow the same rules as the old section (level +0.170, returns to -0.130).

Plans, tried in order, each validated by the full kerb, obstruction and lane checks:

1. Full, to s 2734 with the bend: needs way 1293795419 (tags, centimetre fingerprint 0x5df34dca, shared node with 151530016) and path 911504874 (footway, width 2.0, fingerprint 0x50114981).
2. Short, to s 2696 with the lane ending at 2694, before path 911504879: needs 1293795419 only.
3. The original s 2302..2638 layer, bit for bit.

A failed plan is recorded in `Surface::skipped`, never in `notes`, so ParkPetals keeps planting. The current map builds plan 1.

## Evidence and approximations

The flower-run stations and the band offsets come from the brief's 3D solve and the frames (rightScenes30, curbs30/r9006..r9144). The solve placed the flower centre at d +9.9 to +10.5 with a known outward error of about 1 m. The bands use the brief's corrected offsets. The brief's paver start of d 4.98 is inside the modelled walk. The extension instead starts 4 cm over the walk's actual outer edge and sits 3.5 mm above it, so that the seam cannot open. The 2 cm joints in the brief (7.95/7.97 and 8.73/8.75) are shared edges at 7.96 and 8.74.

## Integration and checks

`src/EastWalk.hpp` is private to Terrain. Terrain builds it once after EastLawn, and TerrainField queries it before the median garden. The layer is disabled if any of these checks fails:

- the seven EastLawn control ways keep their tags and centimetre fingerprints;
- the asphalt edge from RoadFootprint stays between d 3.25 and 3.55 at every row;
- no building, carriageway, trench, water or non-land lies anywhere in the band.

A mapped path that crosses the planted strip at more than 35 degrees to the road opens the bed to paving at that point. Paths running along the strip do not.

The layer is six chunks of about 85 m (181,272 bytes, far distance 2500 m; 110,520 before the end section, so +70,752). Terrain is at 56,943,996 bytes, 710.6 KiB below 55 MiB.

Run `bash tests/check-eastwalk.sh` in a Linux stage with src, tests and assets/pearl.map. It checks:

- registration and fail-closed cases (a moved node, a building, a new crossing path);
- mesh validity, winding against the normals and a top slope of at most 0.7 %;
- shared seams, with only the inner edge left open and every inner edge over the walk;
- every outer edge meeting its return;
- no gap to the walk at any 2 m station, and clearance from the road and from other terrain;
- TerrainField agreement at every triangle;
- band stations, the open lawn break, the ends, the open crossing at s 2530, the budget and the coverage;
- the end section: the 2627 joint, the strip to 2678, the lane width and grass gap behind the sign, nothing within 0.5 m of either sign foot, and fallback to the old layer with 1293795419 moved or absent, and to the short plan with path 911504874 changed.

`bash tests/check-endwalk.sh` runs check-eastwalk, check-parkpetals and check-terrain in parallel under `ulimit -v 2700000` and a 200 s timeout each.

## Known conflicts

- The new strip at s 2627.32 to 2677.67 is bare soil until ParkPetals adds that span to `measured` (and its test scan and run count). Its rows and `Surface::sample` already report Ground::Land at +0.170 there.
- OSM footway 911504874 lies at d 11.2 to 11.6 (2 m wide) beside the attached lane from s 2669 to 2700, so a strip of it stays visible outside the lane, as with 769704857 before it.
- ParkDates copies the old s 2302..2638 outline; trees it places beyond s 2638 are not checked against the new paving.

- OSM footway 769704857 at +-0.018 runs under the bed and lane in the first two runs, where it is hidden. In the third run it lies at d 11 to 13, just outside the lane. That leaves a second, low path and a step of up to 19 cm at the lane's outer return. At s 2528 to 2533, its transverse leg meets the start of the lane taper.
- In the lawn break and the 2512 to 2529 gap, the old land hardstand at -0.105 remains between d 7.96 and the grass edge, about d 10 to 12.
