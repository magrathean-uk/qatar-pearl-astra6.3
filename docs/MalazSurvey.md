# Marsa Malaz giant horse survey

Street-level photogrammetry of the outdoor horse sculpture beside the Public House wing of the Marsa Malaz Kempinski, from video 01 at 784-828 s. Run [malaz.py](../tools/measure/malaz.py) with the horse solution folder (and optionally the 695-752 s Malaz solution folder as a second argument). It needs numpy only and prints every figure below. Measurements are estimates for the artist, not survey control. Scene coordinates follow [CONTRACT.md](CONTRACT.md): x east, z south, y up from the paving, yaw 0 north and positive clockwise.

## Inputs and frame

- pycolmap solve: 176 registered cameras, one SIMPLE_RADIAL lens, f 1546 px on 1280x720 (vertical field 26.2 degrees). Frame Q_n.jpg is video 01 at n/4 s.
- Up: RANSAC plane through 3,726 paving points under the track. It lies 2.9 degrees from the mean camera down vector, and the camera stays at 0.2045 +- 0.0074 units above it for all 176 frames, so the forecourt is a good level reference.
- Pixel picks were read by eye at 2-3x zoom; worst reprojection is 1-6 px for the picks used. Hooves are hidden by flowers and the Kia, so their rays are met with the vertical plane of the horse's own point cloud instead of being triangulated.

## Scale

| Clue | m per unit |
| --- | ---: |
| Parked Kia (plate 258917) wheelbase, if Sonet 2.500 m | 5.89 |
| Same wheelbase, if Seltos 2.610 m | 6.15 |
| Kia roof above its rear hub, 1.64 - 0.33 m | 6.14 |
| Camera eye 1.2 m / 1.5 m (bounds only) | 5.87 / 7.33 |

Adopted **6.06 +- 0.30 m per unit (about 5%)**, which puts the phone at 1.24 m, a plausible passenger eye. All sizes below carry that 5% on top of their own scatter. A two-view Chevrolet Captiva wheelbase gave 4.8 and was rejected: two views 1 s apart leave its depth unchecked, and that value would put the camera at 1.0 m. Hotel floor bands were tried as a check and were not clean enough to use.

## The horse

A walking horse in grey-green patinated bronze, tail lifted in a high arch and falling to a knotted tip, near fore lifted with the sole of the hoof showing, head bowed and turned. It stands on a stone plinth inside the raised flowerbed in front of the Public House facade.

| Measure | Value | Basis |
| --- | ---: | --- |
| Faces (tail to head along the body) | bearing -129 deg +- 10 (south-west), yaw -2.26 rad for a model facing -z | RANSAC line through 1,131 body points, rotated by the mapped facade |
| Head direction | muzzle at bearing -150 deg from the body centre: head and neck turned about 20 deg to the horse's left, away from the drive | muzzle 2.4 m off the body line |
| Body, rump to chest | 9.9 m | 1-99% of body points along the axis |
| Tail tip to muzzle | 16.8 m along the axis | triangulated tip and muzzle |
| Hind hoof to planted fore hoof | 10.9 m | rays on the body plane |
| Hoof bases (plinth top) | 1.0-1.25 m above paving | 2-3 views each, 0.02-0.12 m scatter |
| Belly underside | about 6.1 m | lowest body points between the legs |
| Back and withers top | 9.0-10.0 m | 98th percentile per 2 m slice |
| Chin | 10.8 m | 4 views, 4 px |
| Muzzle | 11.7 m | 4 views, 2.5 px |
| Ears and poll | above 13.2 m, not seen | frame top edge at the muzzle depth |
| Tail arch top | about 8.5 m | 3 views, 6 px; silhouette point, use as a guide |
| Tail tip | 4.3 m, 10.2 m behind the body centre | 3 views, 1.2 px |
| Raised fore hoof sole | 2.5 m, 2.2 m ahead of the body centre | 3 views |
| Body thickness | not measured | only the near (right) side is reconstructed |

The camera sees the horse's right side. The sculpture is very large: about 13-14 m to the ears including a plinth of roughly 1.1 m. That size comes from three agreeing scale clues and from simple ratios: the horse stands three times as far from the camera as the Kia, and its belly projects 5-6 m up at that distance.

### Plan position

| Point | x | y | z |
| --- | ---: | ---: | ---: |
| Body centre (on the paving) | -84.0 | 0.0 | -739.0 |
| Muzzle | -87.5 | 11.7 | -732.9 |
| Chin | -87.3 | 10.8 | -734.4 |
| Tail tip | -76.3 | 4.3 | -745.7 |
| Hind hoof base | -79.0 | 1.3 | -743.1 |
| Planted fore hoof base | -87.4 | 1.0 | -736.2 |
| Raised fore hoof sole | -85.7 | 2.5 | -737.6 |

Bounds on the body centre are +-3.5 m in x and z, from three cues: the OSM node 7206287062 "Giant horse" at (-84, -737); the camera track fitted to the mapped parking aisles (median miss 1.1 m at the adopted centre, 2.0 m at the facade placement); and the measured offset of 10.8 m from the fitted facade plane laid on Kempinski footprint edge 81, which gives (-87.2, -739.8). The adopted centre is the aisle fit, 2.0 m from the OSM node. The body line runs 9.6 degrees off the facade. Add the local paving height for y.

## Best frames for the artist

- Q_3202 (800.5 s): the cleanest full right side, raised fore, both planted hooves, tail tip.
- Q_3196 (799.0 s): full side from slightly further back, with the Kia for scale.
- Q_3208 (802.0 s): neck, mane and bowed head in detail.
- Q_3216 (804.0 s): raised hoof sole and fetlock close up, head from below.
- Q_3184 (796.0 s): tail arch and knotted tip against the facade.
The ears and the left side are never in frame.

## Camera eyes for in-engine checks

`--eye x y z yaw pitch` in degrees with `--vfov 26.2`. These come from the same registration and share its +-3.5 m and +-10 deg uncertainty. Q_3140, Q_3172, Q_3240 and Q_3290 do not show the horse and test the forecourt, pergola, hotel towers and plaza on their own.

| Frame | Time | Eye |
| --- | ---: | --- |
| Q_3140 | 785.0 s | -109.3 1.35 -779.5 40.6 5.1 |
| Q_3172 | 793.0 s | -95.3 1.27 -776.6 124.5 5.2 |
| Q_3202 | 800.5 s | -92.0 1.24 -769.5 162.6 5.4 |
| Q_3240 | 810.0 s | -97.7 1.23 -752.2 -157.1 5.6 |
| Q_3290 | 822.5 s | -123.2 1.20 -732.5 -133.0 5.3 |

## Map notes

- The Kempinski footprint (way 10705010) is simplified. The fitted Public House facade lies about 4 m from where the OSM node and footprint put it. Treat the footprint as good to 3-4 m here.
- Footway 771916808 curves round the north and east of the horse, matching the planter seen in the frames. The raised flowerbed and plinth are not mapped.
- The drive passes the horse on parking aisle 771916810 at about 30 m, heading SSE, then curves away to the south-west after about 805 s.

## Not done

- The 695-752 s approach solve (171 cameras, f 1568 px) is straight for its first 30 s (8.9 units with 0.37 units of lateral wander) and then almost stops while the camera pans. A straight run on its own fixes neither scale nor position, so it is not tied to the map: no bridge line, lamp or fountain dimensions. The next step would be picking the hotel portal piers and the bow-tie fountain in those frames.
- Near lamps and the wider landscape around the horse were not measured.
