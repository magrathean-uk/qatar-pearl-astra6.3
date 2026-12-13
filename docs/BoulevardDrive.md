# Pearl Boulevard from Porto Arabia

[World Driving Tours at 21:56](https://www.youtube.com/watch?v=waqy2Q2jYVs&t=1316s) leaves the Porto Arabia entrance, follows the landscaped slip, runs over the canal and passes the eastern towers. This is film 23 in the local catalogue. The first minute supplies a continuous reference for the approaches, lighting and street furniture. The reconstruction uses original geometry and lighting. The film stays outside the simulator.

## Street registration

The Linux reconstruction registered all 366 frames sampled at 6 Hz from 21:56 to just before 22:57. There are 59,228 sparse scene points, 468,658 observations and 7.91 observations per point on average. The mean reprojection error was 0.441 px in the 1664 × 936 solve. This measures how well a point projects into the recorded frames. It does not measure map accuracy.

The camera model uses a 931.32 px focal length, 53.36° vertical field of view and a single radial coefficient of 0.00980. The 25 comparison frames are levelled to remove camera roll and lens distortion. The outer edges, including small strips of repeated pixels after correction, are excluded from the sky calculation.

A horizontal fit follows mapped ways 162348033, 188684803, 188684804, 162348044, 151530858 and 859076963. The line reaches station 864 m at the end. Median lateral residual to the fitted centreline was 0.7 m, the 95th percentile was 3.0 m and the maximum was 12.3 m. The first 25 poses through the roundabout were allowed off the line. Vehicle lane position, a curved approach, camera attitude and scale affect these numbers. Use independent footage to decide the side of a kerb and snap each feature to the modelled surface. Camera height in the comparison is fixed at 1.645 m because the fitted vertical positions drift.

## The colour of the sky

[Clear blue daylight](BlueSky.md) is optional on **B**. The same sun and camera parameters were used with both settings. The 25 views include the exit, long approach and both sides of the first crossing. Run from a new output directory with an absolute path to the app's executable and to the included [camera list](ref/BoulevardCameras.txt).

```sh
mkdir normal blue
(cd normal && "$pearl" --size 1344 756 --shots "$cameras")
(cd blue && "$pearl" --size 1344 756 --blue-sky --shots "$cameras")
```

For each photograph the test selects blue regions within the middle 85% of the image width and 84% of its height. An instrumented render supplies a sky mask from empty depth. Both masks must agree through a 9 × 9 neighbourhood. On a 672 × 378 grid the test groups samples in bands of 0.04 in the vertical component of the normalised view ray. Each band needs at least 130 pixels. The comparison takes the median RGB in each band in the photograph and each simulator frame, then averages absolute channel differences over bands.

| Integrated capture on 13 December | Bands | Standard RGB error | Clear RGB error | Standard luma error | Clear luma error |
| --- | ---: | ---: | ---: | ---: | ---: |
| 13 alternating calibration frames | 154 | 34.39 | 12.26 | 21.10 | 11.44 |
| 12 interleaved comparison frames | 143 | 35.00 | 11.03 | 20.85 | 10.62 |
| All 25 camera positions | 297 | 34.68 | 11.67 | | |

Errors are on a 0–255 scale. The reduction in mean RGB error is 66.3% in these sky regions. The second set helped select the final version, so it is not an unseen evaluation. All frames come from one recording. This says nothing about the accuracy of the road, shadows or buildings. In five additional camera positions each, the two settings gave identical frames at night, in marine haze and with the sun below the clear-sky threshold. All five ordinary daylight controls changed. The test used the integrated build with the new divider garden, before the bridge and lamp updates.

## What the road survey shows

- Near 22:06 the slip climbs beside a low parapet. A single ornamental lamp curves out over the carriageway. The lamps on the main carriageway farther left carry twin heads.
- Near [22:14](https://www.youtube.com/watch?v=waqy2Q2jYVs&t=1334s) a white round sign shows separate car and lorry limits, 80 and 60. The [divider garden](BoulevardGarden.md) carries low red, white and yellow flowers. Palms stand on the lawn by the residential towers.
- At 22:22 two triangular signs announce the merge. A striped taper precedes the open deck, with no wall between the slip and the adjacent lanes.
- The farther tower silhouettes and their shadows, temporary barriers, roadside traffic and landscaping differ from the recording.
