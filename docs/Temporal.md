# Temporal antialiasing integration

The renderer defaults to an eight-sample centred Halton jitter, with camera reprojection and a bounded, neighbourhood-clamped history in display-referred film space. When the camera is truly stationary, fixed-pixel accumulation treats static depth differences as subpixel coverage instead of repeatedly rejecting or resampling the history; dynamic and excluded neighbours remain rejected. It records depth and a rejection class in a ping-pong history. Reprojection checks the previous depth and rejects disocclusions. Dynamic instances, water, signs, interiors, cloth, paint, chrome and metal stay on the unjittered FXAA path because their motion or reflection vectors are unreliable. Glass and facade materials follow that rule except for the distant night surfaces described below. Pixels closer than 3.5 m also reject history. This avoids temporal trails in the cockpit and over moving objects, but their edges do not gain temporal supersampling. Static vegetation, distant rails and cornices can accumulate; alpha-tested foliage can still shimmer.

History is reset on scene upload, target resize, a time rewind or gap, an abrupt camera/FoV/sun change, and an explicit `Renderer::resetTemporalHistory()`. The renderer's first frame after reset starts the same sample sequence. For independent stills, call reset, then render the same `Frame` `Renderer::temporalWarmupFrames()` times without advancing simulation and read the last result. `--shot` and every `--shots` entry do this automatically, including shots with identical timestamps. The helper waits for each warm-up command and stops on a GPU error. Offline video without a still keeps its normal continuous history and timing.

Set `PEARL_TAA=0` before starting the process to select the original unjittered FXAA-only path. When temporal resources or its pipeline cannot be created, rendering falls back to FXAA. The public draw contract remains serial. Exposure and focus are unchanged. The two colour and two depth histories add about 31.6 MiB at 1080p or 126.6 MiB at 4K, excluding the existing targets.

The history is camera-reprojected only: no per-object velocity buffer or temporal motion vectors are available in the current world contract. No method can guarantee zero trailing from every changing shadow, dynamic reflection, foliage cutout or subpixel disocclusion. History clipping and the conservative material exclusions trade some detail and stability for less ghosting. Abrupt edits to static geometry require `upload` or an explicit reset. Separate stills must reset even when timestamps happen to increase continuously.

## Targeted evidence

At 320×180, a synthetic moving-camera rail scene was compared to a 1280×720 FXAA reference downsampled in linear light. Mean RGB absolute error was 7.468 levels with temporal history versus 9.495 with FXAA alone, about 21% lower. After one warm-up cycle, the same stationary view changed by 1.001 RGB levels on average between successive frames; the earlier strict-depth prototype measured 9.448. Independent frozen stills, a camera cut, short teleport, time rewind and resize matched explicit-reset references with zero maximum channel difference. A moving red object over a plain wall left zero measured difference at its former interior location against a fresh frame, and an unjittered sign interior matched the FXAA-only path. The existing native probe-field test and the native still/video/audio test passed. The synthetic fixture was also run with Metal API and GPU validation.

A gated alternating synthetic 1080p test with eight warm-up and 20 measured frames per mode reported median FXAA 2.190 ms and temporal 3.009 ms, a 0.819 ms difference. Its p95 values were 5.831 ms and 6.409 ms respectively, showing substantial shared-machine noise. This does not establish the target overhead for the real 1080p city; no 4K or full-city GPU benchmark was run.

Run `hostload run --pool xcode --wait 180 --strict --label pearl-temporal -- bash tests/native-temporal.sh` for the small real-Metal fixture; it prints its isolated build output path containing `taa.png`, `fxaa.png` and `reference.png`. Set `PEARL_TEMPORAL_QUICK=1` to skip the short 1080p timing stage. For Metal validation, set `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1` in the gated command. The portable static/dynamic tagging test is `bash tests/check-temporal.sh`.

## Distant night panes

The Pearl, 13 December 2026. The revised renderer reduces flicker as the driver looks across the bay. Small window dividers lose contrast in motion. This is a measured trade-off in the native Metal renderer.

### Results on the island

Nine tower views, two pan speeds, both versions rendered with the same executable, scene and camera paths. The shader was compiled with the pane changes switched off and on. For each of the 18 pans, the camera moved at 60 frames per second. After 22 warm-up frames the test retained 14 consecutive 1440 × 810 frames, making 252 measured frames per version. The camera rotation maps each tower sample into later frames. The measurement follows the building as it moves across the screen.

| Pan speed | Mean luma deviation, earlier | Revised | Change | Fine detail change |
| --- | ---: | ---: | ---: | ---: |
| 1°/s | 2.922 | 1.604 | −45.1% | −20.7% |
| 6.5°/s | 2.969 | 1.619 | −45.5% | −23.4% |

All nine selected views improved at each speed. The flicker measure averages each tracked pixel's temporal standard deviation on a 0–255 luma scale, then gives each view equal weight. Fine detail is the mean absolute difference from a Gaussian-smoothed image (σ 1.05 px). This measures both real detail and aliasing. The percentage applies only to the selected tower regions.

For the first measured frame of each slow pan, a separate 4320 × 2430 render reduced with Lanczos supplied a higher-resolution reference. Mean absolute luma error fell from 3.65 to 3.33, and root mean square error fell from 7.62 to 6.66. The reference uses the same scene and materials. Some small elements shade differently at a different pixel footprint.

In 19 daytime control frames, ten matched exactly. Across all 19 frames, mean absolute channel difference was 0.00189/255, with a peak of 104 at isolated pixels. The night check also covered 26 driving frames and nine tower stills. The companion clip uses a separate seven-second 1920 × 1080 pan over Viva Bahriya at 60 fps, shown twice with matching crops at native size and double size.

### How it works

With temporal antialiasing active at night, static Glass and Facade surfaces beyond 18 m can accumulate history. The shader classifies each fragment by depth, even on a triangle spanning the threshold. Moving views shift the historical sample by the jitter step for distant static geometry, fading in across 18–32 m. The moving glass history weight is capped at 0.68, rising to the ordinary 0.95 maximum when stationary.

In motion, eligible vertices receive no jitter through 95 m, then a smooth transition to 22% at 225 m. This protects nearby narrow rails whose edges reject history. A stationary camera uses full jitter. Dynamic objects, shop rooms and cabin glass tagged at or above 1024 stay excluded. The foreground, disocclusion and neighbour tests still apply. Daylight and the path without temporal antialiasing retain their previous rules.

### Focused tests

Run `bash tests/native-panehistory.sh` on a Metal Mac. It compiles both settings of `PEARL_PANE_HISTORY` from the same sources and exercises clipped triangles, motion, depth edges and disocclusion at 320 × 180. It also runs from an exported source tree.

In eight synthetic drift scenes at 80 and 400 m, tracked frame-to-frame luma change fell by 2.7–34.1%. Moving 40 m facade bars measured 6.73 against 6.94 earlier and 94.50 in the rejected full-jitter trial. In the 80 m drifting glass test, mean absolute error against a 4× reference rose from 2.77 to 3.29. Stationary glass error also rose slightly at 80 m (2.76 to 2.92) and 400 m (9.27 to 9.67). These are remaining limitations of the filter.
