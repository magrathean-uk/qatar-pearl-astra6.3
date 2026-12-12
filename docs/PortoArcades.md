# West Porto Arabia quayside

The two long apartment walls in the boats14 views are Townhouse 1 and Townhouse 2. Both carried the map's 24 m apartment default. Neither has a measured height or a tagged floor count. The former district fit gave each seven storeys. The new fit replaces the whole building on each footprint, including the street side. It also fits the long shop terrace on the northern bend.

## Reading the shore

I compared the boats14 p3v1, p3v0, p0v1 and p4v1 captures and the berth14 whem, hotel and bearing views with survey frames v01-1842, 1908, 1920, 1938, 1956 and 1992. Frames 1938 and 1956 show the break between the domed ends, the little square lookout, the deep shop arches and the taller houses rising between short wings. The aerial views help separate the front plots from the tower podiums and parking.

Approximate bearings from the p3 eye at (−718, 2.1, 169) m increase from left to right. The view faces −117° with 6.9° pitch and 28° vertical field of view. Ranges are horizontal. The first bearing uses the single shaft over three map pieces. The others use plot centres.

| Tower | Survey way | Crown | Bearing | Range |
|---|---:|---|---:|---:|
| 1 | 14065630 | Open lantern | −135° | 390 m |
| 2 | 155286881 | Broad hip | −115.2° | 386 m |
| 3 | 155286885 | Square lookout | −106.4° | 391 m |
| 4 | 496237254 | Hip at the right edge | −93.4° | 405 m |
| 5 | 202776019 | Lookout further round in p4 | −84.6° | 414 m |

The Porto Arabia address on 155286891 gives house number 1. The name on 1052359212 identifies Townhouse 2. They stand in front of Tower 1 and Towers 2–3 respectively. Between the second house and the next retail group, the map shows an indoor corridor 1041613176 and a footway 1320148230. There is no separate building ring along the water in front of Towers 4–5, so the existing podiums and the gap remain. The residential return 489858906, parking 1053930052 and 1053366483 and the individual shops near Towers 6–7 keep their own fits.

Around the bend the sequence continues with the pale twin 496237255, gable 489871443, lantern 548166244, twin 548166243 and terracotta turrets 324810764. Frame 1992 shows a domed corner and stepped frontage below this group. The alignment of individual bays on 1054156847 is less certain. Its 10 m default carries no measured height. I used its two surveyed water edges and six existing shop positions, leaving the detached building 1053967047 separate.

## Fit in metres

| Plot | Water frontage | Depth from chord | Upper eaves | Highest cap |
|---|---:|---:|---:|---:|
| 155286891 | 90.4 | 18.2 | 12.4–17.9 | 19.9 |
| 1052359212 | 116.2 | 19.2–19.6 | 12.2–18.2 | 22.7 |
| 1054156847 | 171.9 | 23.4–33.4 | 12.6–17.9 | 22.4 |

Plan lengths follow the map. Heights, setbacks, bay counts, colours and the less visible rear terraces are estimates from the film. The arcade deck sits at 5.86 m above street level. Stone jambs and curved soffits recess the shop glazing 1.45 m behind the opening. The signed shops use a shallower return for their existing cases. Light limestone, warm sand and muted peach distinguish groups of homes. Bronze divisions break up the dark glazing. Above the deck, two to four rows of openings follow the individual wings, with tall French doors, 1.38 m deep loggias, low tiled hips and separate back terraces. The open square pavilion and glazed drums sit directly on the deck.

Only the basin faces of Towers 1–3 gain the extra ledges, divided sliding doors, recessed attic lights, heavier lower slab edges and balustrades. Tower 3 has narrow lights flanking its paired central window. The [existing tower kit](MarinaTowers.md) still sets all tower footprints, heights, crowns and pitches.

The public call remains `buildDistricts(scene, map)`. The private fitter checks the plot, base height, default height, perimeter lengths and orientation before replacing the generic building. Changing the map, shared height queries, collision, baked lighting, atlas or renderer is outside this fit.

## Measured visibility and cost

The Linux check renders the p3 camera at 1600 × 900 using the existing CPU rasteriser. It back-projects the first visible surface, sampling the central gallery fields at 13.9%, 53.5% and 71.5% of frame width, each 7.8% wide. The depth interval 345–430 m excludes the closer townhouses. These counts cover the 22–30 m height band and include masonry as well as glazing.

| Gallery field | Previous visible pixels | New visible pixels | New glazed pixels |
|---|---:|---:|---:|
| Tower 1 | 528 | 5,073 | 2,345 |
| Tower 2 | 1,337 | 5,040 | 2,429 |
| Tower 3 | 1,398 | 5,073 | 2,370 |

Repeated meshes share bounding centres. Detail changes at 46, 215 and 938 m. The six signed bays keep three contiguous variants. The across-water version retains arch openings, actual recesses, mullions and separate balcony rails. The last version simplifies the glazing, trim and drums while keeping the roof shapes.

| Isolated plot, triangles | 18 m | 145 m | 260 and 620 m | 1,200 m |
|---|---:|---:|---:|---:|
| Townhouse 1 | 21,990 | 18,250 | 7,488 | 3,462 |
| Townhouse 2 | 26,146 | 21,782 | 8,786 | 4,020 |
| Northern bend | 44,327 | 37,167 | 14,809 | 6,619 |

Hostman measurements on 12 December 2026 use the same supplied map for both builds. Counts in the following table cover the opaque Districts pass.

| Measure | Previous | New | Budget |
|---|---:|---:|---:|
| Mesh bytes | 89,427,276 | 91,979,592 | 110,000,000 |
| Instances | 134,375 | 134,946 | 140,000 |
| Peak triangles in 80 spawn views | 631,300 | 636,559 | 700,000 |
| Peak batches in 80 spawn views | 642 | 672 | 2,000 |
| Peak triangles in eight marina views | 199,788 | 201,987 | 700,000 |
| p3 triangles | 57,705 | 68,131 | 250,000 |

Run `bash tests/check-portico.sh` on the Linux test host. It validates indexed geometry against the three outlines within 1 mm, checks foundation corners, samples surfaces every 20 cm and rejects gaps, missing recesses, an unstepped skyline, excessive cost or blocked lower galleries. The original fit fails the p3 regression. The other targeted checks are `check-districts.sh`, `check-marina.sh`, `check-shopfronts.sh`, `check-podium.sh` and `check-entrance-mosque.sh`.

Setting `PORTICO_VIEW_DIR` to a build output directory writes nine PPM views. The CPU previews use flat glass colours for atlas panes and draw Districts alone. The combined scene, dusk lighting, reflections and temporal transitions need the lead's native camera comparison.
