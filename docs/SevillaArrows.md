# Lane arrows past the Street 181 box

Drive 23 (eastCircle26, Q_8662, Q_8664 and Q_8666) shows two white arrows on eastbound Pearl Boulevard just past the Street 181 yellow box: a long ahead arrow in the travel-left lane, and in the travel-right lane a long ahead stem with a short right fork and a smaller head for Sevilla. `src/EastPaint.hpp` paints them from `Plan::teeth`, which Roads.cpp already calls for every chain, so Roads.cpp is unchanged.

## Placement

| Arrow | Tail (axis26) | Tip | Length | Lateral |
| --- | --- | --- | --- | --- |
| Ahead, travel-left lane | 1647.800 | 1652.675 | 4.88 m | -1.7 m (lane centre, hw/2) |
| Ahead and right, travel-right lane | 1648.600 | 1654.400 | 5.80 m | +1.7 m |

Stations are the 7-pose fit (error about 1 m), measured along way 151530856 from its first node (s 1644.28). The photo model drifts about +2.6 m to the right here (fit d 0.84 and 4.77), so the lateral position is the simulated lane centre of the 6.8 m carriageway, not the optical value. Each arrow is draped on the chain: every vertex takes the chain frame at its own station, with the usual 10 mm mark lift and upward normal, white (.93, .93, .90) `RoadMark`, so the mark wear and drape apply as to the other paint.

## Shape

- Shaft 0.36 m wide, split every 0.5 m or less along its length.
- Dart head: filled, 0.90 m wide, 1.70 m long; barbs swept 0.25 m behind the shaft join.
- Fork (right arrow only): a 0.26 m band leaving the right side of the stem 1.2 m past the tail. It curves as a quadratic through (0.31, 1.65) to (0.56, 2.10), then ends in a 0.48 m wide, 0.55 m long head. It reaches 0.83 m right of the lane centre, which leaves 0.17 m to the inner edge of the right border.
- 51 triangles in total; nothing overlaps, including at the fork junction (the band starts exactly on the stem edge).

## Registration

Nothing is painted unless `Plan::matches` holds: all five eastbound ways, their ids, one-way two-lane 6.8 m asphalt and surveyed first nodes. In addition, both ends of each arrow must fall on the same chain, on way 151530856 and more than 0.5 m from the chain trims, and no generic lane cover (23 m grid, same hashes as Roads.cpp) may lie within the head half-width plus 0.4 m of the lane centre. Any failure adds a note to `RoadsStats::notes` and drops that arrow.

The way has no `turn:lanes` tags, so the generic arrows do not paint here; nothing is duplicated. Lanes, edge lines, centre skips, the split, junction pads and the Street 181 box are unchanged.

## Linux check (hostman)

`bash tests/check-sevillaarrows.sh` builds the roads twice, once as shipped and once with 151530856 renamed in memory.

- Roads 102,198,816 bytes (97.464 MiB), under the 98 MiB layer limit. Arrow count goes from 155 to 157.
- Shaft painted at ±0.15 m and clear at ±0.24 m. Head fully painted across ±0.30 m, 1.2 m back from the tip, and open between barb and shaft. Tail and tip are within 0.2 m of their stations.
- Fork: painted on 14 samples at +0.5 m between 1.5 and 2.8 m past the tail, nothing beside the lower stem, reaching 0.82 m right. The ahead arrow has no fork.
- No other paint in either lane from 1638 to 1662 m; the borders at 1660 m are single.
- 0 overlaps with other paint, covers, patches or each other; every vertex sits 4 to 16 mm above the detail asphalt.
- Renamed-way control: no arrow paint and 2 fewer arrows.
- `check-eastpaint.sh` and `check-street201paint.sh` pass.
