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

## LC300 silhouette, Wave 5c (12 December 2026)
Compared side by side with the Toyota references (survey/toyota/landcruiser-04, -05, -11, -12) in the CPU preview at matching angles.
- Proportions (spec style 1, axles, wheels, kDims and L/W/H unchanged): belt 1.20 to 1.31 m, hood leading edge 0.93 to about 1.10 m, cowl 0.345 to 0.318 L, header 0.470 to 0.478 L, B pillar 0.556 L, C pillar 0.742 L, rear glass 0.935 to 0.988 L. The nose is now tall and blunt rather than a long low bonnet with a raked screen.
- Plan view (kind 1): nose half width 0.80 to 0.90 of the body, so the front corners are rounded but square-shouldered like the real car and the lamps no longer stand proud of the wings.
- New greenhouse for kind 1 (`src/VehiclesLC.inl`, `lcGreenhouse`) replaces the generic loft:
  - narrow shoulder roll, chrome belt moulding at the glass base (black on style 4), a black seal stepped 14 mm inboard so the glass reads inset rather than flush;
  - side glass with 0.115 m tumblehome and a slight outward bow, black upper sash, rounded roof edge and a crowned roof;
  - gloss-black B and C pillars and mirror sail, body-colour D-pillar whose front edge tapers forward towards the roof with a rounded top corner (a paint wedge over the quarter glass plus a black seal edge);
  - black frit round the screen and backlight, sunroof on style 1, footed satin roof rails on both SUVs;
  - B and C pillar seal edges proud of the glass.
- Rear: the bright defrost slats are gone. The garnish sits at the glass base. The lamp groups hang from it: tall at the outer corner, tapering inboard, with corner LED cells high and outboard, a dark lower strip with small red cells, and the reversing lens low and inboard. The corner wrap stays inside the quarter.
- Front: wider grille (0.60 of the half width) reaching the hood edge, slim flush headlamps with a short wrap onto the wing, and a body-colour lower lip with a dark slot instead of the black valance block.
- Style 1 only: chrome mirror caps, VXR lower door moulding, and doors that start at the A pillar base.

Triangles (body / trim / brake / lod): lc300 9404 / 15228 / 252 / 1884, fullsuv 9676 / 12464 / 252 / 1976. Other styles are unchanged. Body stays under 12 000.

Checks (`testCruiser`):
- hood leading edge above 1.08 m and a broad nose;
- chrome belt moulding and a gloss-black B pillar;
- the D-pillar tapers at least 8 cm towards the roof;
- every style's tyre stays within 6 mm of the road at 16 spin angles. This one is a guard: the wheel mesh is round and centred, so the floating seen in captures does not come from the wheel or its axes. With axle height = wr, it comes from the pose height or the shadow.

Caveats:
- The D-pillar taper is an overlay 2 mm proud of the quarter glass, not a cut in the loft.
- The shoulder still shows faint diagonal shading in the CPU preview where the greenhouse wall meets the lower body roll.
- Style 4 shares the new greenhouse, without chrome or sunroof.
