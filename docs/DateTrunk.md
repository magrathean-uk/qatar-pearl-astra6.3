# Date palm trunk relief

Phoenix date palm trunks used to render smooth, pale and plastic in daylight (lowbeam19/bloomRun23 Q_8022, near-right column) against the staggered, weathered cut leaf bases of the survey (boulevardRoll22 Q_8022, lampFit22 Q_7980/8004/8022/8031, abraj Q_12848). This adds that relief in the shader for the date palm main trunk only. No geometry, crown, boot stub, budget, binding or texture changes.

## Tag
`makePalm` (src/LandscapePlants.cpp) tags the vertices of the date palm main trunk taper, at every LOD, after the taper is built:

* Material stays `Bark`; `v` stays arc metres up the trunk from its foot.
* `u = 64 + 4*slot + w`, where `w` in [0,2] is the plain taper U round the cylinder (LandscapeKit.hpp).
* `slot` in [0,16): low three bits give the number of cut bases round the trunk, `8 + (slot & 7)`, chosen from the mid trunk radius (`0.85*baseR`) so one base is about 15 cm wide; bit 3 is a pattern variant from the seed.

The window [63.5, 128.5) is above every other Bark U in the city (the largest is the Washingtonia arc, under 13) and keeps 7.6e-6 of a tile in float. Washingtonia trunks, boot stubs, the crown shaft, tree branches, other Bark and the merged far silhouettes (`appendFarPalm`) are not tagged. Lime-washed feet (VergeTrees.hpp) keep the tag and their colour.

## Shader
src/DateTrunk.metal.h, included by Pearl.metal after RoadIron.metal.h.

* `surfaceUV` undoes the tag for Bark, so the standard bark albedo and normal textures sample `(w, v)` exactly as before in the G-buffer, rear-view and night paths. Untagged Bark is unchanged.
* In the material switch a tagged trunk replaces the world-planar bark streaks with `dateTrunk::surface`: staggered rows of cut leaf bases, each a ragged dome sawn flat at a random height, interlocking with its neighbours (3 x 3 candidates). The low gaps are shaded fibre pockets with crossing, wavy strands; the sawn lip gets a thin worn, paler edge. Rows drift with whole waves round the trunk and per-row and per-base jitter, so there is no lattice and no world-locked grid. Everything is a function of `(w, v)` and periodic in `w`, so the cylinder seam closes and LOD0/LOD1/LOD2 show the same pattern.
* Frame: round = up x n (the taper's +U), up = n x round. No screen derivatives for the frame; derivatives are used only for the footprint.
* Filtering: the footprint in base widths is `max(fwidth(w/2)*cells, fwidth(v)/0.15)`. Base relief fades from 0.10 to 0.42 base widths per pixel and between 70 and 120 m; strands fade from 0.022 to 0.07. Faded relief returns to its measured means (shade `PEARL_DATETRUNK_MEAN` 0.868, warmth 0.455), so mean brightness holds through the fade and across LOD bands (test: 0.867 to 0.871 from 0 to 0.35 base widths).
* Colour: a luminance scale (0.22..1.42, mean 0.868) and a restrained hue between weathered grey (0.985, 0.995, 1.02) and warm brown pocket (1.075, 0.978, 0.838), off on near-white vertex colours (lime wash). The standard bark albedo ratio is softened (0.30 instead of 0.56) and its normal texture weakened (0.11 instead of 0.26) on the tagged band only, to avoid striped socks.
* Relief: about 34 mm proud under the boots, worn to half that at the foot. The procedural bump is not quartered when a Bark normal texture is loaded (it is for other Bark).
* Roughness: 0.80 (worn lips) to 0.97 (fibre pockets), mean falling from 0.95 at the dusty foot to 0.905 up the trunk; filtered relief adds up to 0.025. Capped at 0.975.

Cost is confined to tagged trunk pixels: two compares per Bark pixel elsewhere.

## Checks
* `tests/check-datetrunk.sh` (Linux, seconds): exact tag block per date palm and LOD (rings x (sides+1) contiguous Bark vertices, plain U in [0,2], one slot, base width 0.13..0.22 m), no tag on Washingtonia, boots, crown shaft or trees, and the shader arithmetic: seam, continuity, mean and warmth constants, contrast, lattice correlation (under 0.6 at the stagger, one base round and two rows), fade to means with footprint and distance, filtered roughness and its fall with height.
* `tests/native-datetrunk.sh` (Mac, native-test): compiles Pearl.metal, checks the call sites, runs the relief and tag decode on the GPU against the CPU (24640 cases, no outliers, GPU seam step under 1e-5).
* Geometry: positions, normals, colours, materials, V, indices and plain U of all seven palm templates x 3 LODs and eight tree templates are bit-identical to before (fingerprint with the tag removed against the previous LandscapePlants.cpp, on Linux).

Lead: native high-res stills and film confirmation in daylight, near-right Boulevard column (Q_8022) and a receding row through the LOD bands.
