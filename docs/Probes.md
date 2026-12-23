# Reflection probes

This is an offline, static-scene reflection field. The CUDA baker calls the available C++ world builders, uses their actual `Scene` meshes and instances, chooses the same near/far LOD bands as the renderer at each probe, and traces a two-level instance/mesh BVH. Each probe records a 128 x 64 full lat-long panorama with four subpixel samples. A primary miss is transparent, so the current runtime sky or ground shows through. Hits use linearised vertex tint, the renderer's approximate sky and warm bounce, and a shadowed directional sun. SSR, Fresnel and exposure are not baked.

The partial trial at `/Volumes/4TB/dev/assets/the-pearl-qatar/builds/probes/pearl-probes-v2-partial-20261212.prb` is **not final**: it contains roads, districts and landscape only (layer mask 22); terrain, landmarks, signs and street life were not present. It was baked for the earlier sun `(0.68, 0.47, 0.56)`, not the chosen final sun `(0.878, 0.413, -0.219)`. The runtime sun-mismatch fade therefore suppresses it with the final sun. The baker now defaults to the chosen sun and supports `--sun X Y Z`. The trial also predates the closed-roundabout and separated bridge/underpass placement fixes. Rebake after all layers land. The contact sheet `preview-v2-partial-20261212.png` beside it is a visualisation of the actual atlas, not a game screenshot; blue is a preview background for transparent sky misses.

## Runtime contract

`src/Probes.hpp` is portable C++23. `readProbes(path, file)` validates the complete file and leaves the output unchanged on failure. `nearestProbes(file.points, {x,y,z})` returns four IDs and weights. The weights smoothly fall to zero between 80 m and 140 m from the nearest probe; beyond that use the sky fallback. Select probes for the relevant camera or reflected object position, not the world origin. Probe positions are world metres, +x east, +y up, +z south. The selection structure is 32 bytes, aligned to 16, matching Metal's `PearlProbeSelection`.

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

## Rebuild when the world is complete

From a fresh isolated snapshot of the final repository, including `src/`, `tools/probes/`, and `assets/pearl.map`, on a Linux machine with CUDA 12.6:

```sh
mkdir -p "$CLEAN_DEV_BUILDS/pearl-probes"
tools/probes/build.sh cuda "$CLEAN_DEV_BUILDS/pearl-probes/bake"
OMP_NUM_THREADS=8 "$CLEAN_DEV_BUILDS/pearl-probes/bake" assets/pearl.map \
  /path/to/output/probes.prb
```

Leave out `--sun` for the shipped file. The baked sun must match the engine's default `Frame.sun` in `src/Pearl.hpp`, which is also the baker's default. A file baked for a distant direction loads without an error but adds nothing to the reflections.

For example, from the final source snapshot on the Mac, submit and retrieve one scoped job (replace the task-specific scratch name and output filename if reusing this example):

```sh
snapshot=/path/to/final/snapshot
output=/Volumes/4TB/dev/assets/the-pearl-qatar/builds/probes/final.prb
tar -C "$snapshot" -cf - src tools/probes assets/pearl.map | airr-connect connect \
  'd="$SCRATCH/pearl-final-probes"; mkdir -p "$d"; tar -xf - -C "$d"'
airr-connect connect 'cd "$SCRATCH/pearl-final-probes" && sbatch --parsable --output=probes-job.log tools/probes/airr-job.sh'
# Check this job has completed successfully before retrieving its output.
airr-connect connect 'cat "$SCRATCH/pearl-final-probes/probes.prb"' > "$output"
```

Run actual precomputation on the AIRR compute allocation, never its login node. `tools/probes/airr-job.sh` is a Slurm batch script requesting one GPU, eight CPU threads and ten minutes; set `PROBE_OUTPUT` and `PROBE_SUN_X`, `PROBE_SUN_Y`, `PROBE_SUN_Z` if needed. Transfer only the project source snapshot and map to the named task scratch, submit with `sbatch`, then retrieve the result to `/Volumes/4TB/dev/assets/the-pearl-qatar/builds/probes/`. The script detects each available world builder by source filename; after new layers land, confirm the output mask is 127 and flags is 0. Inspect the built source list for any new auxiliary `.cpp` dependencies. Never ship a partial trial as the final asset.

The portable fallback is `tools/probes/build.sh cpu "$CLEAN_DEV_BUILDS/pearl-probes/bake"`, then run the same executable with `--cpu --limit 1` for a small diagnostic. `--limit` selects a subset of the normal set and is not a production bake. `tests/check-probes.sh` checks CPU hits, misses, instance transforms, LOD, nearest-probe fallback, corrupted/unsupported input, grade separation and closed-road coverage. On macOS, compile `tools/probes/check-metal.mm` with `xcrun clang++ -std=c++23 -fobjc-arc -framework Foundation -framework Metal` and run it with `src/Probes.metal.h`; it checks transparent, opaque, partially covered and changed-sun samples. `tools/probes/coverage.py mapfile probefile` measures horizontal road coverage; `tools/probes/preview.py probefile output.png` makes a contact sheet and requires Pillow.

## Trial measurements

The GH200 trial used one allocated node (72 CPUs, one GPU, 115,000 MB scheduler memory); the compute step requested eight CPUs and one GPU. It built 3,475,573 vertices, 2,489,784 triangles and 196,208 instances. The full partial-field trial used 2,347 probes, 19,226,624 panorama pixels and four rays per pixel, with 11,664,947 hit pixels. GPU buffers occupied approximately 290 MiB; the kernel took 0.805 s, the baker 4.086 s, and the Slurm job 58 s including compilation. The synthetic CUDA/CPU comparison passed at one quantisation level tolerance. For one real Qanat probe, 284/8,192 pixels differed from the Linux CPU result, mean absolute differences 0.153 RGB byte levels and 0.085 alpha levels; compiler/geometry rounding can change individual edge samples.

The trial is 81,297,988 bytes. Of 22,971 horizontally sampled road points, p95 distance to a probe was 24.9 m; 99.97% were within 60 m. Qanat, Gewan and Medina p95 values were 22.0 m, 20.0 m and 22.3 m respectively. These are horizontal distances, not proof of coverage through overpasses. The final map and scene must be rechecked after integration.
