# District architecture

Call `pearl::buildDistricts(scene, map)` once during world construction. Link `src/Districts.cpp` and `src/Map.cpp` with the application. The Districts headers are implementation details. The layer appends meshes and static instances to the existing scene and needs no per-frame calls or additional resources.

## Map coverage

The supplied map contains 1,096 building rings, 16 building parts and 115 distant skyline rings. The district meshes account for 1,222 of these footprints. Landmarks retains only 539858476 and 548147178 at the gateway, 10705010 at Marsa Malaz, 876258916 at the St. Regis and 1265637402 at the Hilton.

The generator walks each cleaned ring with the interior on its left. Local +x follows the edge and local +z points out. Ground walls reach 25 cm below street level. Raised parts keep their mapped minimum height and have downward-facing soffits. An edge index suppresses retraced edges, courtyard cuts and party walls. It also selects one face where the map gives a tower and a lower podium the same outside edge. The index needs both end points to agree. The Ritz-Carlton hotel (156190539) runs along its tower (156190537) on four shorter edges in the same plane, so that pair is registered by way number and the hotel leaves the shared stretches to the tower. Overlapping school wings share the outer roof. Upper floors of the rectangular towers step back on a separate deck.

## Street 201

The east face of Carnaval Palazzo 5, way 10711129, runs from (-408.80, -771.26) to (-382.47, -845.70). Fourteen weighted sections cover that edge south to north. The ventilated base ends at 2.914 m. Four tiers with semicircular salmon panels and a fifth residential tier with rectangular windows reach the surveyed 22 m cornice. Tile noses and louvred chimney caps project above the eaves.

Carnaval's blue galleries lead to the stair pair and lime return. Across the bridge, Gondola 3 (614021972) has a 22.4 m main cornice. Three-door galleries occupy the canal corner and the projecting blue bay. The pink wing steps down to three residential tiers at the courtyard return. See Q_0870, Q_0894 and Q_0910. The balconies use the existing curtain, blind and ficus atlas cells.

Q_0954, q326 and v02-1041 show two cream gatehouses (772666904/5) opposite the villa row on 614021983. The hipped roofs start at 4.24 m. The turn from v02-1047 to 1073 sets the service panels and scalloped canopies on 614021971/70 and the garden walls and recessed galleries on 614021973–76. Heights on these unsurveyed buildings, bay spacing and obscured faces are inferred. Map footprints and tags remain unchanged.

## Other districts

- **Porto Arabia** uses warm stone, arcaded podiums, paired balcony stacks with bowed slabs, upper galleries, stepped penthouses, tiled hips and lanterns. See 01_1940, 02_0148 and 03_3255.
- **Medina Centrale** uses masonry arcades, glazed shops, bronze frames, plaster pilasters, loggias and scalloped fabric canopies. See 02_0570.
- **Viva Bahriya** uses pale vertical piers, recessed terraces and pointed windows. Five-light attics and crossed copper ribs mark the domed group in 03_3420.
- **Abraj and Gewan** use glass balconies, deep slab bands, metal screens, curtain walls and lighter stone. Villas have shuttered casements, panelled doors and tiled roofs. Distant West Bay and Lusail buildings use the mapped contours with simplified glazing bands and shaped silhouettes.

## Rendering

The generator caches elevation grids by design and number of floors. Five-storey stacks keep a tower's ground-floor detail independent of its upper storeys. Unique shells and trim are grouped on a 96 m grid. Each set of variants shares the union of its bounds through two unindexed vertices, so the renderer computes exactly the same distance centre even when projecting details disappear. Keep those vertices if repacking the geometry.

| Layer | Near ends | Middle ends | Far ends |
| --- | ---: | ---: | ---: |
| Street 201 palazzi, gatehouses and two Corso palazzi | 52 m | 204 m | 1,100 m |
| Other Qanat | 36 m | 136 m | 1,100 m |
| Other low rise | 46 m | 136 m | 1,100 m |
| Tower shops | 46 m | 215 m | 1,100 m |
| Tower grids | 46 m | 215 m | 938 m, then simplified floor bands to 16 km |

Shell and skyline coverage continues to 16 km. Small applied trim ends at 683 m. The flue models switch at 114 m and end at 965 m. Larger crowns switch at 318 m and remain to 16 km. The four Facade quadrants appear only on framed near and middle panes. Their UVs run down from the top with 0.006 inset. The renderer integration needs the Facade atlas sampler for those interiors. Other panes use Glass.

## Linux check

`lane test` discovers `tests/check-districts.sh`. It walks every edge of all 1,222 footprints and requires a wall that faces out there, or a neighbouring volume that hides it, at street level, at the lower storeys and just above a lower neighbour. An open edge is reported with its way, edge number and height. The few kits that leave a mapped edge open are listed by way number in `movedOutlines` in `tests/DistrictsTest.cpp`. It also validates shell normals, raised and joined parts, all mesh indices and winding, all four atlas quadrants, append behaviour, repeatability and coincident world centres at every LOD boundary. Street 201 also checks the fitted width, residential tiers, fanlights, balcony projections and grille.

The supplied map produces 1,410 meshes, 85,482,288 bytes of vertex and index data, 132,816 static instances and 90,259 adjacent LOD transitions. The visibility estimate uses the app's 54° vertical field of view and cockpit offset with `render::View` and `Visibility::collect` at 3840 × 2160. Each of the nine spawn headings is sampled at eight angles, 45° apart.

| Driver view | Opaque triangles | Mesh batches |
| --- | ---: | ---: |
| Qanat Quartier | 177,153 | 101 |
| Qanat Quartier facing back | 383,473 | 394 |
| Abraj Quartier | 243,852 | 508 |
| Porto Arabia | 177,303 | 292 |
| Medina Centrale | 279,979 | 267 |
| Viva Bahriya | 71,125 | 85 |
| Corso Venezia | 228,316 | 77 |
| Marsa Malaz | 74,661 | 140 |
| Fasht Al Heraif | 25,108 | 51 |
| Pearl Boulevard | 229,643 | 319 |

Across 72 views the mean was 223,210 triangles, with peaks of 571,559 triangles and 624 batches. The 24 Street 201 views peaked at 464,419 triangles. Both directions through the gate approach and Corso Venezia peaked at 513,923. The twelve route buildings share 342,722 vertices across 1,874 instances. The check covers both balcony stacks, the lower terrace, gate clearance, canopy placement and garden windows. These estimates cover opaque Districts geometry alone. The Linux projections omit Metal lighting, texture sampling and other layers.
