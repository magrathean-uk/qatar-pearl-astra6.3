# Daylight at driving height

The area most sensitive to exposure on the current southbound drive is immediately behind the balustrade on Corso Venezia. Both the old and new cameras see a bright tower at the end of the street. The old windscreen view lost the yellow base of the eastern palace, the change to blue above it and most of the shape of the side of an approaching car. The [meter](StreetExposure.md) uses the existing street light field. It has no knowledge of the route, district, frame number or location of the sun on the screen.

## Three drives

The camera positions are recovered estimates. The clip and engine have different vehicles, cloud cover, lenses, times of day, edit grades and shadows. Each pair uses the same engine, clock, path and light direction. The two Corso films have different light directions. The decision used the first two drives. The third was held back until there were two candidate settings.

| Drive and analysed samples | Fixed | Selected trial | Integrated |
| --- | ---: | ---: | ---: |
| [Walking OZ, Nobili bridge](https://www.youtube.com/watch?v=3_aMOYazBf8&t=1411s), 11 views Q8465 to Q8507 | 21.94 | 17.95 | 18.23 |
| [World Driving Tours, Pearl Boulevard](https://www.youtube.com/watch?v=waqy2Q2jYVs&t=1316s), 11 views Q7944 to Q8130 | 16.11 | 15.20 | 15.22 |
| [Jidhu Jose, Corso Venezia](https://www.youtube.com/watch?v=-Ki1Lq1tZJc&t=1171s), 16 views Q7016 to Q7046 | 23.15 | 17.54 | 17.80 |

Smaller numbers indicate more similar colour distributions. For each shot I sampled every third pixel along each axis of six fixed rectangles in an upright crop. Convert OpenCV BGR8 to LAB8 and scale L by 100/255. For each channel separately, collect the 5th, 15th, …, 95th percentiles. Compute the Euclidean separation of corresponding percentile triplets over the three channels. Take the mean of the 10 separations, then average equally over patches and frames. This statistic cannot measure alignment, texture fidelity or playability.

Corso compares left and right upper walls, left and right plinths, the distant tower and the near carriageway. The Boulevard uses the two sides of the road, sky, verge, asphalt and towers. Frames near the ends of the bridge sample different amounts of the soffit, even after rectification. On Walking OZ the trial improved the tower from 20.0 to 9.4 but worsened the right-hand stonework from 16.4 to 25.9. A single gain cannot restore paint colour and obscured geometry. No clip colours, recorded frames or LUTs are applied in the simulator.

The integrated column includes the new driveway, metal drains and glazing. A separate comparison held those changes fixed at 1,632 × 918 for the 11 Walking OZ views. Fixed exposure scored 21.59 and the new meter 18.26. The other nine control shots covered haze-free default skies, low sun and night. Between separate shader builds 12 pixels moved by at most two 8-bit codes. The production arithmetic probe checks the bypasses on the device.

## Movement and performance

For each of the four-minute V and G runs, resample the one-second Linux car log with shape-preserving cubic interpolation at 60 Hz. Use ground plus 1.63 m for eye height. This approximates gain through the drive without tracking suspension travel. The V estimate reached 1.251 stops, changing by at most 0.0096 stop between samples and 0.111 stop in 0.2 s. The open G run stayed at unity optical gain. Both receive the daytime material response where eligible.

A 2,560 × 1,440 offscreen run used two 390-frame trials per setting per route, starting at 9 seconds. Sequence fixed, metered, metered, fixed. The mean of the two median GPU times changed from 21.35 to 20.19 ms on V and 18.75 to 18.27 ms on G. End-to-end throughput was mixed, from 40.93 to 37.86 fps and 45.75 to 47.31 fps respectively. These figures describe the development scene before the final light bakes. They do not establish a performance gain.

## Evidence

The build records retain the trial shaders, matched stills and measurements in `lowbeam19/midday23`, `nextGate23`, `adaptGate23` and `adaptRun23`. The analysis scripts and readings in `builds/scripts` are `photoScore23`, `secondMetric23`, `measureReal23`, `meterDelta23` and `motionExposure23`. The packaged app needs none of these. The native probe is `tests/native-streetexposure.sh`.

## The open slip in afternoon light

I placed a test sun at azimuth 223° clockwise from north, 26.5° above the horizon. The estimate comes from the direction and reach of the palm shadows on the slip in [Drive 23](BoulevardDrive.md). Crown height, the exact casting point and road profile are uncertain. On film the road in clear sky stayed brighter than its counterpart in the simulator. The first pass got the shadows near the right positions but made the asphalt read like charcoal.

The correction runs inside the clear daylight path on upward-facing asphalt and grass. It fades with the existing shelter meter, below the afternoon range and towards the overhead sun. It leaves the dark, marine haze and other daylight modes alone. The road texture stays the same. Changing its crack and grain mix gave too little improvement across four frequency bands to justify changing the other views.

I rendered 32 registered positions at 1,664 × 936 with the sun held fixed. At each station I projected a grid 4.7–24 m ahead onto the road, within 1.81 m of its centre on the right and 1.85 m on the left, away from the white stripes. The comparison uses the mean absolute difference between per-view lightness percentiles in CIE Lab. Each camera includes a mix of shadow and direct sun. Camera response, moving traffic and different tree shapes affect these measurements.

| Probe | Original | Revised |
| --- | ---: | ---: |
| Asphalt, bright end (85th percentile) | 12.88 | 2.73 |
| Asphalt, dark end (10th percentile) | 12.12 | 7.18 |
| Garden, bright end | 21.34 | 12.11 |
| Garden, dark end | 19.96 | 20.13 |

Before realigning the hedge, too much of the lawn is in shade. That remaining difference is visible in the last row. The adjusted road's median lightness across frames is 53.73, against 51.76 on film and 41.18 in the first pass. This set informed the fit.

I also repeated the six-region comparison above on the same build with the correction toggled. The results for Nobili were 17.644 both ways, Corso 19.448 to 19.436 and the original Boulevard light 14.961 to 14.953. The new afternoon viewpoint set changed from 15.671 to 14.389 overall, with the near carriageway moving from 13.67 to 7.45. The night and normal daylight controls were pixel-identical. These are working comparisons on f628791 with the calibration shader, before the hotel and final light bake. The original controls above used an earlier build.

The small synthetic field test now covers the direct and indirect RGB gains, view angle and protected cases. It passed all 84 comparisons. The retained records are under rc23mac/porto25/streetDay0 and sealCheck, with the scripts roadNet25.py and sealNet25.py in the build records.
