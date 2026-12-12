# The Abraj entrance in video 03

## Which road to drive

Key 2 starts in the middle of the three inbound lanes on 563391868. The normal route follows 1034236597 and 151542340, passes **under** the cable bridge and takes 151542337 into the trench under the Abraj roundabout. The main carriageway has two lanes after the split. The ramp onto 1034237765 is an optional side turn.

The nine comparison frames follow a different line. Video 03 runs beside the main route on Al Safliya Street (615999327), alongside the slip from the causeway (479801255, then 133985043), and on to Street 100 (618658242). The driver keeps going at the Gewan fork. There are two white-arrow lanes and a darker outer strip separated by small studs. At 3210 both through arrows read PEARL. At 3222 to 3225 the outer strip carries approaching traffic. I modelled it as an auxiliary lane continuing into the third lane of 1275262357. The original two-lane OSM tag is unchanged. With two simulated paths, right-aligned connectors crossed a full lane at the joint and the queue stalled at x = −1454.

## Height and width evidence

I inspected the nine preview 6 survey frames in the manifest and the corresponding 1280 × 720 film frames Q_12752 through Q_12864. The frame number is four times the second. I also inspected adjacent frames for parallax, the end of the hatching, signage, the parapet and the start of the third approach lane. Vehicle silhouettes were excluded as survey anchors.

* The supplied `abfit.npz` has 184 camera centres and 15,291 points. Its coordinates agree with the scale-constrained solution in `tools/measure/gateway.py` (64.34), not the earlier 49.62 fit in `abfit.log`. For example, its centre at 3196 is (−1992.76, 1.10, −272.53). The solver sets its vertical datum from the **mean** eye height. This is not a local road surface.
* For independent clearance estimates I used the solved rays with the 860.55 px focal length and −0.17094 radial term. Fit the closest 3D point to the rays, then subtract its height from the track height interpolated at its east coordinate. The inspection-cover centre at 3207.50, 3207.75 and 3208.00 is at pixels (660,585), (658,610) and (651,666). It triangulates to (−1776.12, 1.88, −221.44), 1.07 m below the track. The nearby dash ends give 1.02 and 1.06 m. A second dash at 3211.50 to 3212.25 gives 1.03 and 1.05 m. The earlier painted features near x = −2034 support about 1.1 m. These are estimates from a moving camera.
* The low approach is near camera y = 0.73 m and the peak is 2.95 m at x = −1783. Subtracting the low approach gives a 2.22 m crest. The cubic profile in `AbrajRoad.hpp` smooths centimetre-scale track variation, levels out at the forecourt return and carries the rise across the neighbouring carriageways. The central trench still reaches −6.10 m. Its two roundabout decks remain at zero.
* Projecting the left border, dashed divider and stud seam at 3202 to 3216 onto this bed gives roughly 3.1 to 3.5 m between markings. At 3208 the dash is about 1.36 m to the right of the film camera. I used 3.30 m lanes with 0.45 m edge allowance on Street 100, 10.80 m across. The seaward edge is less certain owing to crossfall and lens distortion. The 2.2 m maximum extra apron on Al Safliya is a taper into the mapped fork. It adds no through path. The footprint includes the taper and painted separator. Motion uses the constant 8 m carriageway for Al Safliya, so the outer apron is outside its on-road classification.
* The 3196 chevron tips at approximately (339,683), (420,638), (477,613), (514,596) and (540,585) give about 2 m east spacing. The 3208 dash ends at (838,654) and (802,624) give about 2 m length. The next dash starts about 10 m farther along. Paint is projected onto the built triangles, including the sloping fork.
* The first 14 m of the Gewan link share the street bed. The connected deck uses 8.80 m at its grade controls, with a 0.15 m crown. This is an engineering fit to the elevated bed, existing portals, ramp gradients and soffit clearance. It is not a newly surveyed absolute deck elevation. At five road crossings the minimum modelled clearance is 5.72 m. A downlight tracked at 3206 to 3207 triangulates around (−1788, 8.89, −224) in the survey frame, about 5.94 m above the eye. The model soffit is closer to 4.67 m above the film eye. The ramp mouth and bridge timing remain the largest registration uncertainties.

## Suggested capture manifest

Keep the film yaw, pitch, 16:9 aspect and undistorted vertical field. The x,z corrections project the camera onto the corresponding mapped cross-section and recover lateral position from the static markings. They range from about 1.9 to 4.7 m. The eye clears the rebuilt mesh by 1.06 to 1.11 m. These are free-eye comparison poses. The Land Cruiser eye and key 2 spawn stay unchanged.

