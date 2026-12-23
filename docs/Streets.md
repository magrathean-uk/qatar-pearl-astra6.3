# Street lighting field

Copy `assets/sky/streets.rgba8` to `resourceDir/sky/streets.rgba8`. In Objective-C++, include `Streets.hpp` and call `pearl::loadStreetLighting(device, resourceDir, texture)`. A missing or incorrectly sized file returns false without changing the output. Bind it as a linear `RGBA8Unorm` shader-read texture; it is not sRGB. In Metal, include `Streets.metal.h`:

```metal
PearlStreetLighting street = pearlStreetLighting(streetField, worldPosition, normal, gradeY);
float3 ambient = skyDiffuse * albedo * (street.visibility + street.bounce);
```

`gradeY` is the local ground height in world metres. `normal` is a normalised world normal. `skyDiffuse` is the incoming diffuse sky term, already irradiance divided by pi, e.g. from `pearlSkyDiffuse`. The result is relative to that sky term and the surface albedo. `bounce` uses a warm, fixed linear facade colour, as the map has no usable facade colours; it is a low-order diffuse approximation, not a light source or physically solved global illumination. Apply it only once. Do not apply this field to direct sun, specular reflections, or emissive materials.

The RGBA bytes are linear sky visibility, bounce strength, occlusion-weighted building height divided by 510 metres, and nearest-building contact distance divided by 32 metres. Sky visibility is the cosine-weighted visible upper hemisphere from a point 1.5 m above the flat datum; bounce strength is 0.35 times the blocked fraction. A conservative max-height pyramid helps distant slender footprints survive sampling. Sixty-four azimuths and 32 logarithmically spaced distances extend to 420 m. A blocked horizon slope `s` removes `s*s/(1+s*s)` of the cosine-weighted upper hemisphere. The footprint interior extends the nearest exterior result, preventing a black interpolation seam at a wall.

The helper fades the effect above 65–100% of the occlusion-weighted building height, returns neutral outside its rectangle, and reduces its strength for non-upward-facing surfaces. A subtle contact factor approaches 0.92 beside buildings and fades to 1 over 8 m; this is separate from the baked visibility. The ground-relative height is `worldPosition.y - gradeY`, so a road on a raised grade does not incorrectly lose the effect. Supply the same grade used by the rendered terrain: a single flat bake cannot account for local terrain occlusion, bridges, or elevation-varying views. Never use the field inside enclosed interiors. Building surfaces and upper storeys need their own lighting; the fade is an approximation to avoid a street-level shadow extending up a tower.

Coverage is x [-4200, 3637.5), z [-3400, 2306.25), with +x east and +z south; 3648 x 2656, 2.1484375 m per texel, top row at minimum z. It covers every mapped local `building`/`buildingpart` and the mapped roads including the entry. Skyline polygons are included where they intersect the rectangle, but off-map obstacles beyond its edge cannot cast into it. Thin footprints below a texel, missing map data, overhangs and enclosed courtyards cannot be recovered from a 2D height raster. Six elevated local building parts are conservatively treated as solid down to the ground; this overestimates their sky blockage. The field also bakes the mapped structure, not procedural geometry added later. Use runtime shadows for moving objects and the actual sun.

Regenerate on a Linux compute node from the repository root:

```sh
g++ -O3 -std=c++23 -fopenmp tools/horizon/bake.cpp src/Map.cpp -o /path/to/build/bake
OMP_NUM_THREADS=8 /path/to/build/bake assets/pearl.map /path/to/output/streets.rgba8
python3 tools/horizon/test.py /path/to/build/bake
```

The output is 38,756,352 bytes (36.96 MiB), tightly packed row-major RGBA8, with no header. The test builds synthetic open sky and buildings near the centre and at the east end and checks blockage, equal shade on all four sides of a square block, height ordering, colour-bounce strength, contact and wall-edge extension. On macOS, compile `tools/horizon/check-metal.mm` with `clang++ -std=c++23 -fobjc-arc -framework Foundation -framework Metal` and run it with `src/Streets.metal.h` as its argument; its five GPU probes check ground lighting, height fade, raised-grade compensation, outside-coverage behaviour and vertical-normal masking. It writes temporary files in the OS temporary directory. The tool validates the map and refuses to bake if a local building falls outside the fixed bounds. The source map credits OpenStreetMap contributors and is distributed under ODbL 1.0; this field is derived from that map.

## Bake and probe record

The first 2026-12-12 map contained 1,100 local building footprints/parts, including six elevated ones. The bake marked 224,630 occupied texels and 1,435,147 texels below 250/255 visibility; mean encoded visibility is 0.959168. Selected world-space probes, shown as raw (visibility, bounce, height, contact) bytes, are: centre (0, 0) `(199, 19, 50, 255)`; mapped building near (-175, 77) `(157, 34, 10, 0)`; entry (-2500, 300) `(235, 7, 37, 255)`; open edge (-4100, -3300) `(255, 0, 0, 255)`. The saved texture loaded successfully as 3072 x 2656 RGBA8Unorm on Metal. The synthetic and GPU checks above passed.

The first field was baked on Isambard-AI using the existing allocation. Slurm allocated one 72-CPU node, with eight OpenMP threads requested and used. The bake itself took 4.615 s; the job elapsed 19 s and used 39.714 CPU seconds. Slurm did not report a usable peak RSS. The first AIRR job failed before baking because its default compiler was too old; the successful retry loaded GCC 14.2. During a gateway outage, a comparison bake ran on the existing Linux Hostman build machine (32 vCPUs, 64 GiB RAM) with eight threads: 15.307 s, 118.70 CPU seconds, and 149,424 KiB peak RSS. Across 32,636,928 bytes, the two outputs differed in six bytes by one quantisation level.


After the survey corrected tower heights and the setbacks on Street 201, the Isambard-AI bake took 4.608 s. It changed 191,209 of 8,159,232 grid cells. This second version is the one bundled with the app.

The eastern extension preserves the 2.1484375 m spacing. The 3,648 × 2,656 texture includes 1,112 building parts and six raised footprints. The 12-thread Hostman run took 12.168 s and found 228,478 occupied cells, 1,447,065 with visibility below 250/255 and 11,874 shaded cells east of the former boundary. The four sample points above retain their values. An additional synthetic building at x = 3,200 m and the corresponding Metal coverage check both pass.

On 23 December 2026 the field was baked again from the current map, in 17 s on four CPU threads. Sixteen buildings had changed height since the previous bake, among them way 1430847217 from 120 to 30 m and way 489605875 from 9 to 30.9 m. Rays now start at the centre of a texel. Before, they started at its corner, which moved the field by about 1.07 m on both axes and shaded opposite sides of a building differently. The four probes read centre `(202, 19, 49, 255)`, building `(144, 39, 8, 0)`, entry `(235, 7, 37, 255)` and open edge `(255, 0, 0, 255)`, and 1,446,768 texels lie below 250/255 visibility. GCC and Clang builds give the same bytes. `bash tests/check-streets.sh` bakes the map again and fails when the committed file is out of date, so a change of a building height needs a new bake in the same commit.
