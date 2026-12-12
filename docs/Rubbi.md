# Ras Bu Al Rubbi villas (Street 151)

Owner files: `src/RubbiPlots.hpp` (measured plots and the collision interface), `src/RubbiVillas.hpp` (meshes),
one call in `src/Landmarks.cpp`, `tests/RubbiTest.cpp`, `tests/check-rubbi.sh`. No map, terrain, road, Motion, renderer,
shared header or build change.

## What it is
The thirteen red-roofed beachfront villas wrapping the cul-de-sac of Ras Bu Al Rubbi (OSM way 770034967, Street 151),
south of the Isola approach. They replace the bare lawn of the construction landuse there. One landmark group, not a
generator: `rubbi::matches(map)` must find way 770034967 tagged `pearl=road` with its ends at (1782.57, 1288.60) and
(2037.07, 1340.63) within 10 cm, otherwise nothing is built. No other houses are generated anywhere.

## Survey and fit
Qatar Centre for GIS still `survey/udc12/georef/eastcape14.jpg` (1510 x 1130, centre 2090,1267, 635 m across; the
service squares the degrees, so z carries the 1.10 stretch). Roof centres were fitted on the full image (crop
466x520+438+578) and checked against the original. Compound walls:

* party walls: one line between each pair of neighbours through the midpoint of their roof centres, along the average
  facing of the two houses (the radial walls of the real plots); end walls 12 m to the side of plots 1 and 13;
* back wall 16 m behind the roof centre (the real coastal boundary wall line; the mapped land runs on 17-24 m to the sea);
* front wall perpendicular to the facing, as far forward as keeps 8.2 m from the mapped road centreline (1.87 m clear of
  the mapped pavement) and 1 m clear of the Landscape verge trunks and lamp columns.

The mapped road sits a few metres inside the photographed one, so the forecourts of the southern row are deeper than
the real ones; the lots match the photographed party walls and back wall closely (overlay checked on the crop).

| plot | roof centre x, z | facing (deg) | house | front depth (m) | gate side |
|---|---|---|---|---|---|
| 1 | 2053.14, 1314.97 | -128.2 | Square 16x15 | 20.2 | right |
| 2 | 2067.17, 1332.81 | -127.4 | Square 15.5x15 | 20.5 | right |
| 3 | 2080.76, 1351.14 | -124.3 | Square 16x15.5 | 24.4 | left |
| 4 | 2093.47, 1371.39 | -120.9 | Square 15x14.5 | 24.1 | right |
| 5 | 2104.43, 1390.68 | -109.2 | Cross 11.5x11 + 3.4 m wings | 25.7 | right |
| 6 | 2108.38, 1414.31 | -91.1 | Cross 11x11 + 3.4 m wings | 24.9 | right |
| 7 | 2105.31, 1436.01 | -70.9 | Cross 11.5x11 + 3 m wings | 27.0 | left |
| 8 | 2093.04, 1458.68 | -47.7 | Wing 13x13 + 4 m wing | 31.7 | right; house moved 0.5 m along u |
| 9 | 2072.87, 1471.70 | -22.7 | Wing 12x12.5 + 4 m wing | 33.4 | left |
| 10 | 2049.20, 1477.00 | -2.3 | Wing 12.5x12 + 4 m wing | 33.6 | right |
| 11 | 2025.08, 1473.63 | 19.9 | Wing 12x12 + 4 m wing | 34.0 | left |
| 12 | 2005.35, 1461.09 | 32.0 | Square 13x13 | 30.3 | left |
| 13 | 1986.50, 1449.52 | 31.5 | Square 13.5x13 | 25.5 | left |

Plot 1 is the northern one by the end of the road; the numbering runs round the cape clockwise to the western plot.

## Geometry
* Two-storey rendered block (warm limestone and render, six tints), darker stone plinth, string course, cornice, 0.9 m
  deep eaves with fascia and soffit, terracotta hip roof (pitch 0.42, ridge and hip caps; four plots have a pyramid).
  Cross plans (5-7) add two flat-roofed single-storey wings, wing plans (8-11) one rear side wing, as on the aerial.
* Windows and the entrance portico are shared meshes instanced on the facades: stone surrounds deep enough to read as
  shaded reveals, bronze frames, mullions and transoms, dark blue-green Glass set back 8 cm; upper windows with bronze
  balconettes or a wider casement depending on the plot. Ground windows are skipped behind the portico, the carport
  and the wings.
