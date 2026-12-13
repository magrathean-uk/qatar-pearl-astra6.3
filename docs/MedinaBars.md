# Street 181 stop bars

The seven signalled approaches at the [Pearl Boulevard yellow box](MedinaBox.md) now carry a white stop bar where [the signal cycle](MedinaCycle.md) holds traffic. Before this the driver had no paint at the stopping point. Drive 23 frames Q_8616 and Q_8628 show the eastbound bar across both through lanes and the left bay, square to the lanes, and a plain ahead arrow in the median lane further back.

## Layout

`src/MedinaBars.hpp` has two calls in `Builder::finish`. `prepare` runs after `medinabox::paint` and before the paint drape and clears the approaches. `paint` runs after the drape and lays the bars and the arrow. Everything is in the box's plan frame: origin world (110, −137.4), u along (1, .365), v along (−.365, 1).

- **Guard.** `medinabars::registered` is `medinacycle::present` line for line: the same signal nodes 9568795994 to 9568796000, approach ways, crossing points, marked footways, tags and 5 mm tolerance. It omits only 1299946895 and 859076964, the two box runs that the MedinaBox negative controls rename. No bar depends on them. A moved signal, a changed approach or an unmarked crossing removes all of this paint.
- **Bars.** Each bar is 0.30 m wide, centred on the line through the mapped signal node, square to the incoming way there, and spans that way's own carriageway (±half width). Its centre line and both edges are sampled every centimetre. A sample off ground asphalt or under a kerb, walk or island blocks 0.20 m either side. A sample on other paint or a cover blocks 0.05 m, and one on an earlier bar 0.10 m. Free stretches under 0.20 m are dropped. Point samples and whole-millimetre ends keep the bars independent of how the asphalt under them is cut, which MedinaClear's surface pieces need.
- **Paint.** Bright thermoplastic tint (0.955, 0.955, 0.93), RoadMark, the ordinary marks chunk and 650 m band. Bars are laid in cells of at most 0.5 m and each corner sits 10 mm above the ground asphalt under it, in whole millimetres, as the drape would seat it.
- **Generic paint retired.** In each approach corridor (inside its kerbs, from 12 m back to 2.5 m past the crossing centre) the crossing pass's 0.45 × 0.20 m give-way blocks, the junction pass's 0.50 × 0.30 m blocks and the 0.15 m legs of the give-way triangle are removed. Dots under 0.1 m² on the bar band go too. Zebras, lane lines, zigzags and edge lines stay, and the bar breaks around them.
- **Arrows.** The mapped turn arrows (Street 181 left|through, Hayr Al Khirregana left|left|left) straddled the bar. Each lane's arrow moves back along the lane until its tip is 1 m behind the bar. The arrows themselves are unchanged.
- **Ahead arrow.** One plain ahead arrow (0.20 m stem, 0.90 m head, 4.6 m long) in the median lane of eastbound 1034261944, its tip 24 m behind the bar. It is placed only if it fits wholly on clear asphalt. There is no arrow anywhere else.

## Linux measurements (Hostman)

| Approach way | Signal | Lanes | Half width m | Station | Bar centre on axis | Bar from, to m | Length m | Area m² |
| --- | --- | ---: | ---: | ---: | ---: | --- | ---: | ---: |
| 1034261944 | 9568795994 | 2 | 3.40 | −28.835 | −28.843 | −2.830, 3.200 | 6.030 | 1.809 |
| 1028088154 | 9568795995 | 1 | 1.70 | −28.724 | −28.734 | −1.130, 1.700 | 2.830 | 0.849 |
| 1028088156 | 9568795996 | 3 | 5.10 | 15.431 | 15.467 | −4.450, 5.100 | 9.550 | 2.778 |
| 1028088157 | 9568795997 | 1 | 1.55 | 17.005 | 17.006 | −1.200, 1.210 | 2.410 | 0.723 |
| 859076966 | 9568795998 | 2 | 3.10 | −29.724 | −29.710 | −2.760, 2.400 | 5.160 | 1.461 |
| 1028088160 | 9568795999 | 1 | 1.70 | 23.606 | 23.606 | −1.700, 1.700 | 3.400 | 1.020 |
| 1028088162 | 9568796000 | 2 | 3.40 | 24.748 | 24.734 | −3.120, 3.400 | 6.520 | 1.956 |

"From, to" is across the way, negative to the left of travel. Every signal node lies within 5 mm of the controller's station. The bars total 10.596 m², the nearest pair (the eastbound through bar and its left bay) are 1.427 m apart, and a held car stands at least 0.340 m behind its bar. The ahead arrow is 1.320 m² centred at u −54.72, v −3.54.

The build note reads: 57 give-way and 3 dot marks retired, 12 arrow parts moved back by up to 5.12 m, 7 stop bars, 11.916 m² bright paint, 1 ahead arrow. White paint within 75 m went from 244.480 to 237.483 m². Roads use 102,193,332 bytes (97.459 MiB of 98 MiB), 1,284 bytes less than without the site. All 1,471,180 surface triangles and all barriers are unchanged. `check-medinabox`, `check-medinaclear` and `check-roads` still pass.

`bash tests/check-medinabars.sh` compiles `Roads.cpp` into the test. It checks that the guard matches the controller on the real map, a moved signal and an unmarked crossing, and differs only for the renamed box run. It reads the station table from `src/MedinaCycle.inl`, so the bars stay tied to the stopping code. Each bar's triangles must lie within 0.15 m of the line through the signal node, inside its carriageway, at least 2 × half width − 1 m long and 0.26 to 0.30 m wide. A 2 m car centred in each lane and held with its leading corner 0.90 m short of the station, the controller's nominal margin, must stand at least 0.10 m behind the bar. No bright triangle overlaps another bar, other paint, a kerb, island or cover. Every one sits 10 mm above detail asphalt. With signal 9568795997 moved 1 m there is no bright paint, and every surface triangle and barrier is bit-identical to the active build.

## Limits

- The bars follow the mapped way at the signal node. On the cross street that is 10 to 13° off the controller's axis, so the outer ends of a bar lie up to about 1 m upstream of the station line. The held-car check above covers this.
- Where a kerb is built outside the roads detail sink or lies beyond the way's half width, the bar ends at the half width and the gap to the kerb can be as small as 0.05 m (1028088160, 1028088162, 1028088154). The overlap check found no contact.
- The cut-outs at edge dots and zigzags leave small breaks near the kerbs. A revised extract needs the guard, the station table and this file rechecked together.
- Native camera comparison stays with the lead.
