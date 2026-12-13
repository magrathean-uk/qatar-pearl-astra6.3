# Gateway divider flowers

The midday canopy treatment mixes up to 39.5% grey into foliage and adds light around leaf edges. It made the divider's red mounds look pink and the yellow mounds nearly white. Only the red and yellow solid petals behind the kerb edging now take a separate daylight response.

## Reference

Drive 23, lampFit22. Q_8004 shows reds among white blooms. Q_8022 and Q_8025 show the yellow mounds. Red and white start again beyond the clipped green in Q_8040. The two chosen lighting trials used the same sun direction, normalised from `(-.697, .585, .421)`.

| Frame | Survey RGB | Previous render | Chosen trial |
| --- | --- | --- | --- |
| Q_8004 | 219, 63, 50 | 205, 108, 91 | gold · 231, 107, 76 |
| Q_8022 | 248, 229, 51 | 194, 170, 103 | chrome · 245, 235, 56 |

These are the supplied `bloomColourNext23` measurements, the median of the strongest 300 selected pixels in the 494 × 250 lower-left crop. The trials used a colour threshold across all foliage. The final render selects whole tagged triangles. A whole-frame comparison can therefore differ, especially at the untagged kerb ribbon and bright petal tips.

## Selection and transport

- `LandscapeSmall.cpp` marks only the bracts emitted at the end of `makeBed`, after the soil, leaf mass and cutout cards. Variant 2 has V = −16384 and variant 3 has V = −8192. All three corners agree. The rim keeps U = 0.1 and 0.9 and the tip keeps U = 0.5, outside the branch atlas. Both the shared breeze calculation and the main vertex stage recover the original V of 0.1 on the rim and 0.9 at the tip. The clipped hedge uses its own V = −65536.
- At a marked vertex `PetalLight.metal.h` checks the literal instance tint from `boulevardgarden::bloom::tint` before interpolation. Yellow requires `(1.03, 1, .70)` and red requires `(1, .76, .86)`. Neutral reuses keep the original response. No projected colour, world position or camera state identifies a flower. A change to those source tints needs a corresponding change to the check.
- The existing flat material field carries the extra bits through rasterisation. Leaves never receive baked recess coverage, so bits 6 and 7 of their RGBA8 colour alpha are available. The complete codes are 76 for red, 140 for yellow and 12 for ordinary Leaves. The low five bits stay 12. The main material and rear-view shaders mask off the high bits for material lookup. Only the main G-buffer writes the pigment. Normal, roughness and temporal class retain every bit. No extra varying, sample, target, mesh or draw is required.
- `dayResponse` handles the two complete codes before interpreting the upper bits as recess coverage. Other materials take the original recess and `pearlDayMaterials` path. Red keeps the lighting that precedes the canopy treatment. Yellow also multiplies linear blue by 0.10 and direct light by 1.38, including the existing direct glint. Both retain the original 0.178 foliage mix, shade, transmission and subsequent atmosphere.
- The vertex stage emits ordinary Leaves at night or at sun.y ≤ 0.19. The daylight weight is `smoothstep(.19, .36, sun.y) * (1 - dust)`. In partial light the shader blends from the normal canopy result. The two distance bands share that response throughout their 30 to 34 m overlap. The coarse mesh still ends at 210 m.

## Verification

Run `bash tests/check-petallight.sh` on Linux with `assets/pearl.map`. The shipped map has 19 red and 16 yellow divider mounds, each in both bands, and 300 neutral instances of the marked meshes. The four templates contain 3,120 marked vertices among 4,648 packed vertices, 3,416 packed attributes and 14,424 index bytes. The check covers the real renderer's distance selection, all bed variants, repeated builds, the recess key and the packed upload.

Run `bash tests/native-petallight.sh` on the Mac. It acquires the Xcode pool and uses the production renderer offscreen. The GPU sweep covers 90,464 combinations of material, recess, shadow, sun and dust. The small projected triangles exercise the packed scene, the two selected treatments, neutral and mismatched instances, a red ordinary leaf, a palm card, clipped foliage and paint. The fixture checks a moving eight-frame sequence, dusk and night bypass, haze and distances from 5 to 209 m. It uses the procedural sky and the leaf and hedge textures. The survey frames remain the reference for the integrated city film.
