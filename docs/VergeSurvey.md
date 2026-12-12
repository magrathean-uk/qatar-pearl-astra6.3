# The first four trees on Street 201

Video 01 shows slim trunks close to the road on the garden side of the first pedestrian crossing. A previous interpretation placed the palms beyond the path. The closest palm moves out of view between frames Q_0880 and Q_0881. The second palm is the one behind the amber beacon in Q_0882. Tracking that change is essential when measuring by parallax.

I used the original 162-camera reconstruction for 270 to 324 seconds, registered to the two crossings with the vertical signposts. The interior fit uses focal length 1560.52 px, principal point (640, 360) and k1 of −0.00451. The pixel observations are in [the measurement tool](../tools/measure/qanat.py). Re-run it against the bundle-adjusted camera paths for survey 01. It returns local coordinates in metres. The exact scale and heights remain estimates.

| Feature | Observations | East | South | Fitted height at foot | Offset from road axis | Maximum reprojection residual |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Nearest fan palm | 4 | −372.98 | −785.25 | 0.15 | 6.92 | 3.7 px |
| Fan palm behind beacon | 5 | −369.51 | −798.03 | 0.39 | 6.04 | 1.1 px |
| Palm with pale base | 7 | −366.77 | −807.22 | 0.65 | 5.16 | 2.6 px |
| Far trunk | 3 | −361.98 | −820.27 | 1.08 | 5.25 | 5.2 px |
| Street lantern | 2 | −372.66 | −794.43 | 0.13 | 4.45 | 0.9 px |
| Path lantern | 3 | −364.57 | −794.50 | −0.08 | 11.93 | 3.9 px |
| Black bin | 3 | −359.87 | −818.40 | 1.08 | 7.83 | 1.4 px |
| Crossing beacon | 2 | −374.26 | −789.39 | 0.11 | 4.58 | 2.9 px |
| Sapling | 3 | −375.11 | −776.63 | −0.08 | 7.16 | 3.3 px |

Intersecting the upper silhouette of the first fan with the vertical plane at its trunk gives heights of 8.77, 8.88 and 8.89 m in frames 870, 873 and 876. The crown junction is about 7.2 m up. Its outer leaves reach about 1.9 m sideways. The next two crowns reach about 8 m. The fourth stem is obscured by the trunk in front for much of the drive.

The low residuals measure consistency across selected frames. Use the terrain and paving model for the final contact heights. The gravel, edging and walls can sit at different heights from the reconstructed reference. Keep the mapped 2 m walk on way 771916787 open. The narrow cross path passes through the turf at the beacon. Locate tree canopies well beyond the vehicle even where the trunk is on the nearer verge. Video 02 around 1017 seconds shows the same park in a different season.
