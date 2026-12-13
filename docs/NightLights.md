# Local street lights

Call `pearl::render::collectNightLights(scene)` from `NightLights.hpp` once while the static meshes and instances are available, before releasing the CPU geometry. Keep the result or copy the four buffers during upload. It has no frame, camera or sun dependency. A daylight-only build can skip collection. A switchable view can reuse the same buffers and skip the lookup by day.

## Lookup

`NightTypes.h` includes `RenderTypes.h`. The types are global in Metal and in `pearl::render` in C++. Copy each vector's **size** times its element stride.

| Buffer | Stride | Meaning |
| --- | ---: | --- |
| `grid` | 32 | One `NightGrid`. Origin is lower world x and z, 1/12 and 12. Dimensions are in cells. |
| `ranges` | 8 | One `NightRange` per cell in row-major order. |
| `indices` | 4 | Each `RenderUInt` is a zero-based emitter ID. |
| `emitters` | 32 | Each `NightEmitter` holds `centre` and `energy` as two four-float rows. |

For a world-space receiver, take `floor((world.xz - grid.origin.xy) * grid.origin.z)`. Add the camera position first if the receiver is eye-relative. Reject negative coordinates and cells at or beyond `width` or `height` before indexing. An empty grid has zero dimensions and counts. Skip the lookup when empty.

Read `ranges[z * grid.width + x]` and visit `indices[first .. first + count)`. Each 12 m square lists every disc touching it, including tangencies. Test the receiver against each light's horizontal cutoff before shading. There is no fixed limit on lights per cell. Counts are accumulated first, then a prefix sum reserves contiguous slices filled in scene order.

## Sources and energy

Only static instances with `nearD <= 0 < farD` contribute. The collector inspects referenced `Lamp` triangles once per active mesh and selects compact, bright, warm or neutral heads. The measured landscape heads span 0.13 to 2.66 m horizontally and 0.12 to 0.25 m vertically. The filter allows small tolerances and rejects flat lenses, glints, low vehicle lamps, larger landmark globes and broad architectural lighting. This is a geometry and colour heuristic. Recheck the survey when adding another lamp family.

`place` supplies the scaled and rotated model axes. The midpoint of the transformed luminous bounds gives one pool per fixture, including the centre between twin pendants. Exact coincident centres keep the first source. `centre.xyz` is the absolute world position. The height `h` in `energy.w` excludes elevation at the instance base. `centre.w` is `clamp(h * 4.35, 10, 42)` metres.

The mean lamp vertex colour times instance tint is clamped to sRGB range and linearised with the shader's transfer curve. Divide by the brightest linear channel and multiply by `max(h, 2.8)²` to obtain `energy.rgb`. Apply artistic intensity in the shader. Inputs with invalid indices are ignored. An unrepresentable index count or a dense extent over 2²⁴ cells returns an empty grid.

## Focused Linux checks

`bash tests/check-nightlights.sh` runs the synthetic cases. These cover record offsets, transforms, twin heads, colour, height clamps, duplicates, exclusions, invalid input, stable ordering, negative coordinates, exact edge and corner tangencies, and a cell containing at least 257 lights.

`bash tests/check-nightlights.sh --scene` also builds the portable world from `assets/pearl.map`, including parked cars. It compares every source with an independent survey of the landscape layer, checks cell membership by closest-point distance, repeats collection byte for byte and adds every traffic style and the cockpit as an exclusion test. Only the focused test binary and its temporary objects are built.

| Linux measurement | Current landscape | Before [verge clearance](VergeClear.md) |
| --- | ---: | ---: |
| Near-band fixtures | 6,593 | 6,657 |
| Occupied cells | 28,977 | 29,105 |
| Indices | 108,007 | 108,967 |
| Occupied p50 / p95 / p99 / max | 3 / 8 / 10 / 15 | 3 / 8 / 10 / 15 |
| Four buffer payloads | 1,851,516 bytes | 1,857,404 bytes |

Both surveys span 581 × 260 cells from (−3804, −1512) m and heights of 2.88 to 10.82 m. Replacing only the staged landscape source with its pre-clearance version restored the original 64 poles. The reference script uses rounded positions and heights. Its 1.23 MiB estimate assumes 2-byte indices and 4-byte ranges. The required 32-bit indices and two-field ranges use **1.766 MiB** on the current map, including grid and emitters, before allocator overhead.
