# Water and reflected architecture

The planar mirror still renders the visible waterfront at one third of each screen dimension with 12% overscan. It is drawn about the sea at -1.50 m, so only water at that height samples it. Lagoons, pools and fountains stand higher and trace their reflection on screen, with the sky where the trace finds nothing. Water stays at its authored height. The shader changes the local slope and the reflected ray. There are no new resources, render passes, controls or host layout changes.

## Surface

The bridge and marina captures showed steps in the reflected walls and dark seams along the roofs. The 10-bit octahedral normal could move a reflected edge several display pixels in a single step. The mirror also followed the temporal jitter sequence while the receiving water stayed fixed.

Sixteen gravity and capillary modes now travel in the same wind frame as the trees. Each mode contributes a slope parallel to its wave vector. The angular frequency is the square root of `9.81 k + 0.000073 k³`, with `k` in radians per metre. Two filtered noise samples vary wave groups and bend the crests. The [street visibility field](Shore.md) attenuates short waves most in sheltered water. It changes amplitude without changing elapsed time. The coastal guide, shoals, pool colour and missing-guide fallback still feed the material.

The pixel footprint comes from derivatives of eye-relative position. Each wave fades as its projected phase approaches half a cycle per pixel on either screen axis. Unresolved slopes broaden the solar reflection and add two samples along the projected vertical where needed. Their separation from the centre is limited to 1.25 mirror texels. Surface reflection uses the unpolarised Fresnel equations with a water index of 1.333. Daylight entering the water loses the reflected fraction. The sun uses a bounded Beckmann lobe. The mirror supplies the visible sky once, including at night.

## Private encodings

Build `Pearl.metal` together with its adjacent `WaterOptics.metal.h`. The following values only have meaning inside that shader library.

* On Water, the surface texture retains ordinary coarse octahedral coordinates in RG for ambient occlusion and screen traces. B stores a 4-bit roughness level over 0.047 to 0.154 and two 3-bit coordinate refinements. Lighting and develop unpack both. Any future reader needing water roughness must unpack B too. The material code and two-bit motion class are unchanged.
* Only the clipped waterfront target uses reciprocal eye depth in alpha. Clear remains zero. The unjittered mirror and water use the same projection. At a quay, the ratio of water depth to reflected depth controls travel. Empty neighbours at a clipped contact cannot pull the wall away from its base.
* At a mixed footprint each texel contributes its own coverage. Geometry closer than the receiving water fades out, with the rejected share retried on the undisplaced ray. Uncovered taps receive the sky. The colour is already weighted by coverage. This prevents a near quay and a distant roof averaging into a fictitious hit or a clear tap darkening the outline twice.

The single planar view cannot recover geometry missing from the mirror or resolve a railing narrower than one of its texels. Overscan still fades into the sky at the edge. The wave model is a surface shading approximation for driving views. It does not move hulls or produce wakes.

## Native check

Run `bash tests/native-wateroptics.sh` on a Mac. It enters the small hostload Xcode slot and prints the private output folder. For a validation run set `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1`. For a paired comparison set `PEARL_WATER_REFERENCE` to the file name of an earlier compatible `Pearl.metallib`. The script links that library and the same read-only sky, street and shore assets into its own stage.

The probe includes the production shader and checks 257 samples for Fresnel, slope encoding, directional filtering and bilinear coverage against clear and closer geometry. The production renderer then draws a synthetic quay at the supplied canal and Porto eye locations with a common level lens. At 1152 × 648, rows 386–424 and 485–547 sample different water distances. Each case includes eight still frames, fifteen successive 1/60 s steps and a fixed-time camera pan. The comparison reprojects the prior image through the known rotation. The night control removes lit panels. A low sun over clear water checks highlight position and clipping. A lagoon at -0.32 m must not mirror the underside of the land behind it, and must show its far bank.

The optional timing run compares full 3840 × 2160 GPU frames with a quay, open sky over water and a dry control. Each measurement spans three queued frames. Three warm-up pairs precede nine measured pairs with alternating submission order. The reported difference is the median of paired differences. The chart does not load the island, traffic or app.

### M3 Pro sample, 13 December 2026

The largest mean absolute RGB change from the first paused frame across the two water bands fell from 3.33 to 0.064 levels in the canal, 3.98 to 0.217 in the marina and 6.79 to 0.037 at night, on a scale of 255. In the nearer band the mean change per moving frame was 0.85, 3.18 and 4.77 respectively. At a quarter second the differences reached 7.44, 17.28 and 24.61 levels. The largest unit normal error in the probe fell from 0.002415 to 0.000263.

| 4K chart | Reference ms | Current ms | Paired change ms | Middle 50% of changes ms |
| --- | ---: | ---: | ---: | ---: |
| Quay | 10.660 | 10.925 | +0.252 | +0.233 to +0.285 |
| Sky over water | 9.016 | 9.833 | +0.827 | +0.821 to +0.868 |
| Dry control | 9.819 | 9.900 | +0.075 | +0.032 to +0.122 |

These are short measurements on synthetic geometry with the original shader as the reference. The integrated route and sustained drive costs remain unmeasured here.
