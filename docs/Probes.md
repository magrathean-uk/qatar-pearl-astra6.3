# Reflection probes

This is an offline, static-scene reflection field. The CUDA baker calls the available C++ world builders, uses their actual `Scene` meshes and instances, chooses the same near/far LOD bands as the renderer at each probe, and traces a two-level instance/mesh BVH. Each probe records a 128 x 64 full lat-long panorama with four subpixel samples. A primary miss is transparent, so the current runtime sky or ground shows through. Hits use linearised vertex tint, the renderer's approximate sky and warm bounce, and a shadowed directional sun. SSR, Fresnel and exposure are not baked.


## Runtime contract

`src/Probes.hpp` is portable C++20. `readProbes(path, file)` validates the complete file and leaves the output unchanged on failure. `nearestProbes(file.points, {x,y,z})` returns four IDs and weights. The weights smoothly fall to zero between 80 m and 140 m from the nearest probe; beyond that use the sky fallback. Select probes for the relevant camera or reflected object position, not the world origin. Probe positions are world metres, +x east, +y up, +z south. The selection structure is 32 bytes, aligned to 16, matching Metal's `PearlProbeSelection`.

`src/ProbesMetal.hpp` supplies `pearl::loadProbeTextures(device, path, output, allowPartial=false)`. It creates a linear `RGBA8Unorm` texture and releases its temporary CPU pixel copy. Missing, truncated, unsupported or partial data returns false and leaves the output unchanged. Only pass `true` for a deliberate partial-scene test. The path points to the `.prb` file; the integrator must package or otherwise provide it in the app's resources. Failure means use the existing sky/ground environment.

In Metal include `Probes.metal.h`. Pass the atlas, the four selected IDs and weights, world-space reflection direction, roughness, existing linear sky/ground environment, baked sun from `file.header.sun`, and current world sun to `pearlProbeRadiance`. It blends coverage-premultiplied city radiance with that environment and reduces the probe contribution if the sun direction changes. For glass, facade, chrome and paint, use this as the environment on an SSR miss, then apply the existing SSR confidence, Fresnel/coat and exposure once. For example, in the current reflection pass:

```metal
float3 environment = pearlProbeRadiance(probeAtlas, selected, reflected,
    roughness, skyGroundFallback, bakedSun, currentSun);
float3 incoming = mix(environment, ssr.rgb, ssr.a);
// Apply the existing material Fresnel and transmission to incoming.
```

The atlas stores hit RGB premultiplied by hit coverage in linear radiance divided by four; alpha is coverage, with zero for a pure miss. Its one-texel border wraps horizontally and clamps at the poles. The helper uses at most four probes and a five-tap angular approximation for roughness; it is not a full GGX prefilter or parallax-corrected cubemap. There is no dynamic traffic or weather, texture sampling, alpha-cutout foliage, physically traced indirect bounce, or time-of-day relighting. Foliage cards and facade materials use their vertex colours. In particular, dark or emissive window interiors and tiny silhouettes need the final scene/material implementation; probes complement rather than replace SSR.

## File format

Version 2 is little-endian: a 64-byte `ProbeHeader`, then `count` tightly packed float32 `(x,y,z)` positions, then a row-major RGBA8 atlas of `width * height * 4` bytes. Header fields are eight-byte `PEARLPRB`, uint32 version, count, columns, rows, tileWidth, tileHeight, width, height; float32 sun xyz and radiance range; uint32 layers and flags. Tiles are 130 x 66 including border, 32 columns, up to 3,500 probes; maximum file size is below 125 MB. Layer bits are terrain 1, roads 2, districts 4, landmarks 8, landscape 16, signs 32 and street life 64. Flags bit 0 means partial; the loader verifies it agrees with the mask. Unknown versions, flags, dimensions or sizes fail closed.

Probes follow drivable road centrelines, nominal spacing 25 m in Qanat, 28 m in Gewan/Medina and 32 m elsewhere. They use the road grade plus 1.65 m, reject points inside mapped buildings, and preserve distinct bridge and underpass heights; closed roads include their closing segment. Dense locations are deduplicated and a deterministic spacing scale grows only if the 3,500-probe budget is exceeded. The location set is not a 3D volume: coverage outside roads and on high floors is limited, and there is no geometric parallax correction.

