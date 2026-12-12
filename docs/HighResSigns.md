# Native-resolution sign atlas

Owner: signtex worker. Files: `src/SignTexture.hpp` (host loader), `src/SignTexture.metal.h` (lookup), the sign-specific lines in `src/Renderer.mm` and `src/Pearl.metal`, `tests/native-signs.sh` / `tests/native-signs.mm`.

## What changed
- `assets/textures/Sign.png` (4096 x 4096 CoreText atlas) was squeezed into the 1024 px material array with every other tile, so street-blade and fascia lettering was resampled to a quarter of its resolution. It now also loads at native resolution into its own `texture2d`: `RGBA8Unorm_sRGB`, private storage, full 13-level mip chain generated on the GPU (box filtered in linear light; verified). Bytes are the sheet's own sRGB encoding, identical to a CoreGraphics sRGB decode.
- The 1024 px array is unchanged: same dimensions, same slices, same Sign slice (kept as the fallback so the popcount slice indexing of Cloth, Facade and Merchants does not move).
- `material` binds it at `texture(5)`, `rearMaterial` (cabin mirrors) at `texture(2)`. `signAlbedo()` samples it with trilinear filtering and 8x anisotropy (signs are excluded from temporal jitter, so filtering alone carries the lettering). Routing is unchanged: only `Sign` with u in [2,3] and the Sign bit set in `ViewData.albedos`; plain signs (u in [0,1] or >= 4) never touch it. UVs are the contract's (u-2, v), top left origin.
- Fallback: no Sign.png, or one the array could not decode, means no Sign bit, plain vertex colour as before. If the array has it but the native load fails, a 1x1 placeholder is bound and the shader (`get_width()==1`) reads the array slice as before. A real texture is always bound, so no stale or empty slot (checked under Metal API validation).
- The waterfront reflection pass never sampled the sign atlas and still does not; shadow and overhead passes are untouched.

## Cost
- Memory: 86.0 MiB (`allocatedSize`) for the native sheet; the 64 MiB staging buffer is freed before `init` returns. Measured init delta native pack vs no-sign pack 91.8 MiB, which includes the pre-existing 1024 array slice.
- Load: about 100 ms (decode, upload, mip generation) on an M3 Pro.
- Draw: one extra texture binding per opaque and rear pass; one uniform branch per sign fragment. GPU median at the close test pose 0.601 ms vs 0.594 ms with the 1024 sheet (under API validation, 21 interleaved pairs).

## Evidence (tests/native-signs.sh, M3 Pro)
Run: `hostload run --pool xcode --wait 300 --strict --label pearl-sign-check -- bash tests/native-signs.sh` (the script also takes the xcode slot itself). Builds the production Pearl.metal and Renderer.mm into `$CLEAN_DEV_BUILDS`; no app launch. Packs: native (real Sign.png), legacy (the old ImageIO 1024 resample of it), none (no Sign.png), chart and chart-legacy (synthetic 6-texel bars).

```
Metal Apple M3 Pro
loader: 4096x4096 sRGB, 13 mips, 86.0 MiB private, level 0 exact, load 99 ms, bars mip1 188 (linear-correct 188), missing/corrupt -> fallback
init allocation MiB: native 160.3, legacy-1024 80.3, no-sign 68.6 (native extra 91.8)
d  3.5 m: fascia  796px detail native/legacy 21.68/19.61 (x1.11), blade 176px 35.08/26.96 (x1.30), fascia texels/px native 2.5 legacy 0.6
d  7.0 m: fascia  396px detail native/legacy 33.61/34.63 (x0.97), blade  86px 34.48/31.09 (x1.11), fascia texels/px native 5.0 legacy 1.3
d 14.0 m: fascia  196px detail native/legacy 50.27/47.71 (x1.05), blade  41px 24.43/23.64 (x1.03), fascia texels/px native 10.1 legacy 2.5
d 28.0 m: fascia   96px detail native/legacy 27.23/26.82 (x1.02), blade  19px 29.59/27.28 (x1.08), fascia texels/px native 20.2 legacy 5.0
chart d 2.0 m, 6-texel bars = 4.18 px: contrast at bar frequency native 0.343 legacy 0.034 (x10.0)
chart d 2.8 m, 6-texel bars = 2.99 px: contrast at bar frequency native 0.283 legacy 0.029 (x9.7)
mirror delta vs no-sign 41.39, vs legacy 0.85; water delta vs no-sign 0.00 (mean 157.5); GPU median ms native 0.601 legacy 0.594
native signs: PASS
```

Reading: on a 6-texel bar chart (the stroke width of the lettering) the native atlas transfers 10x the contrast at matched distance; the 1024 sheet cannot hold that frequency at all. On the real lettering the edge contrast of the street blade is 1.30x at 3.5 m; at 14-28 m both converge (mip levels meet, no extra aliasing). Plain signs and the Facade atlas are pixel-identical across all packs; rear mirrors show the artwork; water renders unchanged.

## Limits
- The array-fallback branch (native load fails but array load succeeds) is exercised only by code inspection; it cannot be forced without a corrupt-for-one-decoder file.
- The legacy comparison uses the old 1024 resample through the new sampler (8x anisotropy), not a build of the old shader.
