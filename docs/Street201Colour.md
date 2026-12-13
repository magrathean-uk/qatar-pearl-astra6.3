# Street 201 wall colour

The 13 December fit compares [the blue buildings](CanalColours.md) in drives 01, 02 and [22](https://www.youtube.com/watch?v=3_aMOYazBf8&t=2685). The first two cameras show pale blue plaster in different light. The third has strong saturation and clipped highlights. I kept the daylight, haze, tone curve and ground-floor finishes fixed for each pair. Only the two local blue paints changed in the final comparison.

Seven initial renders per camera measured six candidate finishes against the current one. I used 26 views with sufficient visible blue plaster to choose three combinations and compared those on 45 separate frame numbers, 15 per film. Two of these views had too little usable colour. The table shows the mean colour difference for the other 43. Smaller is closer to the corresponding reference.

| Source | Views | Original | Gulf | Reef | Maris |
| --- | ---: | ---: | ---: | ---: | ---: |
| 01 | 15 | 13.11 | 8.47 | 9.19 | 9.13 |
| 02 | 14 | 16.66 | 16.69 | 16.34 | 17.54 |
| 22 | 14 | 29.66 | 23.20 | 23.71 | 21.09 |
| All | 43 | 19.65 | 15.94 | 16.25 | 15.76 |

I chose Reef because its mean error fell in each film. The lower pooled error for Maris came with a regression in the second film. The two selected sRGB tints are (0.472, 0.646, 0.749) and (0.536, 0.700, 0.775).

## How to read this test

The offline captures were 1280 × 720. I located the wall regions by differencing two otherwise identical builds with different paints, then removed the one-pixel boundary. I sampled the same region in the reference with a narrow allowance for shifts in camera angle, excluding white trim, dark glass and warm details by colour. There were 1,492,929 retained simulated wall pixels across the 43 views.

For each image I took the 30th, 50th and 70th percentiles of each colour channel, converted the three colours to CIELAB using sRGB and D65, then averaged the three Euclidean distances (ΔE76). The table gives equal weight to each view. This tests the colour distribution in a neighbourhood. Exposure, compression, the colour mask and visible background can affect it. The frames are different points on the same three drives, so the result is specific to these shots.

The four runtime folders in the asset store are `builds/lowbeam19/hold{Base,Gulf,Reef,Maris}22`. Each includes its complete camera list. The numerical calculation is in `builds/scripts/holdScore22.py`. The Linux elevation test failed on the previous plaster against the new swatches, then passed when the tints were changed. It still checks the openings, returns, balconies and clearance.
