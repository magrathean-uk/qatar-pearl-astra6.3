# Hayr Umm Al Shawaheen palm avenue

The Street 110 divider leads towards the western Via Marsa Arabia portal. Distances use `marsa_span::point(s,d)` in metres, with positive d to the inbound driver's right. The existing pair of through roads, the roundabout and the divider tree row identify the site. Other maps keep their ordinary planting.

## Interpreting the film

Q_4962 shows a tall fan palm ahead of the nine measured stems. Its estimated base is (−194.0, +0.10) and its crown reaches 9.8 m. Four feathered date palms sit behind the right hedge. Two pairs of pruned shade trees and two small groups of pink bougainvillea frame the departure. Q_4990 and Q_5002 show the change to an open frontage. Q_5010 and Q_5016 place a taller fan on each crescent, framed by low alternating dark and yellow-green topiary. Q_5022, Q_5025 and Q_5038 show the clipped box ending before the crossing.

The survey's y intervals are the visible points on the plants. Their lower limits stand well above ground. The model seats the trunks in the surface and leaves a small allowance for the highest fronds above the sampled points. The near mesh bounds set the tip height. The photographed RGB varies strongly in shade, so the trunks keep the shared bark material, rings and old leaf bases with a slight warm tint.

| s | d | Observed y range | Model tip y |
| ---: | ---: | ---: | ---: |
| −177.5 | −0.03 | 1.7 to 6.0 | 6.3 |
| −160.3 | +0.12 | 1.5 to 8.7 | 9.6 |
| −145.1 | +0.19 | 1.3 to 8.6 | 9.1 |
| −126.9 | +0.39 | 1.2 to 7.5 | 8.1 |
| −111.6 | +0.14 | 1.6 to 8.3 | 8.9 |
| −94.3 | +0.12 | 1.4 to 7.6 | 8.5 |
| −78.3 | +0.28 | 1.3 to 8.1 | 8.8 |
| −65.0 | +0.03 | 1.3 to 7.6 | 8.2 |
| −53.6 | +0.44 | 1.3 to 8.4 | 9.0 |

## Integration

`buildLandscape` applies the replacement after ordinary reservations and thinning. Only generic plants and the five double-armed divider lamps in this stretch are retired, together with their matching collision discs. All 13 single verge lamps stay. The new trunk fixtures use the existing `landscapeSolids` and `fixtureOf` path. The pass respects `landscapeAvoid`. It adds no actor, sign, paving or road geometry.

The near plant count is 12 fans, four dates, four shade trees, 66 clipped box segments, eight flowering shrubs, 14 clipped balls and 14 bedding strips. Twenty groups of slender dark uprights use one small rigid mesh within the hedge. The palms and trees keep their stock leaf geometry, wind response, three overlapping distance bands and far chunks. The shorter plants hand over earlier. The clipped hedge uses the existing world-space tile. The new mesh is appended last to retain the existing mesh indices.

The three divider runs leave access at the side street and both ring crossings. The last low planting is at s −49.43, clear of the round overrun near −42. The reserved rectangle at s −83 to −73 and d +1.0 to +2.7 stays open under the palm canopy. The first leaf vertices above it are at 4.80 m. The existing roads determine the amount of paving visible beside the narrower photographed row.

## Portable checks

Run `bash tests/check-marsapalms.sh` on Linux. The script builds only the required map, landscape and motion sources with at most four parallel compilations. It checks the measured bases and projected silhouettes, actual mesh content, road margins, parking exclusion and the J drive with moving traffic. It also builds a comparison map in memory with the tree row identifier removed.

### Placement and projection

On the supplied map each of the nine bases coincided with its survey point to within 1 mm. The table uses 1280 × 720 coordinates, the [portal camera poses](MarsaPortal.md) and hand-read trunk centres. The test projects each active level of detail and cuts the actual bark triangles at y = 2 m. Positive differences are rightwards for x and downwards for crown y. Q_4962 uses the approximate departure pose. A blank tip column denotes an occluded or cropped silhouette.

| Frame | s | d | Image x | Projected x | Difference in px | Crown tip difference in px |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Q_4962 | −194.0 | +0.10 | 423 | 423.4 | +0.4 | |
| Q_4971 | −177.5 | −0.03 | 185 | 154.1 | −30.9 | |
| Q_4971 | −160.3 | +0.12 | 425 | 414.5 | −10.5 | +3.2 |
| Q_4971 | −145.1 | +0.19 | 485 | 478.3 | −6.7 | |
| Q_5010 | −94.3 | +0.12 | 225 | 228.0 | +3.0 | |
| Q_5010 | −78.3 | +0.28 | 463 | 458.5 | −4.5 | −1.2 |
| Q_5010 | −53.6 | +0.44 | 553 | 552.3 | −0.7 | |
| Q_5010 | −66.1 | −11.20 | 80 | 86.3 | +6.3 | −1.2 |
| Q_5010 | −65.7 | +13.10 | 996 | 991.7 | −4.3 | +0.9 |

The largest residual is the near Q_4971 trunk, about 31 px left in the unrolled pinhole view. Its ground position stays at the triangulated coordinate. The ladder obscures the −65 m stem in Q_5010. Its base, height and all three mesh bands are checked directly.

### Clearance and cost

The minimum low vertex clearance from a mapped lane edge is 0.416 m, leaving 0.176 m beyond the normal kerb. At the plaza the through lane and the planter each have a 0.24 m lip. The divider planting clears both by 0.070 m. The gap to the ladder rectangle below 4.5 m is 0.055 m. All 33 local landscape fixtures survived Motion's lane filter. The J drive reached s −31 in 31.54 s. Minimum vehicle body clearances to those fixtures were 1.470 m for the driver and 1.522 m across 5,639 moving traffic poses.

The layer went from 63,893 to 63,935 instances and from 36,395,304 to 36,436,512 unique mesh bytes. The limits are 65,000 and 36,700,160 bytes. All 63,233 instances outside the patch with near distance below 640 m matched the control, including their mesh indices and transforms. Distant tree and palm chunks are rebuilt with the new crowns.

The portable visibility pass counted the following landscape triangles at a 25.471° vertical field of view. Shadow counts sum all shadow views. The early view costs 16,910 more shadow triangles. These counts measure submitted geometry only. Metal frame time and appearance with textures need the integrated app.

| View | Camera before | Camera after | Shadows before | Shadows after |
| --- | ---: | ---: | ---: | ---: |
| Departure | 199,247 | 191,719 | 228,744 | 221,188 |
| Q_4971 | 193,418 | 191,979 | 236,056 | 252,966 |
| Q_5010 | 176,142 | 176,078 | 215,718 | 172,900 |
