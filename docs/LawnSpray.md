# Qanat lawn sprinklers

In Drive 01, frames Q_0869 to Q_0878 show a short silver fan on the front island and overlapping sprays beyond the drive. Q_0874 gives a good scale comparison. Q_0876 separates the two near the kerb. The foreground spray skims the grass more closely than the garden sprays.

The five measured centres sit on the `DrivewayTurf` grass beside Street 201 (way 256499053, drives 771916793 and 771916794). D is 0.43 m inside the original image fit to clear the return. The table gives world metres. The tips sit another 38 mm above the listed y.

| Site | x | Turf y | z | Horizontal throw | Max rise above tip |
| --- | ---: | ---: | ---: | ---: | ---: |
| A | −381.200 | .132 | −765.280 | 1.57–1.97 | .053 |
| B | −377.240 | .134 | −780.120 | 1.88–2.45 | .160 |
| C | −378.200 | .134 | −776.800 | 1.81–2.34 | .202 |
| D | −376.840 | .135 | −774.480 | 1.51–1.97 | .135 |
| E | −375.120 | .129 | −775.960 | 1.61–1.93 | .099 |

## Model

[LawnSpray.metal.h](../src/LawnSpray.metal.h) estimates four throws per head from the views. Jet lengths, flight times, dispersion and movement are artistic fits. Each throw uses a landing level sampled on the actual grass, including the falling bank at E. A local slope adjusts the level as the head turns by up to 4.1 degrees.

At flight fraction `u`, displacement is `u × (chord + (1 − u) × bow)`. The vertical bow is half gravity times flight time squared. The small sideways bow accounts for the change in bearing between release and landing. The projected curve is linear along the axis perpendicular to its bow. When looking nearly down a stream, the shader instead solves the quadratic along the bow and keeps both sides of its apparent turn. Two tangent corrections locate the closest approach to the viewing ray.

The narrow core breaks up early. A wider, translucent distribution carries the fine spray out and down, fading through the final part of flight. Two scales of the lagoon shader's continuous noise move with emission time. The pixel footprint filters the core and reduces unresolved glints. Daylight, haze and the angle to the sun control the silver highlights and forward scattering.

## Integration and limits

Include the header immediately after `LagoonSpray.metal.h` and call `lawnSpray::apply(scene,uv,raw,v)` after the lagoon in `develop`, guarded by `#if PEARL_LAWN_SPRAY`. Define `PEARL_LAWN_SPRAY=0` for the Metal compiler to omit the effect. Default is on.

The night flag, sun below the horizon, camera outside 66 m of the group or the whole garden behind the view skip all ray work. Each head fades from 37 to 56 m. The jittered `rayAt` and reversed `eyeDepth` clip the garden and individual head boxes before solving. Each contribution also checks its own distance against the near plane and opaque depth, including vehicles, trunks and posts. The depth approximation uses the centre of the local stream and feathers on the visible side only.

The effect uses fixed world bounds and has no runtime map registration. If these lawns change, recheck the fit against the mesh. It adds no resources, draw calls, material edits, reflected geometry, shadows or road wetness. Temporal history uses the underlying scene depth.

## Focused check

Run `bash tests/check-lawnspray.sh` on Linux with `assets/pearl.map`. It samples the near road triangles under every throw at 33 times and 33 flight fractions. It checks turf, lift, gravity, range and landing. Rays from Q_0874, Q_0876, the close Spray view and a vertical view check the shared closest-point solve, culling and foreground cut-off. Native comparison should use identical cameras and time with the switch off and on, including the island, the drive, a passing vehicle and night.
