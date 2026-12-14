# Pearl Boulevard median

The bed between the two main carriageways opposite Towers 8 to 11 carries 23 Phoenix dates and four Washingtonia fans. The driver leaving Porto Arabia sees this row beyond the two through lanes on the left. The nearer [flower divider and lawn](BoulevardGarden.md), their clipped hedges and the [six slip lamps](BoulevardLamps.md) keep their original placements.

## Reading the survey

I used the rectified `opposite25` strip, filtered points and three `crossStreet25` sheets from Drive 23. Station s follows slip way 162348033 from west to east. Offset d is negative on the left. The measured peaks describe foliage rather than trunk centres. I kept all 27 stations, adjusting the offsets by up to 1.21 m to position the feet inside the central bed and the low fronds clear of the lanes.

| Stations in metres | Evidence |
| --- | --- |
| 90.9, 103.6 | Two dates visible in the first group. The second crown has just four returns. Q_7947 confirms a shorter date. |
| 126.8, 138.1, 148.1 | Lower crowns beside the open cutting in Q_7953 to Q_7966. |
| 170.8, 182.5, 193.4 | Three taller dates as the through carriageways reach street level. |
| 215.2, 227.6, 238.5 | The three against the Hilton in Q_7995 to Q_8006. |
| 261.2, 273.8, 285.6 | Taller end crowns either side of the smaller middle one in Q_8017 to Q_8028. |
| 308.0, 319.8, 330.5 | Three past the end of the flower divider, last one highest. |
| 352.4, 363.0, 374.4 | The three broad feather crowns alongside the hatched taper in Q_8058. |
| 398.4, 408.5, 419.2 | Shorter central date between two taller dates in Q_8078 to Q_8088. |
| 441.9, 448.2, 455.8, 464.2 | Four narrower fans on the three-lane approach side of the westbound transition. |

The 387.6, 431.4 and 475.1 clusters coincide with the banners on twin lanterns in Q_8074, Q_8094 and Q_8113. Those stations stay clear. The original Landscape layer had no trees, lamps or hedge pieces rooted on this strip. No existing tree or fixture needed removing.

## Heights and contacts

The survey Y coordinate drifts with the fitted camera path. I estimated crown height from the upper foliage decile relative to the camera in the matched frame, then used the comparison eye height of 1.645 m and the visible tips in the rectified sheets. The near mesh sets the scale for all three distance bands. The first five tops sit at 5.61 to 6.95 m above world zero. The remaining dates reach 7.70 to 11.45 m and the fans 9.83 to 11.04 m.

At s90.9 the eastbound and westbound road centres are at −2.84 and −3.04 m. Terrain cuts the two ramps individually, leaving land at −0.105 m between them. The foot of every stem and its Motion contact sit on that land. The actual rendered Terrain triangles and both flanking road profiles are checked at every station. Following the road deck down would bury the collision base in the island.

The road half-widths include the eastbound shoulder on 151542337 (3.85 m) and the widening from 162348035 (3.40 m) to 151530857 (5.10 m) on the opposite side. The check measures the nearest projected edge of the built Roads triangles. The generic `onPaved` query reserves 3 m of pavement beyond the kerb, exceeding the actual boulevard walk.

## Integration

`src/BoulevardMedian.hpp` is private to Landscape.cpp. It matches the four road traces, including the slip survey datum, and checks their lane and surface tags. The two slip controls change the speed limit or the spelling of a numeric width. Both keep the median. Ground, road, walk, crossing, building, water, parking, parked car, nearby fixture and low canopy checks can veto individual palms.

The pass runs after thinning and skyline emission. It instances date stocks 4 and 1 and fan stocks 2 and 3 with the opposite lawn's overlapping distance bands of 0–26, 23–88 and 82–680 m. It adds one `PalmTrunk` solid per palm. No renderer, public interface, runtime file or additional mesh is required.

## Linux measurements

Run `bash tests/check-boulevardmedian.sh` with the shipped map. Set `PEARL_MEDIAN_VIEWS` to an existing output directory to save the seven optional CPU previews as PPM files.

| Measurement | Result |
| --- | ---: |
| Distinct measured crowns and retained Motion contacts | 27 of 27 |
| Mean plan error of the transformed foliage centres | 0.34 m |
| Minimum clearance from a trunk solid to the carriageway edge | 2.58 m |
| Minimum clearance from a trunk solid to built road geometry including paving | 0.84 m |
| Minimum lane clearance of vertices below 4.5 m in all bands | 0.49 m |
| Minimum clearance of vertices below 2.4 m to a 1.74 m kerb and walk allowance | 0.66 m |
| Minimum gap to another world fixture after deducting both radii | 7.28 m |
| Landscape instances on this branch | 64,541 to 64,622 |
| Landscape mesh bytes | 36,689,628 unchanged |

The control changes the opposite approach surface. Every previous mesh, placement and Landscape solid remains in order. The new row leaves 10,532 bytes under 35 MiB and 77 further instances under the stricter limit of fewer than 64,700. The separate BoulevardGarden control still differs by 398 instances, below its 420 limit. Disabling that garden restores generic skyline geometry. Its synthetic control already measured 36,718,188 bytes before the median change and the row adds no bytes there either.

The test projects 15 crown marks from five levelled frames at 960 × 540. Before foreground occlusion the largest errors are 30 pixels horizontally at s215.2 and seven pixels vertically at s138.1. It then draws the surrounding planting, roads and ground into the depth buffer. All three palms in the s261–286 group show from both median-side driving lanes.

In Q_7995 and Q_8022 the small broadleaves at s197 and s252 on the nearer flower divider hide much of the middle crown. Those two trees are outside this site. The CPU check treats texture cards as opaque. These views establish placement and sight lines, with final lighting and alpha cutouts left to the integrated Metal capture.
