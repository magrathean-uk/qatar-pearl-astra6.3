# Cast iron road covers

Kerb slot grates, lane manholes and footway hatches were plain `Metal` decals. Metal takes a traced screen, probe and sky reflection scaled only by `1-.68*rough`, so the covers read as a blue disc, a kerb mirror and cobalt squares (freeViews22 g11, g14, v7). The survey stills (boulevardRoll22 Q_8004, Q_8040) show dry, dark brown-black cast iron.

## Tag (geometry unchanged)
`Roads.cpp` `decalPoly` takes an optional class. `roadiron::tag` (src/RoadIron.hpp) relabels only the UVs of the ring `flatPoly` just wrote, as centred local metres solved from `p - centroid = r*x + t*y` (t carries the grade):

| class | call | outline |
|---|---|---|
| 1 grate | kerb gully, tint .10/.10/.105 | .42 x .90 |
| 2 manhole | lane disc, tint .17/.165/.16 | 14-gon, radius .33; lid inscribed |
| 3 hatch | footway cover, tint .52/.52/.50 | .60 square |

`u = 6144 + x`, `v = -6144 - 8*class + y`, Metal only. The window is outside world coordinates (flatPoly UVs), the bronze pair (1784, -1784), the cabin and traffic glass tags (1024+, Chrome 2048-2053), the leaf and sign atlases and the hedge V. Positions, normals, tints, topology, objects, LOD and studs, rails and the Teatro plates are untouched. The hook is `$BOLYKI_JOB_OUTDIR/Roads.patch` (include, default argument, three call sites, one helper call).

## Shading (src/Pearl.metal, src/RoadIron.metal.h)
- Material: brown-black patina, lighter worn tops, restrained stipple, a narrow seat groove, keyholes or lifting eyes, cross ribs and a ring (manhole), a spine, cross rib and slim transverse slots (grate), staggered raised bars (hatch). Pulses are box-filtered by their running integral, edges by the pixel footprint; fine detail fades to its mean, relief fades from 9 to 32 m.
- Roughness band: tagged iron writes 1.0 into the RGB10A2 G-buffer. Codes 1017-1023 are reserved for it; other Metal stays at or below .57 (plain .36, bronze .565).
- develop: no `reflectionAt` for Metal in the band (no screen trace, probe, sky or ground mirror).
- lighting, day: diffuse albedo with the asphalt's sun-neutral balance (.89/.925/1) instead of Metal's .29, sun highlight weight .12 (asphalt .09, Metal .92). Night: shaded as Asphalt for lamp pools and drive beams, so no sharp glint.
- Vertex: tagged iron is not a static reflector, so it is jittered and accumulated like the road; temporal history is not capped at .55.
- No textures, pipelines or draw calls added.

## Checks
- `tests/check-roadiron.sh` (Linux): builds the road layer untagged and tagged, requires bit-identical geometry, counts and indices apart from cover UVs; 3694 grates, 757 manholes, 1575 hatches (graded up to 5.2%), exact outlines, metre UVs, no stray tags, ordinary Metal intact; requires every corner of a grate on a graded road within 1 cm of its seat on the asphalt; runs the shader pattern for near contrast, far flattening and box-filter agreement.
- `tests/native-roadiron.sh` (Mac): compiles Pearl.metal, GPU pattern equals the portable arithmetic, tag and band decoding through a real RGB10A2 store, and a rendered road (day, low sun ahead, haze, night) with old and new covers side by side: iron about 0.35-0.45 of the asphalt, neutral hue, no sky mirror.

## Limits
- Night drive beams were not rendered in the native check (no headlight state in a static fixture); the Asphalt mapping is by construction.
- Under a low gold sun the iron sits slightly warmer than the asphalt, which alone gets a cool sky-dome term.
- Other Metal decals (studs, Teatro plates) keep the old finish by design.
