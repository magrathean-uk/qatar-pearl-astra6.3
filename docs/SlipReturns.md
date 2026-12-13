# Safliya exit and Lagtaifia merge

The mapped bends sit between junctions of very different lengths. At the Safliya exit the generic junction takes 32 m of the slip and only 6.43 m of the through link. At the Lagtaifia merge it takes 26.05 m and 5.28 m. The straight line between each pair of cuts put a raised kerb across the running lane. The government aerials centred on (−48, −213) and (−2480, −379) show the branches sharing road space before there is room for a divider.

## Construction

`SlipReturns.hpp` treats the merge as a fork viewed in reverse. It follows the actual edge of the short ribbon into the adjoining junction. Offsetting that edge and the facing slip edge by the same 800 mm gives the centre of a tangent island nose. Paired sections ease around the bend to the existing 3.10 m ribbon. The near and distant meshes and the road footprint use the same junction boundary. The distant mesh keeps the bend stations. The original junction trims, traffic graph and paint positions stay in place.

* **Safliya, way 1113582833.** The slip shares the right edge of 1275689839 and part of the next return. The rounded divider opens into two walks around a planted verge. The west walk has a low landing for 1462537055, then both kerbs drop at the 2 m crossing on 771845185.
* **Lagtaifia, way 1041346605.** One paved island follows the slip, Al Safliya Street and 1293828228. The 2.5 m cycleway 1030603503 turns on the island and continues to the main carriageway. Its two legs meet on the angle bisector. The short receiving link on 843404343 has only 144 mm left between its two junction cuts, below the ordinary 300 mm ribbon minimum. The merge reaches the following junction's exact mouth.

The road builder replaces the affected corners before triangulation and omits only the corresponding generic edge strips and gore fills. Stone fronts drop from 120 mm to 8 mm, with 1.3 m transitions and 12 mm landings. The crossings are unmarked. No extra sheet of asphalt covers the pavement. Each fit checks its own mapped bends, path connections, neighbouring arms, widths, trims and edge handoffs. Missing or changed geometry leaves that site with the generic construction.

## Reproducing the measurements

Run `bash tests/check-slipreturns.sh` on Linux. The probe uses Motion's actual lane and connector samples. Only the probe translation unit uses `-fno-access-control`. The comparison scene changes the two crossing way IDs in memory to select the generic returns, keeping the road data and traffic samples identical. The test intersects indexed triangles in world space, checking the asphalt at street level and higher geometry separately. A second base deck inside either slip also fails the test.

The quarter-metre survey uses the active lane intervals and every incoming and outgoing turn. Missing and raised counts can overlap.

| Site and sample | Samples | Missing before | Raised before | Missing or raised after |
| --- | ---: | ---: | ---: | ---: |
| Safliya centre, path 4748 | 292 | 54 | 24 | 0 |
| Safliya tyres at ±806 mm | 584 | 109 | 51 | 0 |
| Safliya tyres at ±818 mm | 584 | 108 | 52 | 0 |
| Safliya turns, centre and both pairs | 550 | 0 | 0 | 0 |
| Lagtaifia centre, path 3964 | 206 | 46 | 45 | 0 |
| Lagtaifia tyres at ±806 mm | 412 | 118 | 77 | 0 |
| Lagtaifia tyres at ±818 mm | 412 | 119 | 78 | 0 |
| Lagtaifia turns, centre and both pairs | 570 | 2 | 0 | 0 |

The defects on the centres spanned stations 13.38 to 26.61 m and 37.24 to 48.45 m respectively. At each detail level a second check covers 9,515 points along the complete untrimmed paths and eight turns. A separate sweep covers 44,739 points across ±1.30 m at 50 mm longitudinal and 100 mm lateral spacing. Both have zero gaps, raised obstructions or duplicate decks.

The test checks the short link, 241 island sections, 3,087 crossing samples, the west spur and four lamp bases. It compares all road-layer paint and sign vertices and the road triangles outside the two windows. All 14,185 surrounding lane and turn samples are supported. Five points per tyre pair on neighbouring path 5057 already have two asphalt triangles at the separate boulevard split. They remain unchanged. A partial map with both slip IDs retains the generic meshes byte for byte.
