# Westbound lane changes at Abraj and Al Safliya

Both road chains run eastwards in the builder, opposite to the traffic. The ordinary section lookup takes the following vertex's road. That left the first 6.04 m at Abraj and 6.33 m at Al Safliya at the incoming width. The outside lanes already occupied their full offsets. A kerb probe against the wider road then treated part of each verge as an opening.

The paired government aerials in `abrajEast21.jpg` and `coastMerge21.jpg` show continuous edges. The corresponding A to H native views show the interrupted paving and displaced paint. The available straight sections and existing lamp positions determine the taper lengths. The aerials guide the outline.

| Westbound approach | Shared point in metres (x, z) | Width change | Widening before the join |
| --- | --- | --- | --- |
| 162348045 to 1028119662 | −1187.25, −275.66 | 3.40 to 6.80 m | 27.33 m |
| 1034270118 to 563391870 | −2302.21, −427.27 | 6.60 to 9.90 m | 20.66 m |

## Road construction

`LaneFlare.hpp` is private to `Roads.cpp`. Other joins of two widths use [LaneJoins](LaneJoins.md), which leaves these alone. `LaneFlare.hpp` locates each join by the exact shared node, checks the way geometry, road classes, direction, widths and available sections, then changes the half widths of the existing ribbon with a cubic easing function. Full width is reached at the shared node. The near road, distant road, coverage polygons, kerb fronts and gutters all use those same sections. The distant road also retains one unchanged section at either end. The public pavement query includes the moved walks separately from the carriageway.

The Al Safliya incoming lanes also lost wheel support at their own start on 618291765. The same chain widens from 3.30 to 6.60 m over the last 12.53 m of that feeder. At the other end of 563391870, the outside tyre on turn 10878 hit the kerb towards 563391876. Only the right edge opens there. The incoming section intersects the receiving kerb line at the junction cut. The junction and footway share that section with the ribbon. The Street 51 split and junction trims stay in place.

The north footway on Al Safliya meets the back of the parallel walk on 156244482 at eight shared vertices. The common edge has one vertical closure. Both lamp bases and the parallel 2.50 m cycleway retain their space. There is no mapped transverse pedestrian crossing at either lane change. The false dropped kerbs disappear with the width mismatch. Grates and service covers use the fitted edges.

Abraj keeps its continuous left line and dotted right edge. The Al Safliya divider moves into the two right-hand lanes and the new left divider starts on the wider road. The lateral branches of the combined turn arrows extend 1.35 m from their stems so they stay inside the outside lanes. The original dash phase and kerb wear continue beyond each transition.

## Linux measurements

Run `bash tests/check-laneflare.sh` from the project root. Only the probe compiles with `-fno-access-control` to read Motion's paths, lane trims and turns. The baseline changes the two wider way IDs in memory to select the generic road construction. Both scenes use the same real map geometry and the same traffic samples. The probe intersects indexed triangles after their instance transforms.

The quarter-metre check follows the active paths in `centreCoverage21b-hostman.sh`. It groups a turn with its source way, so the Al Safliya total includes three misses on turn 10878. The source survey used wheel offsets of ±818 mm. Both those offsets and the requested ±806 mm give the following counts for the two wider ways. Raised samples are a subset of the misses here.

| Source way | Centre samples | Missing before | Tyre samples per pair | Missing before | Raised before | Missing or raised after |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Abraj 1028119662 | 368 | 44 | 736 | 67 | 21 | 0 |
| Al Safliya 563391870 | 1,246 | 42 | 2,492 | 74 | 20 | 0 |

A separate 100 mm check includes every untrimmed lane end, all 13 lane paths on the four ways and all 24 directly connected turns. It requires base asphalt within 2 mm of the lane height, rejects obstructions at 40 mm and checks for duplicate decks. Repair decals cannot count as the road. The 51,780 points per distance band had 1,394 missing and 431 raised in detail, and 1,247 missing at distance. All counts fell to zero, with no duplicate decks or regressions at 1,375 neighbouring points.

The checks also cover 3,440 half sections, 52,029 samples between the two facing kerbs, 3,036 cycleway samples, eight lamp footprints, utility fittings and 229 local paint triangles. They compare the rendered vertices outside the work areas and exercise shifted geometry, altered lane counts and incomplete maps for both approaches. Road mesh storage fell from 102,054,096 to 102,045,564 bytes, inside the existing 98 MiB cap.
