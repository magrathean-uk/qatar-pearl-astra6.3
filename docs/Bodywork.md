# Bodywork (src/Vehicles.cpp, src/VehiclesBody.inl)

Exterior remodel of the fleet at near and medium LOD, Wave 4a, 12 December 2026. Far LOD meshes, wheels, cockpit and all draw paths are unchanged.

## What changed
- LC300 (style 1) and full-size SUV (style 4), kind 1:
  - Square tailgate shoulder: the lower body keeps its top line to the rear face (no pickup-bed step).
  - Greenhouse rear taper cut from 0.10 to 0.035, so the D-pillars stay body-coloured and flush and the glass no longer sits behind a shelf.
  - New tailgate kit (`suvRear`):
    - body-coloured spoiler over the glass and a centre high stop lamp;
    - seven defrost lines, two headrest silhouettes behind the smoke tint and a rear wiper;
    - full-width chrome garnish;
    - horizontal ruby lamp groups with an LED line, three LED cells, reversing lenses and a corner wrap onto each quarter;
    - a sculpted overhang over the plate recess carrying the three-ellipse Toyota mark and raised, spaced LAND CRUISER letters (style 1 only; style 4 gets a plain chrome bar);
    - the handle and camera in its shadow, recess cheeks and a Qatar plate;
    - a body-coloured bumper with a chrome step strip, reflectors, a black valance and a tow cover.
  - New front (`suvFront`):
    - four heavy chrome bars on a dark mesh, narrowing downwards, with a Toyota mark on a dark boss;
    - slim headlamps with three projector cells, an LED underline and an inner LED leg;
    - a wide lower intake with slats, four vertical corner fins, fog lamps, the valance and a skid plate.
  - Running boards with a chrome step strip between the arches.
- All eight styles:
  - Wheel arches: a dark liner ring closes the stepped loft cut, plus a rounded flare (paint, or black cladding on pickup and style 4) and a liner lip. Flares stop at the sill (clear + 0.17 m) so nothing hangs below the body.
  - Qatar plates: white field, maroon band on the viewer's left with QATAR lines, black stroke numerals. The numbers are fictitious and differ per style.
  - Glazing varies with height: dark smoke at the belt, lighter towards the roof.
  - Brake overlay on non-SUV lamps sits 4 mm proud of the lens (no z-fight). Bumper reflectors moved out of the valance.
- Brake input: `Fleet.extra[kBrake+s]` for kind 1 now carries the lamp faces, the corner wraps and the high stop lamp. Draw logic is unchanged (player `setPlayerBraking`, traffic `TrafficCar.braking`).

## Triangles (body / trim / brake / lod)
| style | before | after |
|---|---|---|
| 0 sedan | 5400 / 4320 / 324 / 1096 | 7048 / 5484 / 324 / 1096 |
| 1 lc300 | 6292 / 4848 / 324 / 1200 | 9172 / 9946 / 252 / 1200 |
| 2 van | 5888 / 4332 / 324 / 1192 | 7536 / 5500 / 324 / 1192 |
| 3 compact | 5208 / 4304 / 324 / 1096 | 6856 / 5440 / 324 / 1096 |
| 4 fullsuv | 6176 / 4840 / 324 / 1200 | 9056 / 7906 / 252 / 1200 |
| 5 hatch | 5036 / 4300 / 324 / 1052 | 6684 / 5456 / 324 / 1052 |
| 6 pickup | 5892 / 4888 / 324 / 880 | 7540 / 6028 / 324 / 880 |
| 7 luxury | 5492 / 4376 / 324 / 1140 | 7140 / 5532 / 324 / 1140 |

Fleet total: 195 408 to 241 080 triangles (13.3 MB of vertices). The mesh count (51) and draw batches per car are unchanged. The test budgets still hold: body under 12 000, fleet under 400 000, LOD smaller than body.

## Checks (tests/VehiclesTest.cpp, `testBodywork`)
- The LC300 tailgate carries the chrome mark and letters.
- The brake overlay reaches the high stop lamp and wraps the quarters.
- The tailgate shoulder sits within 7 cm of the belt.
- Every style has maroon-band plates front and rear, at least 6 glass tints and paint flares above the sill.
- Untextured Sign keeps u in [0,1].
- Per-style triangle counts are printed.

Run: `bash tests/check-vehicles.sh` (Linux). `VEH_VIEW_DIR=dir` writes the CPU review renders.

## Caveats
- Glass is opaque in the renderer, so the headrests are lighter Glass patches 2 mm proud of the rear glass, not real interior seen through the tint.
- Badge letters use a 4 x 4 stroke font: square and widely spaced, like the badge, but not the real typeface.
- The corner lamp wrap is a straight bar along the rounded quarter, so it may sit up to 1 cm proud at its middle.
