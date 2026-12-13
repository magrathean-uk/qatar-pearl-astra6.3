# Street 201 lawn irrigation

The driver passes a watered island on the right in Qanat Quartier. In Drive 01 a thin fan of spray is visible at the tip, then the service entrance opens and a group of four fans passes on the far lawn. The entrance is way 771916794. The park chain ends at each bank. The old geometry ran one 8.57 m chain across that gap.

## Where the heads sit

[The 21 picks](ref/Street201Irrigation.csv) are pixel positions of the apparent jet origins in 1280 × 720 frames from Q_0869 to Q_0878, sampled at 3 Hz. Each row records one observation. Coordinates use the top left of the source frame. Each head has three to five observations.

| Head | Position in the drive | X (m) | Lawn height (m) | Z (m) |
| --- | --- | ---: | ---: | ---: |
| A | Near island | −381.200 | 0.132 | −765.280 |
| B | Far bank, north end | −377.240 | 0.134 | −780.120 |
| C | Far bank, middle | −378.200 | 0.134 | −776.800 |
| D | Far bank, beside the drive | −376.840 | 0.135 | −774.480 |
| E | Far bank, further into the lawn | −375.120 | 0.129 | −775.960 |

## How to read the measurements

1. Use the 162 recovered cameras from Q_0810 to Q_0971 and the coordinate alignment in [qanat.py](../tools/measure/qanat.py). The solved focal length is 1560.52 px at this size. The image centre is (640, 360) and the first radial coefficient is −0.00451.
2. Group the picks by head. Triangulate the viewing rays, then minimise the difference between projected and observed pixels in both axes using a soft L1 loss with a 1.5 px scale. For camera centre C, rotation R and point P, divide the first two components of R(P−C) by its third to obtain p. The fitted image point is centre + focal × p × (1 + k × |p|²).
3. Transform the point to game metres and retain its original coordinates in the three fit columns. The median image residual per observation is 0.7 px and the largest is 2.7 px. Spray can drift. These values measure agreement among frames, with no claim of survey-grade accuracy.
4. Sample the built ground triangles on a 4 cm grid. Four roots land on grass within one cell of the projection. D projects on asphalt, so its centre moves about 43 cm onto turf. Seat the model at the actual grass height. The optical fit alone put all five below the mesh.

[The hardware](../src/LawnHeads.hpp) has no collision volume. The chain check measures the distance between consecutive posts and keeps the ordinary short links. Neither change affects tyre grip or the open width of the drive.

## Native water comparison, 13 December

The [camera results](Sprinklers-comparisons.csv) compare four passes through 40 views at 1920 × 1080. In each row, spray compares both effects with wet ground alone, film compares both with spray alone, and combined compares both with dry ground. The reported error is the largest absolute RGB channel difference per pixel on an 8-bit scale. The two counts use differences of at least 5 and 21. The full pass and the three controls used the same time, moving traffic and hardware geometry, with recess lighting off. I used the preview renderer at 2b865e3, before the finer kerb streaks, grass fringe and brickwork.

The spray affected 11,523 pixels by at least five levels in frame 875 and the ground film affected 75,132. In the night, sky, Gateway and distant Venezia controls the spray made no visible difference at that threshold. The wet-ground builds had small differences in three pixels at night and 62 at Venezia. The largest difference in the distant view was 67 levels. This comparison alone cannot establish the source of those differences.

The [twelve M3 Pro timing runs](Sprinklers-runs.csv) alternate dry and combined builds in groups of four, with 180 frames per run and the same simulated 60 Hz clock. At the opening the median of the two GPU medians rose from 11.64 to 11.83 ms at 1440p, and from 20.19 to 20.88 ms at 2160p. In the Venezia control it changed from 11.68 to 11.65 ms. One dry Venezia run had an 80 ms CPU p95. Keep the full data when comparing elapsed rates.