* Sheltered drive: flat stone carport slab on two round columns in front of the house on the gate side.
* Boundary: 2.1 m side and back walls, 1.5 m front wall with stone copings, mitred so every outer face is on the
  perimeter; a 4.4 m slatted bronze vehicle gate and a 1.1 m pedestrian gate between 2.2 m piers with small lanterns.
* Pale stone forecourt from the front wall to the house front, darker drive from the gate to the carport, rear
  terrace; clipped hedges inside the front wall either side of the gates. No signage, no cards.
* Contact shadows come from the real geometry (plinths, walls, carports, eaves); no shadow decals.
* Heights: Terrain lawn here is -0.105 m. Footings at -0.35, paving at +0.02 and +0.035.

## Bands and budget
Each plot has three meshes placed at `rubbi::origin(i)` with the plot yaw: near 0-140 m (full detail; windows and
portico instanced 0-140 m), mid 140-450 m (flat inset glazing, no copings, hedges or caps), far 450-2500 m (walls,
blocks, roof). The three share one bounds box (walls and ridge in all three), so the bands meet exactly.
43 meshes, 341 instances, 2.18 MB. Distance-band counts: 76,468 triangles and 17 batches with everything near,
62,110 on the Street 151 approach, 2,458 from the aerial camera. Landmarks total 18.39 MB (was 16.21 of 40); the
existing landmark view counts are unchanged (the group is beyond 2.5 km from all of them).

## Collision interface (RubbiPlots.hpp, portable, Pearl.hpp only)
* `rubbi::matches(map)`: gate everything on it.
* `rubbi::barriers()` / `rubbi::barriers(i, out)`: `Segment{P2 a, b; float height; Part part}`; per plot first the
  closed compound perimeter (8 chained segments: wall, gate, pier, gate, wall, side, back, side; gates shut) then the
  house walls. Motion needs only `Part::Wall` and `Part::Gate`.
* `rubbi::compound(i)`: the same perimeter as a closed convex ring (no repeated vertex, positive shoelace in x,z).
* `rubbi::house(i)`: house rectangles (main block first), `rubbi::insideCompound(x, z, margin)`: plot index or -1.
* `kData`, `origin(i)`, `toWorld`, `toLocal`, `gateSpan(i)`, `houseRects(i)`, `carport(i)` for anything finer.
The meshes are built from these functions, and the test checks that wall feet hit every perimeter vertex and house
walls every footprint corner within 1 cm, and that no plot vertex lies outside its compound.

## Checks
`bash tests/check-rubbi.sh` (Linux lane; `tests/run.sh` picks it up): map guard and clipping, convex closed rings,
no overlap between compounds, houses 1.65 m inside their walls, 8.2 m from any road centreline and 1.87 m from mapped
pavement, dry land off sea and beach, Landscape trunks and lamps 1.4 m clear, closed barrier chains, mesh/barrier
link, LOD bounds, validity, atlas rules, memory and view counts. `tests/check-landmarks.sh` still passes.

## Viewpoints (eye, yaw, pitch in degrees)
* north row from the road end: (2040, 1.6, 1352), 55, 4
* loop tip, east plots: (2072, 1.6, 1418), 92, 5
* south row from the curve: (2036, 1.6, 1434), 178, 5
* oblique over the cape: (2000, 70, 1350), 125, -32
* aerial as ground14/cap.png: (2090, 565.264, 1267), pitch -89.986, vfov 41.24

## Limits
* House heights, pitch, window rhythm, wings and gates are estimates; the still gives plan only.
* The road and lawn are as mapped. Southern forecourts are deeper than the real ones, and the strip between the back
  walls and the sea stays Terrain lawn (no beach strip; Terrain owns it).
* Neighbouring rings share their party line to within 8 mm (corners stored to the centimetre). Each plot owns its
  0.24 m wall inside its line, so party walls are 0.48 m thick in total.
* The native Metal pass covered all five listed views plus three low sun views. Motion uses the same closed rings as the renderer. The Linux driver test approached all 26 gates under power. Before adding the collision rings all 26 were passable. Afterwards the car stopped with its centre 2.35 to 2.65 m from each one.
