# The Abraj entrance in video 03

## Which road to drive

Key 2 starts in the middle of the three inbound lanes on 563391868. The normal route follows 1034236597 and 151542340, passes **under** the cable bridge and takes 151542337 into the trench under the Abraj roundabout. The main carriageway has two lanes after the split. The ramp onto 1034237765 is an optional side turn.

Key 0 starts on the outside approach used in the nine comparison frames. Video 03 runs beside the main route on Al Safliya Street (615999327), alongside the slip from the causeway (479801255, then 133985043), and on to Street 100 (618658242). The driver keeps going at the Gewan fork. There are two white-arrow lanes and a darker outer strip separated by small studs. At 3210 both through arrows read PEARL. At 3222 to 3225 the outer strip carries approaching traffic.

I modelled the outer strip as an auxiliary lane continuing into the third lane of 1275262357. The original two-lane OSM tag is unchanged. With two simulated paths, right-aligned connectors crossed a full lane at the joint and the queue stalled at x = −1454. Motion uses one lane count for the whole way, so traffic can use the auxiliary along all of Street 100. The footage does not establish where this use starts or a turn-only restriction.

| Inbound section | Paths | Nominal paved width |
| --- | ---: | ---: |
| Causeway before the split | 3 | 11.10 m |
| Pearl Boulevard after the split, including trench | 2 | 7.70 m |
| Slip from the causeway | 1 | 4.00 m |
| Al Safliya before the merge | 2 | 8.00 m plus the taper |
| Street 100 and roundabout approach | 2 through and 1 auxiliary | 10.80 m |
| Gewan side ramp | 1 | 3.30 m |

## Height and width evidence

I inspected the nine preview 6 survey frames in the manifest and the corresponding 1280 × 720 film frames Q_12752 through Q_12864. The frame number is four times the second. I also inspected adjacent frames for parallax, the end of the hatching, signage, the parapet and the start of the third approach lane. Vehicle silhouettes were excluded as survey anchors.

* The supplied `abfit.npz` has 184 camera centres and 15,291 points. Its coordinates agree with the scale-constrained solution in `tools/measure/gateway.py` (64.34). The earlier `abfit.log` reports a different scale of 49.62. The archive's centre at 3196 is (−1992.76, 1.10, −272.53). The solver sets its vertical datum from the **mean** eye height of 1.5 m. The preview manifest uses 1.6 m on the low approach, then approximately the solver's world y over a flat street.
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

Use `wayHeight(way,s,wayLength(way))` for driving and furniture heights. For the planted median use `abraj::medianEdge(slipWay,streetWay,x,distance)` between x = −2080 and −1597, with ways 133985043 and 618658242 respectively. Positive distance goes away from traffic, with grass starting about 0.4 m behind the kerb. Add 0.115 m to the returned road level for the grass.

The seaward kerb offset on Al Safliya and Street 100 is `abraj::seawardEdge(way.id,x)`. On the right of 615999327, place lamp centres at this offset plus 0.95 m. The old fixed offset puts three lamps on the flared shoulder at x = −2061.66, −2026.93 and −1992.05. Keep the two forecourt mouths, the ramp and the painted merge free. Existing StreetLife cones are on Pearl Boulevard. Video 03 shows temporary works on Street 100.

### Motion on the optional climb

The ramp test steers the Land Cruiser from the right lane of Al Safliya at x = −2013, enters the fork at about 6 m/s and hands back to autopilot at x = −1945. It compares the asphalt triangles directly under the car, the ground query at the drawn height and the player position. At 120 Hz, the largest vertical step through the fork was 15.4 mm. Over the whole climb the mesh moved at most 7.9 mm per tick and the ground query with the mesh height as its hint agreed within 9 mm.

**Climb jump, fixed 12 December 2026.** The player used to jump 266 mm at (−1897.08, −224.40) after lagging 261 mm below the asphalt. `Motion::Impl::groundH` scored each road segment by the height difference from its hint (the last tick's height) plus 2 cm per metre of lateral distance. A segment the car had already passed still offered its clamped end height, which on a 6.3% climb sits below the road ahead by grade × overrun. The lagging hint preferred that station behind until the car left its 4.15 m search radius, then snapped up. The same staircase appeared on the Street 201 bridge, where the ground query rose in steps of 0.23 to 0.65 m.

Each segment now also pays 0.5 per metre of travel beyond its ends (`kOverrun`). The penalty exceeds any road grade, so the station behind can no longer win on a lagging hint, while stacked decks still separate on height. The largest search overrun is about 7.9 m on a 10.8 m road, a 3.95 m penalty, below the 5.7 m minimum deck separation. `AbrajTest` now requires step and lag below 0.03 m on the Gewan climb.

| Gewan side turn, 120 Hz | Before | After |
| --- | ---: | ---: |
| Max player step | 0.2660 m | 0.0109 m |
| Player lag below mesh | 0.2607 m | 0.0088 m |
| Fork step | 0.0154 m | 0.0068 m |
| Off-road ticks, hits | 0, 0 | 0, 0 |

Key 2 (max step 0.0244 m), Al Safliya (0.0089 m), the deck peak (8.95 m), the motion suite (76 checks including bridge stubs, the canal bridge and the lift gates), roads, drive and quays are unchanged on Linux.

Limitation: `check-tour` now fails. After the Street 201 bridge stop the autopilot waits indefinitely at the junction near (−300, −940.6) with three stopped traffic cars, a right-of-way gridlock. It is not caused by ground selection. The real slope now acts on the bridge and changes the arrival time by about a second. With the old ground query, delaying the start by 0.2, 0.4 or 1.2 s hits the same gridlock in 3 of 11 trials. The new code hits it only at zero delay, in 1 of 11. The junction yield logic needs a separate fix.

### Reproduce

Run `lane test` on Linux. The two focused checks are `bash tests/check-abraj.sh` and `bash tests/check-roads.sh`. The first uses the real sign plan and traffic graph, checks both gantry-panel sight lines against the road meshes and drives key 2, the film road and the Gewan turn. The second checks tyre paths, the gore, grade, grass, clearance, paint and mesh budget. Set `ABRAJ_PPM` to an existing output directory for the nine portable views and the camera comparison. Set `ROADS_PPM` for plans including the two short forecourt turns.

For the final visual check, save the nine lines above to a fresh manifest and follow [Capture.md](Capture.md) with the combined native build at 1280 × 720. Repeat the road-class comparison using the same segmentation settings as `survey/vision5/segmentation.json`; [Vision.md](Vision.md) names the commit that holds the tools for it. Compare each frame against its original film mask and inspect the overhead span at 3208 separately.
