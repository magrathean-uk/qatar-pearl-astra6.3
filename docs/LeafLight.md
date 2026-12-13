# Broadleaf detail

The Qanat drive at Q_0870 and Q_0930 shows small yellow-green sprays against deep, open shade. In the original render neighbouring leaves merged into smooth patches. The trial filters brought out the veins but also changed cutout coverage and mip selection. Their strongest highlights looked painted on.

## Material

`LeafLight.metal.h` uses the existing filtered `Leaves.png` sample in the main material pass. Only the upper-right ficus and lower-left sidra tiles qualify, including any shrubs using those same twigs. The [atlas contract](CONTRACT.md) identifies the tiles. Solid leaves, clipped hedges, hedge sprigs, palm fronds, other materials and the missing-atlas path retain their previous colour.

The renderer premultiplies in linear light before making mips. The shader divides filtered luminance by filtered alpha before measuring detail, independently of instance tint and the existing edge shade. A smooth curve separates the leaf faces from the recesses. Ficus has a median linear brightness near 0.078, sidra near 0.211 with a tighter relative spread. Green gain stays within 0.60–1.76 for ficus and 0.64–1.50 for sidra. Bright veins roll back towards their original value. Only positive gains lean slightly towards yellow.

The effect fades as the projected spray narrows from about 49 to 16 pixels, with distance from 32 to 90 m and as sun elevation falls through a vertical component of 0.24 to 0.02. The night flag disables it completely. There are no extra texture reads, changes to the sampler, alpha threshold, geometry, normals, lighting or buffer layout. The shadow, overhead, rear and water reflection passes retain their original paths. Actual sky gaps still depend on the original artwork and branch placement.

## Reproduce on Mac

Run `bash tests/native-leaflight.sh`. The script serialises through the hostload Xcode pool and prints its directory under `$CLEAN_DEV_BUILDS`. It compiles production `Pearl.metal` twice, once with `-DPEARL_LEAFLIGHT=0` and once with the default enabled. No app or map is needed. The standalone test includes `Renderer.mm` to reuse its private tile loader, so compile it only once.

In `near.png`, `haze.png`, `canopy.png`, `backlit.png` and `moving.png`, the original is on the left and the change on the right. Each half shows ficus then sidra. Both use the same fixed exposure, sky, camera, wind and temporal jitter. The fixture enables TAA and disables lens effects.

- The stills use the same baseline green pixels on each side. For pairs of foliage pixels 1, 4 and 12 pixels apart horizontally and vertically, the test averages absolute display Y differences capped at 56. It also checks mean and tail brightness. These synthetic measurements cannot be compared directly with the lead's matched street masks.
- Sixteen moving frames combine subpixel translation and breeze. The test bounds the increase in frame-to-frame luma change. Distant, unresolved, night, low sun, fallback and unrelated material controls must match byte for byte.
- A separate 3840 × 2160 draw checks the raw material ID, cutouts and packed surface before antialiasing at two wind and jitter phases. A constant-colour premultiplied ramp checks for false darkening at partial coverage. Fifteen alternating pairs time the material pass alone on a grid of 576 sprays. The median paired increase must stay below 20% of the baseline plus 0.15 ms for timing noise.

On an M3 Pro, the layered fixture's 4-pixel difference rose from 17.63 to 23.01 for ficus and from 19.30 to 22.55 for sidra. Mean Y changed by less than two codes in both halves. The isolated 4K pass added 0.059 ms in one run. Full-city timing and the appearance of the matched Qanat views need an integrated capture.
