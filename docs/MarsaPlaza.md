# Marsa Arabia plaza (Street 110 throughabout)

The paved roundabout 135192319 in Porto Arabia, where Street 110 (Hayr Umm Al Shawaheen) meets Via Marsa Arabia Way on the way to the St Regis bridge. Code: [src/MarsaPlaza.hpp](../src/MarsaPlaza.hpp), included by [src/Roads.cpp](../src/Roads.cpp). Check: `bash tests/check-marsaplaza.sh` (Linux lane; `MARSA_PPM=<dir>` also writes a top-down and two driver's-eye rasters, `MARSA_BASELINE=1` reports without failing).

## What is mapped and what is built
The two directional ways 135192352 (eastbound) and 211254570 (westbound) each share two vertices with the ring and run straight across it, 8.2 m apart, so the circle is a throughabout. The Qatar Centre for GIS aerial (`survey/lanes17/street110.jpg`) shows the same: rose-red pavers over the whole circle and the approaches, a narrow planted divider between the through lanes and two lighter crescent islands inside the ring.

The generic road layer used to lay a raised grass disc over the whole inner circle, so both through lanes ran under grass, kerb and apron. For this ring only, `buildIslands` now calls `marsa::islands`:

* The island area (the ring's inner edge) is cut by both through carriageways, each kept clear to its own kerb (half width + 0.24 m). That leaves two crescents and the divider.
* Each island is a raised planter: cream stone kerb in 0.9 m blocks of two shades (0.20 m, above the 0.12 m chain kerb and footway, so no surface is laid twice), a cream brick-paver bay (0.6 m on the crescents, 0.35 m on the divider), a darker rose band, a trimmed hedge rim on the crescents (solid clipped hedge per CONTRACT) and a raised lawn. The divider keeps the mapped tree row 1041616154 from Landscape. Palms, trees and lamps on the islands stay Landscape's.

`marsa::pave` then re-lays the carriageway as Gulf rose-red paving. It changes the tint of the existing asphalt triangles in place: same plane, same Asphalt material, so every contact and paint test still finds asphalt and nothing is overlaid. The pattern has concentric courses on the circle, transverse courses on the straights, a cream soldier border at the outer kerb, a darker header band every sixth course, a soft cream inlay along the island edge and the chain's own darker wheel tracks, kept as a factor. Via Marsa Arabia Way is rose all the way to the bridge. Street 110 is rose for 132 m past the circle, then blends to asphalt over 8 m. At the western palms it grades to dusty pink. Only large junction-patch triangles inside the circle are split, to 3 m at most. The far LOD gets the same tint.

## Measured (Linux, hostman, real map)
| | before (HEAD 15a1a48) | after |
| --- | --- | --- |
| 135192352 centre + both tyre tracks, 0.25 m, within 60 m | 1041 samples, 418 blocked (376 grass, 36 pavers) | 0 blocked, 0 without asphalt, 0 off grade |
| 211254570 likewise | 1038 samples, 436 blocked (397 grass, 33 pavers) | 0 blocked |
| ring, both lanes, centre + tyres | 3396 samples, 0 blocked | 0 blocked |
| 8 node-to-node transitions (7 m quadratic in and out) | 1368 samples, 176 blocked | 0 blocked |
| Landscape trunks and poles within 60 m | 16, none in a carriageway, least 0.98 m | unchanged |
| road geometry | 96.82 MiB | 97.50 MiB (cap 98) |
| check-roads / check-roadpaint | ok | ok, identical counts apart from bytes |

The lead's `laneClean17.log` probe recorded 259 centreline samples under grass and 23 under pavers on the two through ways. This probe counts the centre line and both tyre tracks, so it finds more.

## Limits
* Only about 1.2 MiB of road budget was free, so the paving is a vertex tint on the existing triangulation, not real stone geometry. Courses read as soft banding, and each junction patch shows its large facets. The renderer still shows the asphalt grain texture under the rose tint.
* The kerbs inside the circle along the through lanes are the chain's grey kerbs. The cream planter kerb stands 0.24 m behind them.
* There is no new palm geometry. The road layer does not own plants, and Landscape already stands palms and trees on the north crescent.

## Approach from Street 110

In the daylight crossing (frames Q_4930 to Q_5043), ground samples on the western half stay pink almost to bridge station −219 m. Previously the change near station −131 m left a long run of black tarmac beneath the palms. Each carriageway now has a test between −209 m and −166 m. It failed on all 149 sampled faces before the correction.

The colour fit uses six groups of samples at matched photo and driver viewpoints. At −77 to −52 m the recorded median was 160/104/78 in 8-bit display RGB. The original material returned 114/74/66, the revision 150/104/78. Near the west end the mean absolute channel error fell from 59 to 25.5. Differences in sunlight, camera response, the kerbs and planting remain. These samples are for the street surface only. Under the arch see [the separate inlay and crossing](MarsaPaving.md).
