# Street lighting field

Copy `assets/sky/streets.rgba8` to `resourceDir/sky/streets.rgba8`. In Objective-C++, include `Streets.hpp` and call `pearl::loadStreetLighting(device, resourceDir, texture)`. A missing or incorrectly sized file returns false without changing the output. Bind it as a linear `RGBA8Unorm` shader-read texture; it is not sRGB. In Metal, include `Streets.metal.h`:

```metal
PearlStreetLighting street = pearlStreetLighting(streetField, worldPosition, normal, gradeY);
float3 ambient = skyDiffuse * albedo * (street.visibility + street.bounce);
```

`gradeY` is the local ground height in world metres. `normal` is a normalised world normal. `skyDiffuse` is the incoming diffuse sky term, already irradiance divided by pi, e.g. from `pearlSkyDiffuse`. The result is relative to that sky term and the surface albedo. `bounce` uses a warm, fixed linear facade colour, as the map has no usable facade colours; it is a low-order diffuse approximation, not a light source or physically solved global illumination. Apply it only once. Do not apply this field to direct sun, specular reflections, or emissive materials.

The RGBA bytes are linear sky visibility, bounce strength, occlusion-weighted building height divided by 510 metres, and nearest-building contact distance divided by 32 metres. Sky visibility is the cosine-weighted visible upper hemisphere from a point 1.5 m above the flat datum; bounce strength is 0.35 times the blocked fraction. A conservative max-height pyramid helps distant slender footprints survive sampling. Sixty-four azimuths and 32 logarithmically spaced distances extend to 420 m. A blocked horizon slope `s` removes `s*s/(1+s*s)` of the cosine-weighted upper hemisphere. The footprint interior extends the nearest exterior result, preventing a black interpolation seam at a wall.

The helper fades the effect above 65–100% of the occlusion-weighted building height, returns neutral outside its rectangle, and reduces its strength for non-upward-facing surfaces. A subtle contact factor approaches 0.92 beside buildings and fades to 1 over 8 m; this is separate from the baked visibility. The ground-relative height is `worldPosition.y - gradeY`, so a road on a raised grade does not incorrectly lose the effect. Supply the same grade used by the rendered terrain: a single flat bake cannot account for local terrain occlusion, bridges, or elevation-varying views. Never use the field inside enclosed interiors. Building surfaces and upper storeys need their own lighting; the fade is an approximation to avoid a street-level shadow extending up a tower.

Coverage is x [-4200, 2400), z [-3400, 2306.25), with +x east and +z south; 3072 x 2656, 2.1484375 m per texel, top row at minimum z. It covers every mapped local `building`/`buildingpart` and the mapped roads including the entry. Skyline polygons are included where they intersect the rectangle, but off-map obstacles beyond its edge cannot cast into it. Thin footprints below a texel, missing map data, overhangs and enclosed courtyards cannot be recovered from a 2D height raster. Six elevated local building parts are conservatively treated as solid down to the ground; this overestimates their sky blockage. The field also bakes the mapped structure, not procedural geometry added later. Use runtime shadows for moving objects and the actual sun.

Regenerate on a Linux compute node from the repository root:

```sh
g++ -O3 -std=c++20 -fopenmp tools/horizon/bake.cpp src/Map.cpp -o /path/to/build/bake
OMP_NUM_THREADS=8 /path/to/build/bake assets/pearl.map /path/to/output/streets.rgba8
python3 tools/horizon/test.py /path/to/build/bake
```

The output is 32,636,928 bytes (31.125 MiB), tightly packed row-major RGBA8, with no header. The test builds synthetic open sky and a single building and checks blockage, azimuth symmetry, height ordering, colour-bounce strength, contact and wall-edge extension. On macOS, compile `tools/horizon/check-metal.mm` with `clang++ -std=c++20 -fobjc-arc -framework Foundation -framework Metal` and run it with `src/Streets.metal.h` as its argument; its five GPU probes check ground lighting, height fade, raised-grade compensation, outside-coverage behaviour and vertical-normal masking. It writes temporary files in the OS temporary directory. The tool validates the map and refuses to bake if a local building falls outside the fixed bounds. The source map credits OpenStreetMap contributors and is distributed under ODbL 1.0; this field is derived from that map.
