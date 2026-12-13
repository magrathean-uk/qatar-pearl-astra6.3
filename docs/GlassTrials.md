# What changed in the Land Cruiser and the skyline

13 December 2026 · Apple M3 Pro · The Pearl, Qatar

Two ideas from the [48-hour GitHub survey](AstraCityResearch.md) now run in the native Metal renderer. I kept the windscreen reflection deliberately faint. The night window filter improves thin details in one high-resolution comparison. I could not measure an improvement in the stability of a whole moving view.

## Daytime windscreen

The [Forest Drive experiment](https://github.com/ammosu/forest-drive-bench/tree/4fd1e312564a6c31eaa8a58f567c478bda0cb93b) suggested testing the glass from the driver's seat. The [Land Cruiser implementation](Windscreen.md) uses the actual car and camera transforms. Its bright rim and swept area stay attached to the vehicle when looking around.

I compared 98 pairs of images before and after the change, keeping the scene, camera, light and simulation time fixed within each pair. The values below are mean absolute RGB changes on an 8-bit scale. A small value measures the restraint of the treatment. It cannot establish realism.

| View | Pairs | Mean change per channel |
| --- | ---: | ---: |
| Forward, day | 10 | 0.1870 |
| Forward, haze | 10 | 0.1162 |
| Forward, low sun | 10 | 0.1287 |
| Partial side views | 24 | 0.0785 |
| Night, exterior or rear-facing | 44 | 0.0000 |

All 44 control images matched byte for byte. The bottom 8% of all 30 forward images stayed unchanged. In two 460-frame runs per build at 2560 × 1440, the four median GPU times were 15.277 and 14.591 ms before, 15.091 and 14.893 ms after. The mean of the two medians rose by 0.058 ms, smaller than the spread within either pair. The median recorded frame interval over each 920-frame set went from 17.353 to 17.474 ms. This was a fixed driver view.

## Night windows

[Tokyo Night Flight](https://github.com/libraz/tokyo-nightflight/tree/5cb7c63a8de8903fbe1d0a69de5fb9859bcca719) suggested treating the two directions of a window grid separately as the façade turns away. The [Metal probe](PaneFilter.md) measures the isolated pattern. I added a whole-scene comparison.

I rendered nine night views at 1440 × 810, each at fourteen small rotations with simulation time fixed at seven seconds. For each selected tower area I reprojected the original viewing rays at every rotation and sampled luma with cubic interpolation. Mean temporal standard deviation over the nine views went from 2.1434 to 2.1535 on an 8-bit scale, a 0.47% increase. These 126 stills per version test subpixel movement without the live temporal history. The large improvements on isolated window patterns did not carry through to this broader measure.

For the first angle of each view I also rendered a 4320 × 2430 reference and averaged each 3 × 3 block. I excluded the bottom 150 rows of the smaller renders. These comparisons use the same changed pixels in both builds. Each threshold is the maximum absolute change in any RGB channel.

| Threshold | Pixels across nine views | Mean absolute error, linear-light reduction¹ | Mean absolute error, direct code-value reduction |
| --- | ---: | ---: | ---: |
| Any change | 115,739 | 7.950 → 7.875 | 7.634 → 7.715 |
| Over 3 | 22,592 | 9.567 → 9.230 | 8.957 → 9.296 |
| Over 10 | 4,744 | 12.740 → 11.560 | 11.424 → 12.196 |
| Over 20 | 1,264 | 16.274 → 14.107 | 13.988 → 15.793 |

¹ Each stored channel was raised to a power of 2.2 before averaging, then transformed back. This approximates linear light from the saved images. It does not recover the original scene radiance. Error is mean absolute RGB difference in 8-bit output units, before → after.

The strongest changed pixels are closer to the linear-light reference but further from the code-value reference. I retained the filtering for its handling of oblique window grids. A further change needs to improve the panning result as well.

## Reproduction

The sequential comparison builds are 4446475, 7e3ecce and 0e0238a. Run `bash tests/native-windscreen.sh` and `bash tests/native-panefilter.sh` for the isolated tests. The comparison sets, manifests and GPU logs live under `builds/lowbeam19` on the project asset drive. The numerical analyses are `builds/scripts/glassMetric21.py`, `towerCheck21.py` and `panSSAA21.py`.
