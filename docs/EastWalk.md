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

The paver extension runs from s = 2302 to 2638 and tapers smoothly into the walk over 4 m at each end. Each lane runs 1.5 m past its flower run, with quarter-round ends of 2.5 m back into the paver edge. Outside the runs, where there is no bed, 7.96 to 8.74 is paver.

**Supported flower intervals** (planted soil, d 7.96 to 8.74, top y = +0.170, centre d 8.35), as measured from the rendered mesh and TerrainField:

- s 2311.31 to 2362.66
- s 2485.33 to 2509.65
- s 2531.33 to 2626.67

Use d 7.97 to 8.73 for plant stems so that the pink and teal borders stay visible. Sink feet slightly below +0.170. The lawn and palm break from s 2365 to 2483 and the gap from s 2512 to 2529 stay open beyond d 7.96. TerrainField returns Ground::Paved on paving and lane, and Ground::Land on the soil, with the exact height of the rendered triangles.

## Evidence and approximations

The flower-run stations and the band offsets come from the brief's 3D solve and the frames (rightScenes30, curbs30/r9006..r9144). The solve placed the flower centre at d +9.9 to +10.5 with a known outward error of about 1 m. The bands use the brief's corrected offsets. The brief's paver start of d 4.98 is inside the modelled walk. The extension instead starts 4 cm over the walk's actual outer edge and sits 3.5 mm above it, so that the seam cannot open. The 2 cm joints in the brief (7.95/7.97 and 8.73/8.75) are shared edges at 7.96 and 8.74.

## Integration and checks

`src/EastWalk.hpp` is private to Terrain. Terrain builds it once after EastLawn, and TerrainField queries it before the median garden. The layer is disabled if any of these checks fails:

- the seven EastLawn control ways keep their tags and centimetre fingerprints;
- the asphalt edge from RoadFootprint stays between d 3.25 and 3.55 at every row;
- no building, carriageway, trench, water or non-land lies anywhere in the band.

A mapped path that crosses the planted strip at more than 35 degrees to the road opens the bed to paving at that point. Paths running along the strip do not.

The layer is four chunks of about 85 m (110,520 bytes, far distance 2500 m). Terrain is at 53,869,224 bytes, 3.7 MiB below 55 MiB.

Run `bash tests/check-eastwalk.sh` in a Linux stage with src, tests and assets/pearl.map. It checks:

- registration and fail-closed cases (a moved node, a building, a new crossing path);
- mesh validity, winding against the normals and a top slope of at most 0.7 %;
- shared seams, with only the inner edge left open and every inner edge over the walk;
- every outer edge meeting its return;
- no gap to the walk at any 2 m station, and clearance from the road and from other terrain;
- TerrainField agreement at every triangle;
- band stations, the open lawn break, the ends, the open crossing at s 2530, the budget and the coverage.

## Known conflicts

- OSM footway 769704857 at +-0.018 runs under the bed and lane in the first two runs, where it is hidden. In the third run it lies at d 11 to 13, just outside the lane. That leaves a second, low path and a step of up to 19 cm at the lane's outer return. At s 2528 to 2533, its transverse leg meets the start of the lane taper.
- In the lawn break and the 2512 to 2529 gap, the old land hardstand at -0.105 remains between d 7.96 and the grass edge, about d 10 to 12.
