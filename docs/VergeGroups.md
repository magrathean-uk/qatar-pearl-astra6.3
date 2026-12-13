# Pearl Boulevard gateway lawn

The right-hand lawn on slip 162348033 now follows the groups in drive 23. This supersedes the lawn tree counts and positions in [BoulevardGarden.md](BoulevardGarden.md). The divider, low planting, lamps, stock meshes and detail ranges are unchanged.

## Reading the survey

Stations s follow the segments of the mapped slip in metres. Offset d is positive on the driver's right. I compared the point clusters in `blvdClusters24.txt` with the overhead strip `blvdTop24.jpg` and the levelled `lampFit22` stills Q_7932 to Q_8136 at intervals of three frames. A cluster measures visible foliage. A trunk can stand to one side of it, and several clusters can belong to one crown.

| Station | Evidence and fit |
| --- | --- |
| 75–123 | Q_7944–7962 show four staggered dates, a small tree behind them and a date farther back at s123. The first trunk clears the clipped hedge at d7.8. The two s83 returns cover part of one shorter date. The s95.5 crown sits near the back of the site, with its foot brought in to d16.7. |
| 149–172 | Q_7968–7980 show four tall dates behind two much lower dark green crowns. The s148.8 stem is on the incoming segment at the s149.36 bend. The two small trees peak at 5.33 and 5.08 m. |
| 174–240 | Open lawn to s224, then three dates in Q_8004–8013. The first broad crown accounts for the s225 and s225.8 returns. Peaks are 11.85, 11.65 and 11.55 m. |
| 261–320 | Q_8022–8049 show another four dates with the last close to the slip, then a group of four broadleaves. The two weak s270 returns share a palm. The s319.6 crown is behind the three strong green returns. |
| 344–381 | One small tree by the works in Q_8058. The gap at s352/357 stays clear. The two unequal green crowns by the end of the works in Q_8070–8076 peak at 5.39 and 7.37 m. |
| 398–420 | Q_8079–8091 show dates before the fan row. The garden keeps its restriction on new palm footings between s362 and s418. It refits the nearest existing lawn palm within 5.5 m of the s397.9 return, retaining its x and z. On the shipped map the stem is at s401.96 d5.36 and the foliage centre misses by 4.90 m. The separate service-road palm at s408.13 d14.73 remains. The final date is at s420.5 d8.6. |
| 439–455 | Q_8094–8109 show two rows of slender Washingtonia. Three pairs straddle the s445.45 turn, with the near row around d6.5 and the outer row around d11. The outer s454.1 cluster has only 25 points. Its 8.40 m tip is 1.30 m above the observed upper decile. No row is extrapolated into the bridge approach. |

The s52 return precedes this garden. The d21.2 return at s126.5 and the d20.6 return at s226.8 lie beyond the 17 m planting strip. The latter coincides with the service road. Sparse pale returns near the poles and signs do not justify extra trees. The overhead strip and the drive differ in places, so the groupings are estimates.

## Integration

`src/BoulevardGarden.hpp` uses the existing Landscape kit. Stocks 1 and 4 supply feather dates, 2 and 3 supply plain-trunked fans. Ficus and sidra families vary crown width, fork and height. The lawn uses the bearing that passed the low-canopy check. Ten competing procedural broadleaves on the back of the same lawn give way within s174–224 and s290–457. That extra exclusion applies only to roadside trees at the 0.10 m planting datum. It keeps the service-road lamps, palms and low planting.

There are 35 stems on the measured lawn, comprising 19 dates including the retained service-road palm, six fans and ten broadleaves. The 23 new palm positions, ten lawn trees and two unchanged divider trees account for the 35 new footings reported by the garden test against its disabled-site control. The refitted palm reuses a control footing. No new mesh, resource, public interface or runtime input is needed.

## Reproducing the comparison

Run `bash tests/check-vergegroups.sh` on Linux with `assets/pearl.map`. Its 33 reference rows are survey values kept separate from the placement tables. They come from the same drive used for fitting. This measures registration against those observations, without claiming accuracy on another drive.

The test joins collision stems to their emitted near, mid and far instances. The near mesh's transformed leaf vertices give the horizontal mean and highest tip. The solid fan blades have no frond atlas cards. The test distinguishes them from dates, checks fan spread and pairs each observation with a different crown. The position score below also measures every observation against its nearest crown of the same broad class, allowing either palm type and imposing no distance cut-off. P90 is the observed 90th percentile above the road, a proxy for the tip. The partially visible s83 crown has a separate check.

Hostman, 13 December 2026, with the same map and measurement code on the starting revision `d6bacbf` and the fitted scene.

| Measurement | Before | Fitted |
| --- | ---: | ---: |
| Mean distance to nearest palm or broadleaf | 11.85 m | 0.46 m |
| Distinct crowns of the right type within 1.5 m horizontally and 1 m of P90 | 1/33 | 31/33 |
| Stems in the two clear stretches, s174–224 and s347–369 | 7 | 0 |
| Minimum gap between lawn stem and any other Landscape solid, radii deducted | 1.34 m | 3.87 m |
| Landscape instances | 64,547 | 64,547 |
| Landscape mesh bytes | 36,695,820 | 36,689,628 |

The two exceptions above bring the total to 33 pairs, with a mean absolute tip-to-P90 difference of 0.32 m. Across all three bands, vertices below 4.5 m clear the lanes by at least 0.79 m. Vertices below 2.4 m clear the walk envelopes by at least 0.59 m. The probe allows 2.50 m either side of the slip throughout, including where the shoulder narrows. It uses the original pavement back edge, mapped path widths and a 1.74 m allowance beyond other mapped carriageways. The easternmost vertex is at x −888.97, 4.97 m short of the site limit. A second build introduces a footpath, crossing and parked car to exercise the placement vetoes.

The garden still adds 404 instances against its disabled-site control, below the 420 limit. The Landscape layer saves 6,192 bytes and has 10,532 bytes spare under 35 MiB. These are scene measurements before rendering. No video, point cloud or extracted frames are shipped.
