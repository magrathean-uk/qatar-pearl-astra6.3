# Porto Arabia lagoon plumes

Three white aerating plumes stand in lagoon 151543355 behind the Porto Arabia welcome gates. The nozzle bases were fitted to eight camera observations and the north-up orthophoto (survey `lanes17/lakeShow22.jpg`, frames Q_4855 to Q_4868, chiefly Q_4867).

| Plume | x | z | Crest above water |
| --- | --- | --- | --- |
| West | -1209.882 | -167.7 | 6.4 m |
| Middle | -1195.491 | -181.375 | 7.3 m |
| East | -1179.628 | -195.591 | 6.8 m |

All three rise from the lagoon surface at y = -0.32 (Terrain `kLagoon`).

## Rendering

[`LagoonSpray.metal.h`](../src/LagoonSpray.metal.h) runs inside `develop`, after surface reflections and before the highlight scalar, the windscreen and the film curve. It adds no buffers, bindings, passes, vertices or CPU frame data. For each pixel ray it:

* clips the ray at the pixel's own depth, so the car body, cockpit, glass, buildings, trees and any nearer surface hide the spray exactly; open sky leaves the ray unbounded;
* rejects each plume with a horizontal bounding cylinder (6.4 m radius, water to crest + 1.6 m) before any exponential, power or cosine;
* integrates in closed form a tight tapered jet column (Gaussian in distance from the vertical axis, 0.17 m at the nozzle, widening 0.05 m per metre, fading above 45% of the crest);
* integrates 14 Gaussian mist parcels per plume analytically along the ray. Each follows a ballistic rise to 80-100% of the crest, then a drag-limited fall (terminal 3.1 m/s), drifting outwards and widening from 0.24 m to about 1.6 m over a 2.6 s life. Parcels are seeded per emission cycle, so the pattern never repeats on a short loop and leaves real gaps;
* adds a flattened foam skirt at the foot and, only where the visible surface is lagoon `Water` at the plume level, a churning foam disc (about 3 m) and three expanding rings out to 9 m.

The column pulses travel upwards at the local jet speed, `(v0 - sqrt(v0^2 - 2gh))/g`, so motion reads as rising water rather than flicker. Everything is a smooth function of `ViewData.eyeTime.w`; the probe measures a 60 Hz frame step of at most 0.018 in luminance on a moving crown.

Lighting is pearly white: sky ambient plus a Henyey-Greenstein forward lobe (g = 0.62) so the mist glows against the sun. Coverage is capped at 74% so the background always shows through. At night a faint cool-white ambient keeps the plumes readable without lighting them. Coverage (not optical depth) fades from 220 m to zero at 300 m.

## Trigger

`ViewData.pad0` bit 11 (`lagoonSpray::flag`). The renderer sets it only when:

1. upload registered the scene: static `Water` triangles at y -0.32 +- 0.03 (all three corners, through each object's yaw, scale and translation; pitched or rolled objects ignored) cover all three nozzles and eight points 4 m around each, while three dry shore points 5 m past the traced lagoon edge carry no such water. Displaced, sea-level, tilted, empty or synthetic slab scenes stay off;
2. the main camera is finite, within 329 m of the middle plume and the 29 m sphere around all three plumes touches the view frustum.

The flag is set after the rear-view copies of `pad0`, so mirror views never trace the spray. `PEARL_LAGOONSPRAY=0` disables registration.

## Cost

Flag clear: one bit test per pixel. Flag set: a distance check, one ray and three cylinder tests per pixel (square roots only). Inside a plume's screen footprint: one closed-form column, up to 14 parcel integrals (one hash, one exponential, one power, then two rational erf approximations and an exponential if within 3 sigma) and one skirt integral per plume crossed. Foam and rings cost three exponentials and a cosine on lagoon water within 9 m of a nozzle. No texture reads beyond the existing depth value and, when flagged, one material read.

## Limits

* The plumes are fixed in the lagoon; the shader cannot be moved by the scene. A re-surveyed lagoon or nozzles needs a fresh fit of the constants in `LagoonSpray.metal.h` and the shore probes in `LagoonSpray.hpp`.
* The water rings are additive light, not normal perturbation; reflections on the water do not bend.
* The plume does not cast shadows or appear in the water reflection, rear mirrors or probes.
* Temporal history accumulates the plume over sky pixels like any other colour; water pixels are already excluded from history.
* The probe uses the default daylight sun; golden-hour and haze tints come only through the sun direction.

## Checks

* Linux: `bash tests/check-lagoonspray.sh` builds the real terrain from `assets/pearl.map`, registers it and rejects displaced, sea-level, pitched, empty, synthetic water and non-water slab scenes. It also checks the view gate: facing, reverse, 360 m and non-finite views.
* Mac: `bash tests/native-lagoonspray.sh` compiles the production Metal library and dispatches 193 probes through the real `lagoonSpray::apply`. It checks the jet base, column and crown at all three plumes, translucency, sky behind, exact pass-through for a nearer occluder, the cockpit, empty sky above, a clear flag, a 420 m and a non-finite view, night dimming, fading at 284 m, a two-second 60 Hz sweep (moving, no strobing), gaps across a mid-height scan, foam on water but not grass, and moving rings. It also registers the real terrain.

Image comparison and GPU profiling against Q_4867 belong to integration.
