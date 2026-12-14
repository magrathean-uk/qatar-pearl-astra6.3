# Giardino bend

The ornate curved ivory block on the left just before the last Pearl Boulevard roundabout, way 1430847224 (`src/GiardinoBend.hpp`). It replaces the generic 35 m box on this one plot only.

## Sources

Approved scene still Q_9150 against parkDev30/firstFasht32 Q_9150, frames Q_9144, Q_9150, Q_9154 and Q_9160 of the isolaBend32 photogrammetry run, and the rectified elevations `elev32-1430847224-0.jpg` (curve), `-11.jpg` and `-9.jpg` (wing). Heights are read at the left scale of each elevation. No photographs or textures are used in the build.

## Footprint and walls

The map ring is kept exactly, twelve corners in map order (already counter-clockwise from above). Wall k runs from corner k to k+1.

| Walls | Part | Heights |
|---|---|---|
| 0 to 4 | Curved corner, five facets | stringers 4.65, 11.9, 19.15; balcony cap 23.6; parapet coping 27.8 |
| 5 to 8 | Long east back, north end, north-west return | as the curve, plain parapet |
| 9, 11 | Wing faces | gold pilaster to 30.2, double-height arches at the base, single arches 19.15 to 23.6, dark top to 28.5 |
| 10 | Short north face of the wing step | French stacks, dark top to 28.5 |

Storeys: ground 0.16 to 4.65, five upper floors at 3.625 m to 22.775, a frieze to the 23.6 m balcony cap, the attic to the 26.9 m roof deck, and the parapet balustrade to 27.8 m. The derived `pearl:height` is 30.2, the top of the pilaster caps. The source `height=35` is kept.

## Parts

Shared two-band templates, two metres wide, stretched to each cut and keyed by part and row count: paired French windows behind a shallow two-step Juliet slab and a dark grille under a moulded hood; tall rusticated ground lights; attic French pairs behind a turned balustrade standing on the cap; parapet balustrade in front of a shadowed panel; double-height and single arches with archivolt, keystone, imposts, soffit and glass fan; the dark wing top with two colonnettes. Every insert fills its whole cut in both bands, so there is no plaster behind glass. Reveals run 0.3 to 0.45 m deep with the head in the darkest shade.

The shell (walls between cuts, plinth, mitred stringers, the two-step cap, copings, pilasters, arch piers, curve chamfers and the roof deck) is one mesh shared by both bands. The facet joints on the curve carry pale chamfered strips 0.16 m proud to soften the polygon; the cap and copings are mitred round every corner. Projections are mouldings only, at most 0.8 m at the sharpest mitre; nothing moves into the street.

## Interpretation

The upper crown and the back walls are partly hidden by palms and the adjoining blocks. Interpreted: the east back and north end repeat the curve's French stacks without the balustrade; the wing top is read as a dark recessed loggia band; the gold pilaster is two recessed gold fields between three amber piers with bands at the stringers; it caps at 30.2 m on wall 11 at the curve and on wall 9 at the north-west return. One flat roof deck at 26.9 m; no roof plant is modelled.

## Integration and checks

`hook.patch` in the job output adds the include, one `giardinobend::Kit` beside the pair kit and one build line after `giardinoPair.build` in `src/Districts.cpp`, a guarded height in `tools/survey.py`, and the one derived height in `assets/pearl.map`. The fit needs the single ring, all twelve corners in order from any start, and exactly the six source tags with `pearl:height=30.2`; anything else stays on the generic path.

On the 108,638,076 byte and 137,382 instance baseline, Districts is 108,930,540 bytes and 137,575 instances: +292,464 bytes and +193 objects. The isolated block is 365,304 bytes, 331 objects, 43,182 near and 8,074 far triangles.

Run `bash tests/check-giardinobend.sh` on Linux: trigger and fallbacks (tags, id, order, winding, start corner, moved, extra or missing point, split site), footprint corners, plinth and crown, deck coverage, projection, glazing on all twelve walls, seven storeys on the curve, LOD seams and identical bounds, mesh validity, duplicate faces, square views of all twelve walls in both bands for holes and covered panes, and the Districts budget. `--views` writes the elevations as PPMs. `--map-guard previous.map` confirms only the one derived height changed. `--survey pearl-wide.osm.pbf previous.map` rebuilds the map on the survey host. Regenerate the map-dependent horizon and lighting bakes with the integrated change.
