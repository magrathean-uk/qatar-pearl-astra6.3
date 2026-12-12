# Golden-hour sky layer

A real photographed cloud deck replaces most of the procedural sky when the sun is low. The day sky, the diffuse sky light, the shadowed directional sun and the specular setup are unchanged; above sun.y 0.325 the output is byte-identical to the renderer without the layer.

## Source and attribution
- Citrus Orchard (Pure Sky), Poly Haven, by Dimitrios Savva and Jarod Guest. Licence CC0. https://polyhaven.com/a/citrus_orchard_puresky
- Input: `citrus_orchard_puresky_4k.hdr` (4096x2048 Radiance RGBE), md5 `a9c00c36d814cc868113382c0d3fe27f`, local copy `/Volumes/4TB/dev/assets/the-pearl-qatar/survey/golds/`. Download URL: https://dl.polyhaven.org/file/ph-assets/HDRIs/hdr/4k/citrus_orchard_puresky_4k.hdr
- Selected direction: trial E (`/Volumes/4TB/dev/assets/the-pearl-qatar/builds/filmstage9/goldhdr11b/E`, script `.skies11b.sh`), which used the 1K file through `tools/sky/prefilter.cpp`.

## Asset
`assets/sky/twilight.rgb9e5`, 4,194,352 bytes, md5 `85755176226dc00c6b4580314c6e1f04`, payload FNV-1a `2d3197ba`.
- 48 byte header (`pearl::golden::Header` in `src/GoldenHour.hpp`): magic `PTWLGT1`, 2048x512, source sun, scale, source size, payload checksum.
- Payload: 2048x512 packed RGB9E5 (shared exponent, 9 bit mantissas), top row zenith, bottom edge horizon; upper hemisphere only, at 2048x1024 full-sphere density. Longitude u = atan2(z,x)/(2 pi)+0.5, as `Sky.metal.h`.
- Reconstruction: each texel is the area average of 2x2 source texels, times 0.0571322. That is the trial's exact prefilter normalisation (0.1 / p95, p95 1.75033 on the 1K file); the 4K file measures p95 1.74932 (scale 0.057165), so trial E's exposure is kept. Largest RGB9E5 error 0.195% of the texel's brightest channel.
- Source sun: luminance-weighted centroid of texels at or above 3/4 of the peak within 2.5 degrees of the brightest texel: (0.27861369, 0.13042696, 0.95150578), 7.49 degrees altitude (trial, brightest 1K pixel: 0.267, 0.132, 0.955). Stored in the header and in `pearlGoldenSourceSun` (`src/GoldenHour.metal.h`); `tests/check-twilight.sh` keeps them equal.

## Regenerate
```
g++ -O2 -std=c++20 -Isrc tools/sky/twilight.cpp -o twilight
./twilight citrus_orchard_puresky_4k.hdr assets/sky/twilight.rgb9e5      # optional: --scale S
md5sum assets/sky/twilight.rgb9e5                                         # 85755176226dc00c6b4580314c6e1f04
```
Portable, single threaded, deterministic, about 0.2 s. Run on Linux Hostman (g++ 13.3, x86_64) and on the Mac (Apple clang): both produce the same md5. A new source needs a new `pearlGoldenSourceSun` from the tool's `sun=` line.

## Runtime
- Load (`src/GoldenHourMetal.hpp`, called from `Renderer.mm` after the day sky): the whole file is validated (size, magic, dimensions, checksum, unit sun) and expanded to an RGBA16F texture with a full 12 level mip chain, filled by a blit `generateMipmapsForTexture` at init. About 11 MB of GPU memory, 4 MB on disk. Missing, partial or corrupt files log one line and leave the day sky; the layer also needs the day image sky (`pad0` bit 0). `PEARL_GOLDEN=0` disables it for A/B captures.
- Binding: `ViewData.pad0` bit 8 (`goldenSkyFlag`). Texture slots: `lighting` 9, `develop` 9, `waterfront` (mirror pass) 4, `rearSky` 1. A 1x1 fallback is always bound.
- Weight g = 1 - smoothstep(0.17, 0.325, sun.y): full layer at and below 0.17, none from 0.325; default morning 0.413 is pure day. Constants in `pearl::golden::weight` and `pearlGoldenWeight`.
- Mapping: azimuth follows the frame sun; altitude is warped piecewise linearly so the photographed sun lands on the frame sun with horizon and zenith fixed (as `pearlSkyUV`). Roughness selects mip level roughness*11 (box mips at 2048 match the footprint of the 1024 GGX day pyramid at level roughness*10).

## Exact gains (trial E, scaled by g)
In `sceneSky` (camera sky, horizontal haze, traced reflections, rear mirrors):
```
upper     = ray with y >= 0.009
photons   = golden sample(upper, roughness)
cloud     = min(photons, 0.94) * (6.25, 5.02, 4.05)
amberSky  = mix(cloud, horizonL, 0.60 * exp(-altitude * 13.9))
skyL      = mix(skyL, amberSky, 0.795 * g)
scattering *= mix(1, 0.41, g)
```
The 0.94 cap holds the photographed sun under the single procedural disc (radius 0.266 degrees, unchanged), so there is no second sun. In `imageSky` (the zenith term of `sceneSky`, and broad sky reflections on rough dielectrics, water and glass) every day-panorama tap becomes mix(day, golden, g), sampled only where its weight is non-zero, then the existing min(0.18)*5 bound. Diffuse sky light stays on the day convolution, as in the trial.

## Checks
- `tests/check-twilight.sh` (portable; Linux Hostman and Mac): codec, blend curve, file validation, committed asset checksum and shader constants.
- `tests/native-twilight.sh` (Mac, under `hostload run --pool xcode`): production `Renderer.mm` and `Pearl.metal`. Day (sun.y 0.413 and 0.33) byte-identical with and without the layer; low sun changes sky and water, warmer, brightest sky pixel on the frame sun, nothing else saturates; fades steadily through 0.2, 0.25, 0.3; truncated, corrupt and `PEARL_GOLDEN=0` match the day sky exactly. 640x360 GPU time 0.86 ms against 0.84 ms.
- Against the original renderer (HEAD 8093889) the day and the low-sun fallback stills are byte-identical.
- App stills at the trial views (1386x780), PSNR against trial E: dawn 45.4 dB, reveal 42.9, open 42.7, road 34.8, marina 24.5 (sun.y 0.246, half way down the ramp, so a half blend by design); the day build against E scores 21.3 to 25.8.
