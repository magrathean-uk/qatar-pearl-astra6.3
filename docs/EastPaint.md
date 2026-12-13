# Eastbound Pearl Boulevard paint

Drive 23 (eastCircle26, levelled Q_8658 to Q_9149, axis26 stations) from the Street 181 yellow box past Giardino and the Viva Bahriya roundabout. `src/EastPaint.hpp` is private to `roads_detail`; `Roads.cpp` calls it from the generic edge-line pass, the one-way centre skips and the end of `emitMarkings`, so the existing trims, crossing gaps, zigzag zones, drape, chunking, 650 m band and mark wear all apply.

## What changed

| Item | Before | Now | Source |
| --- | --- | --- | --- |
| Median (travel-left) border | solid white at hw − 0.45 | solid marigold (.93, .64, .11), 150 mm, at hw − 0.62 | every frame Q_8700 to Q_9144 |
| Right border | white 0.3/0.9 m dots | long solid white, broken at junction trims and lane covers | Q_8784, Q_8844, Q_9036, Q_9144 |
| Centre skips | white 3/9 m | unchanged, stopped 0.4 m clear of the teeth | Q_8820, Q_8844 |
| Teeth | none | 3 m teeth on a 0.6 m pitch, apexes to the approach, 0.5 m band beyond, full width between the borders | EastPlan26-2-0, Q_8820, Q_8844, Q_8856 |

Ways: 1028088150 (only past the box rim, u > 16.5 m in the MedinaBox frame), 1083260460, 151530856, 1028088163 and exit 151530016. `Plan::matches` checks each one-way two-lane 6.8 m asphalt way, its length within 0.5 m and its first node within 1 m; anything else falls back to the generic paint.

Teeth bands (axis26 stations, tooth apex to band end): 2087.0 to 2090.5 and 2137.0 to 2140.5 on 151530856, 2659.5 to 2663.0 on 151530016. Positions come from the pale bands in EastPlan26 (2086.7 to 2090.5, 2137.5 to 2140.5, 2659.5 to 2663). The camera-based estimate from Q_8856 puts the second set 2 to 3 m further on; I kept the plan because the levelled horizon is uncertain. The third set is outside the brief's two locations but is on the plan and visible ahead in Q_9144.

The borders sit 0.62 m in from the kerb face because the existing kerb grates reach 0.48 m in. Lane covers from the generic decal pass (23 m grid, same hashes) that reach a border break it for 0.84 m.

## Omitted

- Roundabout entry (~2178 to 2202 m): the chain ends at the junction pad; the existing two-row give-way line is kept. Q_8892 to Q_8916 show only that broken give-way line, a curved white lane edge and a splitter outline. No teeth were visible at the entry, so I added none. The yellow border is not carried across the pad; there is no paint layer on junction pads to attach it to.
- The yellow border's profiled ribs near the entry (Q_8892, Q_8904) and lane arrows: not modelled.
- Junction pads at Sevilla Street (1688 to 1758 m) and the 1614.6 m marked crossing: generic behaviour. The kerb zigzags there replace the borders, so nothing is painted twice.
- No raised table: geometry, physics and surfaces are unchanged.

## Linux check (hostman)

`bash tests/check-eastpaint.sh` builds the roads twice: once as shipped and once with 151530856 renamed in memory.

- Roads 102,158,760 bytes (97.426 MiB), 136,116 bytes less than the 102,294,876-byte build with the Street 181 box, because solid borders replace dots. 308 marigold triangles.
- All marigold vertices lie on the median border of these ways, none inside the box. Marigold on 1,712 of 2,022 half-metre stations; the gaps are junction pads, the 1614.6 m crossing zone and lane covers.
- 14 mapped stations from 1660 to 2650 m: one marigold mark at the median border, one white mark at the right border and none across the running lanes. Right border 100% from 1800 to 1900 m and 99.2% from 2400 to 2500 m, with the longest break 0.80 m at a cover.
- Teeth: band solid across ±2.55 m; the middle row is 49 to 52% painted and the apex row 7%. No paint 2.5 m before or 0.5 m after a band. Both borders run through every set.
- No overlap of a border or tooth with other paint, grates or covers along the route (620 triangles). Paint is 4 to 16 mm above the detail asphalt in each zone and along the borders.
- Negative controls at 1990, 2110, 2160, 2190, 2330 and 2600 m have no transverse paint. In the renamed-way control there is no marigold, the generic white median line returns and there are no teeth.
- `check-medinabox`, `check-boulevardmerge`, `check-boulevardshoulder`, `check-boulevardmedian` and `check-roadpaint` pass. `check-exitrelease` exits 1 with the same output before and after this change.
