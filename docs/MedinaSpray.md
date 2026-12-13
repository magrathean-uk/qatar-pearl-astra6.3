# Medina Centrale spray

The three [northern pools](MedinaFountains.md) and both [southern galleries](MedinaGalleries.md) share one vertex animation. This supersedes the static stream description in the gallery construction notes. The pool surfaces, gallery `Water` impact domes, pump heads, masks and stonework keep their existing rendering.

## Flight and impact

The 104 northern flights store elapsed seconds at each five-sided ring and its cap. Each separate drop samples the centre of its gap. The 30 gallery pipes have ten stations each. Their horizontal coordinate advances uniformly, so rounding back to the generating station gives the same time for the whole ring, including the end fans. For a gallery drop height `h`, the duration is `sqrt(2h / 9.81)`. The extra 5 mm of descent comes from the initial slope. The stepped wall runs at an estimated 2.1 m/s.

Two smooth waves travel with the water. Each uses scene time minus elapsed flight time. A glint crossing the crest therefore accelerates with the falling water and arrives at the modelled impact. The instance origin and bearing separate repeated spouts. Both waves complete whole cycles in 16 seconds. Pausing, replaying or changing camera leaves the phase at a given time intact.

The tube swells slightly as a glint passes. Both end rings stay fixed and the interior moves by less than 11 mm. Existing gaps and drops move locally on the falling half. The glints travel the full path. A drop moves as one piece so the separate normals at its poles cannot open a seam. At impact the foam tips settle by up to 48% of their original height. The skirts stay seated and the small thrown beads return to the pool. Light runs out across the broken rims with a slight directional bias. The rims and wall stay in place. Small changes to the normals pick up the existing lighting and reflections.

## Private encoding

[`MedinaSpray.metal.h`](../src/MedinaSpray.metal.h) contains the C++ encoder and Metal decoder. Only static `Paint` vertices within the five site bounds qualify. Both UVs are checked before any wave calculations. The coordinates are read from the original vertex before interpolation.

* `U = 3296 + seconds`, with a maximum delay of 1.5 seconds. Binary32 rounds to the nearest 1/4096 second.
* `V = −(3300 + 32 × family + source % 32 + 0.5 × weight)`. The unused second half of each slot is rejected.

| Family | Elapsed seconds | Weight |
| --- | --- | --- |
| 0 Jet, 1 Drop | Flight duration × normalised station | Normalised station |
| 2 Sheet | Distance below crest / 2.1 | 0 |
| 3 Foam, 4 Fleck | Arrival plus radial delay | Vertical travel in metres |
| 5 Ripple | Arrival plus radial and directional delay | 0 |

The main, recess and rear views share `scenePixel`. The sun, overhead and waterfront reflection vertices use the same local deformation before their own transforms. The only clock is `ViewData.eyeTime.w`. There are no extra bindings, draws, vertices or CPU frame updates. The existing distance cuts still apply.

## Focused checks

On Linux run `bash tests/check-medinafountains.sh` and `bash tests/check-medinagalleries.sh`. The existing scene checks now also recover the flight clocks, verify phase and landing order, and reject misplaced tags.

On Mac run `bash tests/native-medinaspray.sh`. It compiles and links the production Metal library, then dispatches a small probe through `scenePixel` on the GPU. It checks propagation by advancing both the sample station and the clock by 1/16 second. It also checks pinned ends, all five sites, fixed rims, moving flecks, changing reflections, phase continuity across the clock wrap and unchanged control vertices. It does not launch the app.

For integration compare the gallery masks and impacts in views m4 and m9, the island jets in m14 and the paired runnel strikes in m15. Use a fixed camera and advance scene time in small steps. Film Q_0312 and Q_0317 show the beaded runnel, Q_0007 and Q_0323 show the stepped wall, and Q_0334 and Q_0338 show the island.
