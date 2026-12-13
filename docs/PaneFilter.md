# Oblique night windows

The tower strips in [Gulf night](Night.md) use 3.92 m bays and 3.48 m storeys. When a driver looks almost along a wall, one pixel can cover several rooms on the same floor. The old switch used the larger of the two derivatives. At 1.65 bays per pixel it replaced even a 12-pixel-tall storey with a pin placed within a group of four bays and three floors.

## Filter

`night::window` still receives the original world key, material, UVs, shop ID and colour. It keeps the existing lit bit and half-radiance packing. The main, rear and reflected views share the change. The private header `PaneFilter.metal.h` requires no new resource, binding, pass or time input.

- The original close shading stays in use while both dimensions span at least 12.5 pixels per bay. It fades into an area integral as the narrower dimension falls to four pixels. The atlas and shop paths retain their original shading at all sizes. The same room hash selects occupancy, tint and strength at every scale before the cluster blend.
- Each axis contributes two integrals, one for the whole cell and one for its inset. The vertical pair includes the linear rise and smooth ceiling light. Integrating the frame's first moment accounts for its overlap with that rise. Multiplying the horizontal and vertical pairs with weights 0.36 and 0.64 reproduces the original point shading over a rectangle. Only the endpoints of each interval need evaluating. Each room contributes its own colour in proportion to the covered area. Empty footprints over closed rooms keep ordinary glass.
- A grazing footprint covers up to four bays along its longer axis. As the shorter axis grows from 0.5 to 1 bay, the limit falls smoothly to two. This bounds the integral at 5 × 2 or 3 × 3 integer room hashes, including partial cells. There are no sample loops or texture reads. Beyond the limit the unknown area tends towards the expected energy of that type of room, retaining the resolved axis profile. Contrast scales with the square root of the supported fraction, modelling the variance of independent rooms. The colour means integrate the strength function over the two tint intervals because both use the same random number.
- The shorter axis controls the blend into existing clusters from 0.85 to 1.65 bays per pixel. Once both dimensions reach 1.65 the old cluster colour, position, power and shape apply in full.

## Metal measurement

Run `bash tests/native-panefilter.sh` on a Mac. The script takes the small hostload Xcode slot, builds the actual Pearl shader with a test fragment and reads an offscreen RGBA32Float chart under Metal API validation. Each aligned 2 × 2 quad supplies real fragment derivatives. The top-left result gives the emitted linear luminance after unpacking, or zero emission for unlit glass.

Each row compares 768 centres with a numerical box average of point samples from the same shader. Relative RMS is the root of summed squared error divided by summed squared reference luminance. The baseline uses the same fixture against `8e7c9ab`.

| Footprint in bays per pixel | Original mean | Filtered mean | Point mean | Relative RMS before → after |
| --- | ---: | ---: | ---: | ---: |
| Homes 0.45 × 0.08 | 0.036097 | 0.036928 | 0.036905 | 18.21% → 0.86% |
| Homes 1.80 × 0.08 | 0.051345 | 0.037079 | 0.037064 | 154.72% → 1.11% |
| Homes 0.08 × 1.80 | 0.041264 | 0.036135 | 0.036145 | 118.16% → 1.12% |
| Offices 1.80 × 0.08 | 0.049216 | 0.061611 | 0.061608 | 115.43% → 1.12% |
| Homes 0.76 × 0.72 | 0.035050 | 0.036704 | 0.036617 | 46.26% → 1.63% |
| Homes 3.80 × 0.08 | 0.034703 | 0.036822 | 0.036853 | 101.13% → 1.17% |
| Homes 0.08 × 3.80 | 0.029169 | 0.036349 | 0.036335 | 87.82% → 1.19% |
| Offices 6.40 × 0.08 | 0.026340 | 0.062125 | 0.061236 | 78.79% → 28.68% |
| Single-storey strips 1.80 × 0.08 | 0.012787 | 0.041895 | 0.041898 | 91.88% → 0.30% |

At 1.80 × 0.08 the chart regained 370 dark samples and retained 114 above 0.09. At 0.08 × 1.80 it regained 389 dark samples with 118 above 0.09. Both originally had zero dark samples. At 2.25 × 1.90 the 3,072-sample cluster chart kept its 0.030468 mean and 0.133380 peak.

## Motion

Each sweep covers 64 paths of 257 samples. The glancing paths move 1/64 bay per step as one footprint grows from 0.05 to 2.34 bays per pixel. The other stays at 0.08. Peak changes below exclude the protected close range, whose sharp divider crossings stayed at 0.133423 and 0.076488. RMS changes include every step.

| Sweep | Peak change before → after | RMS change before → after |
| --- | ---: | ---: |
| Horizontal travel | 0.291925 → 0.043821 | 0.005983 → 0.002347 |
| Vertical travel | 0.329159 → 0.054299 | 0.007607 → 0.002704 |
| Glancing travel through the support limit | 0.057194 → 0.005083 | 0.001191 → 0.000657 |
| Fixed coordinates, both dimensions receding | 0.006283 → 0.009735 | 0.000691 → 0.000764 |

The fixed-coordinate zoom has a slightly larger change as the area integral takes over at 0.175 × 0.175. The very wide office case also shows the cost of bounding the work. Its mean is within 1.5% of the point reference, but individual pixels are estimates once the footprint exceeds four bays.

## Scope of the measurement

The integral uses a rectangular `fwidth` bound, which can overestimate a skewed footprint. The strip's lower UV corner is known and clipped. Its upper bounds are unavailable in the fragment, so a footprint near the last bay can include a contribution from the next virtual room. All light remains on rasterised glass. Mesh changes can still change the world key and the distant pin pattern still follows its original blocks.

The chart isolates emission before G-buffer quantisation, glass reflections, temporal accumulation, bloom and tone mapping. It does not measure full-frame timing or motion through mesh changes. For matched frames, inspect the oblique tower sides and background strips in `shine21/a12` and `a13`, with the foreground shops in `a1` and near panes in `a10` as controls.
