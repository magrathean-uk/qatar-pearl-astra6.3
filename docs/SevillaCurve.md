# Sevilla Street crescent (OSM 489619959)

Private Districts shape in `src/SevillaCurve.hpp`, hooked from `populate` beside the other single-footprint
replacements. It swaps the generic glazed block for the curved ochre office block on Sevilla Street (Ministry of
Interior traffic directorate) that the driver passes on the right on the eastbound Pearl Boulevard exit from the
Street 181 signal crossing, with the salmon loggia wing where the crescent turns round its west end.

## Evidence
- Photogrammetric face: building 12 on `scene181map26`; `CrescentUV27.csv/.jpg` (north up, relative to 291,-57);
  `coolStats27.txt` ridges for the west end and round wall.
- Best-fit face: 60.608 m arc about (267.72, -15.95), 485 points within 65 cm. It runs 5-7 m inside the mapped north
  edge (mapped corners 25-28 sit at r 66.8-68.1 m), so the map footprint is kept and the face is not moved onto it.
- Unrolled elevations `Corner27/Curve-8673..8693` (20 px/m): blank ground course with a few doors; grouped triplet
  windows on two floors (sills 6.45 and 10.5 m, 1.24 x 2.2 m, triplet centres 2.2 m, group pitch about 9.3 m);
  string course at 6.0 m, slim panel band at 10.4 m, parapet cornice at 14.3 m, clay tiled roof above.
- Frames Q_8676 and Q_8688 (and adjacent) for the salmon wing: 11.4 m eave, open round-arched loggia on the west,
  arched windows above a cream belt, clay hip.

## Geometry
- Footprint: exact 30-corner ring, any first corner or winding. Any moved corner, missing corner, id or tag change
  (building, office, levels, heights) falls back to the generic shell.
- Curved front: mapped north corners 17-22, 23-24 (forward pavilion) and 25-28 swept in bearing and radius about
  the surveyed crescent centre, then drawn in by the segment's largest bulge past the mapped chords (0.3-0.9 m), so
  every wall face is on the plot. Straight radial steps join the pavilion. Cornice and eaves project at most
  0.62 m past the map line.
- Ochre front: recessed window reveals (0.26 m) and door reveals (0.34 m) cut into the curved wall; instanced
  casements (frame, mullion, transom, sill, cast hood) with a near/far pair from `storeVariants`; three panelled
  doors in stone surrounds; plinth, string course, panel band, moulded cornice with angled soffit; six lapped clay
  courses to a 16.0 m ridge with a ridge roll; back slope onto the mapped 12 m deck; gables at free ends.
- Salmon wing (11.6 m of the north edge, chamfer, west face, 5.8 m of the inner edge): true round arches with
  intrados soffits (Geo::arcade) on both floors, open loggia on the west (back wall, ceiling, paving, returns),
  glazed arches on the north, cream archivolts, keystones, imposts, belt and eaves cornices, mitred clay hip
  to 13.45 m.
- Hidden inner and east sides: plain walls to the mapped 12 m and a flat deck. No flat photo textures.

## Cost (single footprint, measured by the test)
Generic shell 1,215,264 B / 348 placements; crescent about 1.0 MB / 137 placements (net about -0.2 MB, -211).
Whole Districts with the hook: about 108.8 MB and 138,225 placements against 110 MB / 140,000.

## Distance bands
Shell 16000 m, trim 640 m, casements 0-215 m near and 215-1150 m far (shared culling box), doors 420 m.

## Checks
`tests/check-sevillacurve.sh` (Linux via hostman): registration and fallbacks, determinism, net cost, mesh
validity, footprint and height bounds of every emitted vertex, window and door placements, an unrolled silhouette in
2 degree bins over the whole north front (`SEVILLACURVE_CAPTURE=<dir>` writes `silhouette.csv`), LOD culling
boxes, and the whole-map Districts budget.