```text
e3188.png --eye -2124.87 1.10 -314.63 103.37 10.50 --vfov 45.4
e3196.png --eye -1991.90 1.47 -275.50 103.36 10.85 --vfov 45.4
e3199.png --eye -1938.49 2.02 -260.66 102.53 11.06 --vfov 45.4
e3200.png --eye -1919.84 2.27 -256.84 101.95 11.13 --vfov 45.4
e3202.png --eye -1882.75 2.72 -249.99 101.33 11.04 --vfov 45.4
e3204.png --eye -1849.37 3.04 -242.36 101.24 11.00 --vfov 45.4
e3208.png --eye -1781.85 3.28 -225.88 100.84 10.85 --vfov 45.4
e3212.png --eye -1716.73 2.99 -211.46 100.14 10.54 --vfov 45.4
e3216.png --eye -1646.95 2.15 -198.81 99.22 10.17 --vfov 45.4
```

At 3208 the film has almost cleared the span. In the road-only projection the mapped deck still covers the top left. For a separate bridge timing comparison, try `--eye -1774.91 3.27 -224.17 100.84 10.85 --vfov 45.4`. Projecting the far soffit edge puts its left intercept near the top of the image about 7.15 m farther along the road. Keep this diagnostic separate from the nine fixed stations.

## How much was the camera?

The first two columns use label 0 in the supplied vision5 masks. The last three use the same rebuilt geometry and the portable depth buffer in `RoadsTest.cpp`. They count asphalt and paint only. The first projection repeats the old eye clearance above the new bed at the original x,z. The second substitutes the measured eye clearance there. The last uses the suggested poses. The first two projections run at 320 × 180 and the saved views at 960 × 540. There is no traffic, scenery, lens distortion or semantic segmentation in the projection. It cannot establish a new full-scene segmentation result.

| Second | Film % | Earlier sim % | Old clearance % | Height corrected % | Suggested pose % |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 3188 | 17.19 | 9.52 | 11.36 | 14.84 | 14.12 |
| 3196 | 21.47 | 14.45 | 18.43 | 21.36 | 22.22 |
| 3199 | 20.32 | 11.85 | 14.50 | 18.60 | 20.07 |
| 3200 | 19.67 | 8.81 | 13.01 | 18.00 | 19.32 |
| 3202 | 17.18 | 6.43 | 11.12 | 18.69 | 16.64 |
| 3204 | 16.53 | 6.17 | 10.39 | 18.54 | 15.82 |
| 3208 | 15.35 | 9.54 | 9.96 | 18.16 | 15.18 |
| 3212 | 15.69 | 8.65 | 10.85 | 18.34 | 15.61 |
| 3216 | 16.42 | 10.60 | 14.89 | 18.39 | 16.10 |
| Median | 17.18 | 9.52 | 11.36 | 18.39 | 16.10 |

At 3208, setting the camera to world y = 3 over flat asphalt almost tripled the measured eye clearance. On a fixed road mesh, correcting height alone changes the median by 7.03 percentage points. Moving laterally also matters. A centred camera misses the left kerb and overstates the visible asphalt.

## Integration and checks

Use `wayHeight(way,s,wayLength(way))` for driving and furniture heights. For the planted median use `abraj::medianEdge(slipWay,streetWay,x,distance)` between x = −2080 and −1597. Positive distance goes away from traffic, with grass starting about 0.4 m behind the kerb. Add 0.115 m to the returned road level for the grass. The seaward kerb offset on Al Safliya and Street 100 is `abraj::seawardEdge(way.id,x)`. Lamps on the flare must clear up to 6.20 m. Keep the two forecourt mouths, the ramp and the painted merge free. Existing StreetLife cones are on Pearl Boulevard. Video 03 shows temporary works on Street 100.

Run `lane test` on Linux. The two focused checks are `bash tests/check-abraj.sh` and `bash tests/check-roads.sh`. The first uses the real sign plan and traffic graph, checks both gantry-panel sight lines against the road meshes and drives key 2, the film road and the separate ramp. The second checks tyre paths, the gore, grade, grass, clearance, paint and mesh budget. Set `ABRAJ_PPM` to an existing output directory for the nine portable views and the camera comparison. Set `ROADS_PPM` for plans including the two short forecourt turns. For the final visual check, capture the manifest in the combined native build and repeat the mask comparison in `Vision.md`.
