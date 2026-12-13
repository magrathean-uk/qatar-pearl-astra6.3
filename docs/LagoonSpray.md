# Porto Arabia lagoon aerators

Three aerators stand in lagoon 151543355 behind the Porto Arabia welcome gates. The nozzle bases were fitted to eight camera observations and the north-up orthophoto (survey `lanes17/lakeShow22.jpg`, frames Q_4855 to Q_4868). Film 21 shows the narrow V particularly well in Q_4865 and Q_4867. Each V meets the water at a point inside a thin ring. The pale blue-grey spray builds up well above that ring.

| Plume | x | z | Crest above water |
| --- | --- | --- | --- |
| West | -1209.882 | -167.7 | 6.4 m |
| Middle | -1195.491 | -181.375 | 7.3 m |
| East | -1179.628 | -195.591 | 6.8 m |

All three rise from the lagoon surface at y = -0.32 m (Terrain `kLagoon`).

## Rendering

[`LagoonSpray.metal.h`](../src/LagoonSpray.metal.h) runs in `develop` after surface reflections and before highlights, the windscreen and the film curve. The pixel's reversed depth limits the visible ray. Sky leaves it open. World positions are relative to the eye to keep centimetre-scale differences accurate.

* Each nozzle emits 18 fine streams on a shallow cone. For an apex height `H`, time to the apex is `sqrt(2H/g)`. At fraction `a` of this time the water is `H a (2 − a)` metres above the nozzle. Horizontal travel grows with `a`, with a small shared drift. Projecting the arc perpendicular to the ray gives a quadratic along its chord. One tangent correction estimates the closest point after nozzle flutter.
* The shader subtracts flight time from `ViewData.eyeTime.w` to find when the water left the nozzle. The glints and beads use that emission time, so they travel up and out on the widening streams. The projected pixel footprint broadens unresolved strands and reduces their peak coverage.
* A further 22 droplet parcels rise, spread downwind and fall under gravity with a terminal speed of 3.1 m/s. Each lives for two seconds with a smooth fade at both ends. A new seed changes its height and drift on the next emission. Two scales of continuous 3D noise move with each parcel. Fine streaks lean out on the rise and change slope through the crest.
* Foam and two sets of expanding wavelets use the visible hit on `Water` within 0.2 m of lagoon level. A broken rim at about 1.6 m radius surrounds the nozzle. The rings fade out by 7.8 m. Foreshortening makes the ellipse, and the grazing footprint softens small ripples.

Cool ambient light and a Henyey-Greenstein forward lobe (g = 0.62) provide the colour. The airborne veil covers at most 58% of the background and the strands at most 42% of the remainder. Narrow glints add direct sunlight. Night removes direct light and keeps faint cool ambient. Each site's coverage fades from 220 m to zero at 300 m.

## Trigger and cost

`ViewData.pad0` bit 11 (`lagoonSpray::flag`) enables the effect. At upload, static `Water` triangles at y = −0.32 ± 0.03 m must cover each nozzle and eight points 4 m around it. Three dry shore points must remain clear. Registration checks all three transformed corners and skips pitched or rolled objects. `PEARL_LAGOONSPRAY=0` disables registration.

The main camera must be finite and within 329 m of the middle plume in plan. Its frustum must intersect the 29 m bounding sphere. The renderer sets the bit after copying the rear views. With the bit clear, `develop` skips the material read for spray and the entire effect.

When enabled, one ray tests three cylinders with a 5.7 m radius from 0.3 m below the water to 1.6 m above the crest. A tighter bound around the rising fan skips the stream loop for rays through the outer veil. Only nearby samples evaluate the fine breakup. Surface work is confined to lagoon water within 8 m. No new buffers, textures, render passes, geometry or per-frame CPU data are needed.

## Limits

* Sites and shore probes are fixed to the surveyed lagoon. A new fit would require matching changes in `LagoonSpray.metal.h` and `LagoonSpray.hpp`.
* Strand distance and parcel coverage are local approximations. A glancing ray sees one closest approach per rising stream.
* Foam blends with the existing water reflection without changing its normals. Spray does not cast shadows or appear in reflected views, rear mirrors or reflection probes. Temporal history still excludes water pixels.

## Checks

* `bash tests/check-lagoonspray.sh` on Linux checks terrain registration, displaced and synthetic scenes, and the view gate.
* `bash tests/native-lagoonspray.sh` on Mac compiles the production Metal library, registers the real terrain and exercises `lagoonSpray::apply` in one compute dispatch. The original 193 probes cover all three plumes, sky, translucency, occlusion, night, distance, a two-second 60 Hz crown sweep, gaps and moving water.
* Another 1,228 rays isolate one plume. Cross sections at 0.32, 2.6 and 5.7 m check the narrow foot, distinct seams and widening crest. Other rays check midday and forward scattering, a nearby occluder, sea-level water, the vertical view, the 300 m cutoff and a fixed ray under pixel jitter. At 60 Hz the test compares four moving seams with points two frames downstream on a 6.5 m ballistic arc. Correctly timed samples must match better than time-reversed samples. Separate samples bound flicker in the outer spray.
* For visual comparison use `lag2`, `lag9`, `Q_4865`, `gold0` and `dark1` at 1600 × 900, with the same cameras and time for the bare lagoon. `lag7` shows the wavelets from above.
