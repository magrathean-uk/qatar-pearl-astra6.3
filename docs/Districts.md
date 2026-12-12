# District architecture

Call `pearl::buildDistricts(scene, map)` once during world construction. Link `src/Districts.cpp` and `src/Map.cpp` with the application. The two Districts headers are implementation details. The layer appends meshes and static instances to the existing scene and needs no per-frame calls or additional resources.

## Map coverage

The supplied map contains 1,084 building rings, 16 building parts and 115 distant skyline rings. The build uses 1,210 of them. Landmarks retains only 539858476 and 548147178 at the gateway, 10705010 at Marsa Malaz, 876258916 at the St. Regis and 1265637402 at the Hilton.

The generator walks each cleaned ring with the interior on its left. Local +x follows the edge and local +z points out. Ground walls reach 25 cm below street level. Raised parts keep their mapped minimum height and have downward-facing soffits. An edge index suppresses retraced edges, courtyard cuts and party walls. It also selects one face where the map gives a tower and a lower podium the same outside edge. Overlapping school wings share the outer roof. Upper floors of the rectangular towers step back on a separate deck.

## Street 201

The east face of Carnaval Palazzo 5, way 10711129, runs from (-408.80, -771.26) to (-382.47, -845.70). Fourteen weighted sections cover that edge south to north. The facade has an ochre ventilated base, four tiers with semicircular salmon panels and a fifth residential tier with rectangular windows on a salmon field. The mapped 18 m height sets the cornice. The base ends at 2.914 m and each tier occupies about 3.02 m. Tile noses and louvred chimney caps project above the eaves.

The sequence changes from single casements to three-door galleries, a paired stair window, a lime return, more blue and a blush end. Projecting slabs have stepped edges, shaped brackets and rails around the sides. Lower galleries use turned white balusters and the top rail uses black ironwork. The grille openings, white surrounds, arch soffits, dentils, keystones, transoms and fanlights have separate geometry. The adjacent block 912649423 changes from coral and ochre to blue. Across the bridge, 614021972 uses an inferred 18 m cornice in place of the generic 10 m height.

These choices use the approved mock, the Qanat reference and stills 01_0274, 01_0290, 01_0302, 01_0332, 01_0410, 01_0478 and 04_0012. Bay spacing, the unseen sides and architectural colours are inferred from the footage. The source map fixes plan positions. A reverse view can therefore show towers and park buildings absent in the mock.

## Other districts

- **Porto Arabia** uses warm stone, arcaded podiums, paired balcony stacks with bowed slabs, upper galleries, stepped penthouses, tiled hips and lanterns. See 01_1940, 02_0148 and 03_3255.
- **Medina Centrale** uses masonry arcades, glazed shops, bronze frames, plaster pilasters, loggias and scalloped fabric canopies. See 02_0570.
- **Viva Bahriya** uses pale vertical piers, recessed terraces and pointed windows. Five-light attics and crossed copper ribs mark the domed group in 03_3420.
- **Abraj and Gewan** use glass balconies, deep slab bands, metal screens, curtain walls and lighter stone. Villas have shuttered casements, panelled doors and tiled roofs. Distant West Bay and Lusail buildings use the mapped contours with simplified glazing bands and shaped silhouettes.

## Rendering

The generator caches elevation grids by design and number of floors. Five-storey stacks keep a tower's ground-floor detail independent of its upper storeys. Unique shells and trim are grouped on a 96 m grid. Each set of variants shares the union of its bounds through two unindexed vertices, so the renderer computes exactly the same distance centre even when projecting details disappear. Keep those vertices if repacking the geometry.

| Layer | Near ends | Middle ends | Far ends |
| --- | ---: | ---: | ---: |
| Three Street 201 blocks | 52 m | 204 m | 1,100 m |
| Other Qanat | 36 m | 136 m | 1,100 m |
| Other low rise | 46 m | 136 m | 1,100 m |
| Tower shops | 46 m | 215 m | 1,100 m |
| Tower grids | 46 m | 215 m | 938 m, then simplified floor bands to 16 km |

Shell and skyline coverage continues to 16 km. Small applied trim ends at 683 m. The flue models switch at 114 m and end at 965 m. Larger crowns switch at 318 m and remain to 16 km. The four Facade quadrants appear only on framed near and middle panes. Their UVs run down from the top with 0.006 inset. The renderer integration needs the Facade atlas sampler for those interiors. Other panes use Glass.

## Linux check

`lane test` discovers `tests/check-districts.sh`. It validates map coverage, shell normals, raised and joined parts, all mesh indices and winding, all four atlas quadrants, append behaviour, repeatability and coincident world centres at every LOD boundary. Street 201 also checks the fitted width, residential tiers, fanlights, balcony projections and grille.

The supplied map produces 1,332 meshes, 76,384,068 bytes of vertex and index data, 132,776 static instances and 90,238 adjacent LOD transitions. The visibility estimate uses the app's 54° vertical field of view and cockpit offset with `render::View` and `Visibility::collect` at 3840 × 2160. Each of the nine spawn headings is sampled at eight angles, 45° apart.

| Driver view | Opaque triangles | Mesh batches |
| --- | ---: | ---: |
| Qanat Quartier | 206,664 | 73 |
| Qanat Quartier facing back | 379,551 | 390 |
| Abraj Quartier | 306,783 | 536 |
| Porto Arabia | 177,303 | 292 |
| Medina Centrale | 279,979 | 267 |
| Viva Bahriya | 71,125 | 85 |
| Corso Venezia | 228,276 | 77 |
| Marsa Malaz | 74,661 | 140 |
| Fasht Al Heraif | 25,108 | 51 |
| Pearl Boulevard | 229,643 | 319 |

Across the 72 views the mean was 223,135 triangles. The maximum was 563,545 triangles and the highest batch count was 624. Another 24 views at the mapped Street 201 segment midpoints, one per direction, peaked at 470,939 triangles. These are opaque camera submissions for this layer alone. Shadows, reflections, other layers and GPU timings are outside the estimate. Flat-colour geometry projections were inspected on Linux. Final Metal lighting and atlas appearance remain for the integrated app.
