# Illumination and materials

The renderer loads optional resources from `textures/` and `sky/` beneath its resource directory. `Sky.hpp` supplies the linear HDR environment and `Streets.hpp` supplies the baked linear street field. Missing or invalid resources select the existing procedural sky and neutral street field; missing material files fall back separately. The public renderer interface is unchanged.

The ten physical albedos are decoded to sRGB and their per-channel linear means are measured at the uploaded resolution. Shading divides each sample by its mean, bounds its variation and corrects the resulting per-channel average. The result modulates the authored tint rather than multiplying it by the raw photograph. The normal maps use linear samples and restrained tangent-space strength. Final output is converted to sRGB by the render target.

`Leaves` U 2–3 selects the foliage atlas and uses its alpha in the colour, sun depth, overhead and waterfront passes. RGB is converted to linear-premultiplied form on upload, filtered with its alpha, then unpremultiplied in the shader. Ordinary leaves remain solid. Alpha testing uses filtered mips and a conservative threshold, so fine foliage may still thin at long distances. `Sign` U 2–3 uses the sign atlas and preserves top-left orientation; absent artwork remains a solid tint. `Facade` U/V 0–1 selects the interior artwork behind reflective glazing. Atlas coordinates and intended geometry are specified in `CONTRACT.md`.

The sky's source-sun direction is rotated and altitude-warped by the supplied sky helper. The photographed lower hemisphere is not projected into the sky. The solar flare and source disc are suppressed, HDR peaks bounded and an estimated source-sun cosine lobe removed from diffuse irradiance before the separate shadowed directional sun is applied. This is a visual approximation, not a physically separated sun and atmosphere. The diffuse environment is combined with the field's sky visibility and warm bounce once, in addition to runtime ambient occlusion. Reflection uses roughness-filtered environment maps, existing screen-space and planar water reflections. Screen-space blur excludes sky and depth-discontinuous neighbours.

The street field was baked to a flat datum. The current frame contract has no local terrain-grade value, so the renderer passes y=0; elevated roads and bridges can receive an inaccurate field fade. The field is not used on water, facade artwork, emissive lamps or the Interior material. The contract has no enclosure flag, so enclosed surfaces using other materials cannot be distinguished reliably. The sky helper also warps a prefiltered panorama instead of recomputing lighting for every sun elevation.

## Small native probes

`tests/native-metal.sh` builds `tests/check-metal-native.mm` with `src/Renderer.mm` and runs every mode below, each with its own resource folder. It is part of the release gate ([NativeChecks.md](NativeChecks.md)); `bash tools/native-fixtures.sh metal` runs it alone. Without a mode the binary is a general smoke check of the renderer: sky, a red box, a crowd of boxes, 720p and 4K frames, moving water and a drawable. For a single mode, pass a resource folder with `Pearl.metallib` and, where the mode needs them, `textures/` and `sky/`, followed by:

- `--illumination output.png`: real-material canopy, cast-shadow, interior pane, glass, asphalt and grass; compares cutout, solid and absent foliage.
- `--mirror-test output.png`: cutout and solid canopy reflection comparison.
- `--sky output.png`: looks towards the current sun and fails only if the frame has a single colour.
- `--fallback output.png`: renders the fixture without optional assets and fails if the renderer does not start or the frame has a single colour.
- `--field-test resource-dir-without-streets output.png`: compares the actual field with its missing-file fallback.
- `--sign-test build-dir output.png`: writes a test `Sign.png` with red above blue into `build-dir` and verifies orientation and colour. It is not a test of the production artwork.
- `--probe-field-test build-dir`: see [Street reflection field](#street-reflection-field).

The fixture tests are focused images and pixel-difference checks, not a full-scene art review, a proof of reflection quality at all distances, or a GPU performance benchmark. A 960×540 Mac probe of the supplied textures measured 9,267 changed canopy pixels for cutout and 18,559 for solid, with 17,824 and 43,268 changed ground pixels respectively. The 320×180 field on/off probe measured 24,253 changed pixels and a mean absolute RGB delta of 0.841/255. The synthetic sign read RGB 230/26/23 above and 27/26/222 below. Real-world visual review remains necessary.

## Street reflection field

A complete `sky/probes.prb` is optional. Invalid, missing and partial fields use the existing sky, ground and local reflections. The renderer selects the four closest street panoramas to the camera, in three dimensions, and gradually fades the selection near equal-distance handovers and when the camera is well above or below the baked road grade. A baked-sun mismatch is faded by the probe shader. Probe use is limited to nearby, similarly elevated paint, glass, facade and chrome surfaces and fades with distance and roughness; it does not apply to matte materials or water. Local overhead geometry and screen-space hits take priority over the static probes, and the existing planar water reflection is unchanged.

The field is an approximate, static panorama, not parallax-correct geometry. It cannot represent moving vehicles by itself and is deliberately faded off distant windows, which would otherwise reflect the camera's street location. The field is anchored to road positions and only contributes where its recorded coverage is nonzero. Use the final, complete, sun-matched bake for visual validation; the partial trial must not be shipped.

`--probe-field-test build-dir`, also run by `tests/native-metal.sh`, writes a synthetic full, partial and invalid field in an isolated build directory and checks matched-sun material changes, no-file fallbacks, distant/raised surfaces, handover continuity, and a moving object. It exercises overhead and screen-space paths together; it does not independently prove that the moving change came from an SSR hit. The solid-colour test atlas is deliberately artificial and is not a substitute for reviewing the final scene.

Screen-space occlusion uses screen-position-based jitter and nearest-depth samples, and the existing LOD visibility bands switch at hard distance thresholds. Both are plausible sources of motion shimmer or popping; this is an inspection finding, not a measured attribution. No temporal filter is added here.

### Street 201 windows

The pair of residential panes at the top of the window atlas now receives a second, partly lowered layer of fabric. The glass fragment uses the UV and position derivatives to recover the window centre in world space. This gives each room a consistent shade and blind height from either direction. The weave fades out once the projected spacing approaches a pixel. The lower two tiles remain shopfronts.

The comparison at 04:54 of drive 01 shows both bright and dark windows on a single elevation, including pale curtained windows above the red cornice. Of five lighting trials, the chosen version gives a stronger daylight reflection on architectural glass, a cooler asphalt sheen and less indirect fill on plaster. There is no simulated room behind the distant panes.

### Irrigated ground

Checked four variants from the street, the park path, the marina, the mosque and Isola Dana. The bright clipped green formerly survived almost unchanged at distance. Lower reflectance keeps the road lighter than the open lawns. A second length scale of tufting breaks up the broad irrigation field and the repeated grass texture. This layer stays in world space and uses the same field and texture bindings as the main grass material. The amount of dry grass is an interpretation of the driving footage.

## Dry aggregate

The entrance road was reflecting a narrow patch of sky even in full daylight. A broader response on the upper surfaces, less pronounced specular highlights on repairs, and larger albedo variation separate old patches from the sun reflection. The adjustment fades out towards a low sun. The paint, surrounding cream paving, glass, water and sky retain their own lighting.

On fixed reference masks from 16 camera pairs, changing only this material (1,920 × 1,080 renders, before the new turf) reduced mean absolute errors in the median brightness of road pixels from 11.9 to 8.2 in Qanat and 24.0 to 17.1 in Abraj on an 8-bit scale. At Abraj the median of the nine within-frame interquartile ranges fell from 28.3 to 14.9 against 16.7 in the film. In Qanat it fell from 13.6 to 11.7 against 18.3. Some shade texture is lost. This is a calibration of one material to two filmed drives with different lighting and exposure. Do not interpret the numbers as an overall quality score.
