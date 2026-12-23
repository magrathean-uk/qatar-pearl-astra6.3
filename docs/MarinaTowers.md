# Porto Arabia residential towers

`buildDistricts(scene, map)` fits the 31 numbered towers by survey ID. The reusable elevations and crowns live in the private C++23 header `MarinaTowers.hpp`. There is no change to the caller, map, atlas or shaders. The lower quayside townhouses, St Regis, unnumbered 100 m construction site 1042959130 in the foreground of porto7 and other districts keep their previous models.

## What the footage shows

In video 01, v01-1842 and v01-1908 through v01-1962 show the western shore from the St Regis side. The clearest views past the yachts are v01-1938, 01_1940 and v01-1944. Reading left to right, the open lantern stands over two long stacks of balconies. The next roof has a broad low hip with raised ends. The next has a square lookout above a stepped front parapet, then another hip. Large round-headed lights flank a square central porch at the attic. Narrow secondary windows sit beside the deep balcony slots. The side of the lantern tower shows a second tier of arches.

The bridge in v01-1812 locates the turn towards the paler twin stacks. The returns and pointed corner turrets in v01-1818 and v01-1992 help distinguish the next group. The aerial drone/v0 shows darker terracotta towers, pale domes, tiled roofs and stepped lookouts along the boulevard. The ship channel and bridge anchor the ordering. The tower numbers and less visible faces are inferred from the map and these sightlines. The preview8 and filmstage9 views look across several different parts of the basin.

## Fit and estimates

The map supplies 110 m heights for every numbered tower. Tower 5 has 26 tagged levels and 24 towers have 25. Towers 1, 2, 3, 4, 6 and 31 use an estimated 25. The following assignments and dimensions are modelling estimates. The number order in `marina::residences` runs clockwise from the harbour mouth.

| Crown | Tower numbers | Example survey ID | Rise above eaves |
|---|---|---:|---:|
| Open lantern with copper-toned cap | 1, 8, 12, 16, 18, 24, 29 | 14065630 | 13.2 m |
| Broad hip with cross hips | 2, 4, 13, 15, 19, 23, 28 | 155286881 | 6.5 m |
| Square lookout with three openings | 3, 5, 11, 14, 22, 27 | 155286885 | 10.8 m |
| Two pale wings | 6, 9, 25, 30 | 496237255 | 5.9 m |
| Raised centre pavilion | 7, 26 | 489871443 | 8.3 m |
| Terracotta corner turrets | 10, 17, 21 | 324810764 | 9.8 m |
| Pale central dome and four smaller caps | 20, 31 | 548166251 | 11.6 m |

The roof rise comes out of the surveyed height. The 5.27 m entrance and remaining floor pitches of about 3.76 to 4.12 m put the podium deck at 16.5 to 17.6 m. Three galleries stand over the arched doors. A second ledge runs above five more floors. Towers 2 to 5 step in again there. Their main shafts occupy 61 to 71% of each plot dimension. The paired openings on the basin and street sides each take about 16 to 23% of the shaft width. The glass sits about 1.5 m behind the slab edge. Rail height, pier spacing, colour and interior treatments are estimates.

Ground piers follow the surveyed outlines. Doorways recess into them, including where existing service-road widths touch the plots. Tower 1 has a single shaft over three map pieces. Its retraced spur, internal cuts and partial diagonal join carry no frontages. Towers 2 and 3 share a blind podium edge, then separate above it. Tower 10 carries its turrets on the wide end of the stepped plan facing the water.

## Distance and cost

The shared bounds of each mesh family include both unindexed culling anchors. Entrance meshes change at 46 and 215 m and end at 1,100 m. Residential panels also change at 938 m and continue to 16 km. The simplified windows use strips of recessed glass behind individual spandrels. Slab edges, handrails and masonry openings survive at the longest range. Small applied trim ends at 683 m. Crown meshes change at 318 m with the same crest height.

Hostman measurements on 12 December 2026 use the supplied map and the opaque Districts pass at 3840 × 2160.

| Measure | Before | After | Budget |
|---|---:|---:|---:|
| Unique vertex and index bytes | 87,858,492 | 89,080,500 | 110,000,000 |
| Static instances | 131,973 | 132,795 | 140,000 |
| Peak triangles across 80 spawn bearings | 577,622 | 630,525 | 700,000 |
| Peak batches across 80 spawn bearings | 626 | 642 | 2,000 |
| Peak triangles on Street 201 | 470,243 | 555,643 | 700,000 |
| Peak triangles at the gate and Corso Venezia | 527,840 | 568,358 | 700,000 |

Run `bash tests/check-districts.sh` and `bash tests/check-marina.sh` on the Linux test host. The latter checks surveyed bounds, shared walls, both crown heights and the visibility intervals. It samples frontmost surfaces on 118 elevations at 450 and 1,200 m. It also measures preview8/bay porto2, porto5, porto6, porto7, porto8, the first and last filmstage9 Porto positions and an estimated western view. Those eight views peaked at 199,788 triangles.

To compare with v01-1938, try the western camera at (−724, 1.635, 125) m, yaw −122.5°, pitch 7°, vertical field of view 26°. This is an approximate alignment. Linux CPU previews show the silhouettes and openings. Metal lighting, reflections, temporal stability and the combined scene still need the integrated capture.
