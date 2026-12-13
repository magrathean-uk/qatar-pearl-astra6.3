# LC300 windscreen

The driver sees a faint, angled image of the dashboard low on the glass. The centre stays clear. The colour shift is strongest near the unswept edges, where the red channel loses slightly more light than green and blue. A small forward scatter follows the visible sun. The response is deliberately weaker in marine haze. There is no night effect.

The reference is the approved Qanat driver mock. Local footage 01 near 04:50 shows a faint lower reflection, 02 near 18:10 keeps the street very clear and 07 near 09:20 shows the pale bonnet and a little more light along the lower corners. No source image, texture or other project's code is used in the renderer.

## Placement and illumination

- The existing `findCabinMirrors` recognises the dynamic cockpit by registered Chrome faces, rigid transform and driver eye. The pane also requires all three faces, a visible distance band and a forward-looking camera. The mirror switch and rear pipeline availability control rear rendering independently. The renderer uses the actual lighting mode, including the existing daylight fallback.
- The private develop buffer keeps its 48-byte probe prefix and adds four rows (64 bytes) for the vehicle axes, local eye and sun, and the fade as the driver looks away. All existing `ViewData` fields and sizes stay intact. Nothing is cached across views. No extra texture, geometry, pipeline, pass or public control is needed.
- Unjittered rays are rotated into car space, including pitch and roll. The pane follows the cowl at 1.20 m and the header at 1.945 m. Its horizontal curvature increases towards the roof. A quadratic intersection at eye height and one correction for the changing curvature give the distance and local normal. The aperture follows the raised dash corners, narrowing pillars and curved header in `VehiclesCockpit.inl`. The seal fades over at least 85 mm. Two overlapping sweeps soften the change in transmission across the glass. The sweep radii and illumination response are visual approximations.
- The reflected ray meets a representative dash height at 1.29 m. Its position between the curved windscreen foot and the stitched crest shapes the reflection. Patches spaced 22 cm apart along the actual leather, centred on the instrument brow, supply the current linear light. Each of the four neighbours in a patch must match interior material and depth to contribute. This keeps the bonnet out of the reflection. The patches fade out of frame, so a view that cannot see the dashboard can lose the reflection.
- The sun glint needs clear reverse depth over the projected solar disc. The overhead depth map at the pane also suppresses both bright terms beneath roofs. This is conservative near cover. The shader skips all foreground inside 3 m of view depth and feathers in through 3.6 m, protecting the cockpit, mirrors and bonnet at the cost of leaving very close external objects clear.
- The single call in `develop` runs after extracting highlight energy, before the lens falloff and film curve. Exposure, highlight extraction, temporal resolve and the final filter are unchanged.

## Native comparison

Run `bash tests/native-windscreen.sh` on the Mac. It takes the xcode hostload slot unless already held. The existing `--all` runner discovers it automatically. The fixture builds only the renderer, vehicle dependencies and a small Metal chart with the production LC300. A second library omits only the windscreen call. Metal API validation runs on both. The printed output directory contains the log and `chart.ppm`, with the normal image above a signed difference amplified 24 times about mid-grey.

The checks compare sun, haze, shade, a covered dash, a blocked solar disc, head turn, bank, pitch, lean, motion, two fields of view and an odd-sized target. They check the three active mirror faces against the reference and verify that switching to chrome changes those faces. The night, rear-facing, untagged, culled, inside-card, independent, offset and chase controls require byte equality. In motion the renderer uses temporal resolve with mirrors disabled from startup.

This chart uses the procedural sky and a short synthetic road. Island captures, a continuous drive and the 0.5 ms incremental GPU target at 2560 × 1440 belong to the integrated build.
