# Sevilla Street slip gore and splitter

Private Roads detail in `src/SevillaIsland.hpp`, hooked from `Builder` in `src/Roads.cpp` (fit after the cover grid is
complete, an edge-row hook beside the other private edge hooks, a corner test in `emitJunctions`, emit after the
junction patches). Evidence: Drive 23 Q_8680..Q_8702 (Q_8688: one compact raised pink paver triangle, flush asphalt
merging on both sides, yellow chevrons at the near and distal joins); native E pilot shots `avCurb30`.

## Defect
Exit slip 251387775 leaves the eastbound Pearl Boulevard 151530856 at A (199.44, -115.01), entry slip 251387776
rejoins it at C (268.82, -108.12), both meet Sevilla Street at B (227.52, -92.02). The generic build filled the 22 m
gore between the boulevard's right edge and the slips with three overlapping kerbed footways (boulevard right walk,
both slip left walks, the corner at B) plus kerb ends of the trimmed slips. The entry slip's last segment lies 2.1 m
inside the eastbound lane at x 247, and its kerb end stood there: the E pilot body met raised kerb 689 times between
t 19 and t 21.5. The two walks also overlapped coplanar (80 z-fighting samples) with holes between them.

## Geometry
- Identity (fail closed): ways 151530856 (Pearl Boulevard), 251387775 and 251387776 (Sevilla Street, by `name:en` or
  `name`), the boulevard passing A and C and the slips running A-B and B-C, all within 5 cm; one boulevard chain A-C
  and separate slip chains. The measured gore must be 20-45 m long and 2.2-8 m wide, the island at least 6 m long and
  0.5 m clear of the carriageway cover. Any miss adds the note `sevilla island anchors changed: <why>` and leaves
  the generic road untouched.
- Late check: the slip side kerb face must also be 0.5 m from the rendered asphalt. That is only known after the
  generic kerbs in the zone have gone, so a miss leaves the gore unfilled and adds the note `sevilla island: rendered
  asphalt within <n> m of the kerb`. The build note gives the least distance on the shipped map, about 0.6 m.
- Gore: measured every 0.25 m of boulevard station from the edge to the first other carriageway in the cover grid
  (x 217.4..239.3, 22.0 m, widest 3.74 m). Suppression zone: the gore grown 0.35 m outwards, 9 m along each taper and
  1.6 m into the lane, where the trimmed slip edges and their kerb ends sit. Kerbs and walks of chain edge rows in the
  zone go; the three junction corners facing the gore (boulevard A-C with exit at A, exit with entry at B, entry with
  boulevard at C) lose corner kerbs, walks and gore patches.
- Fill: the rendered asphalt already in the detail sink is measured again; one flush asphalt sheet 4 mm under the
  surrounding decks covers the gore, from 0.8 m inside the boulevard edge (the removed kerb's gutter band and the
  short lane rows at the 225.17 bend) to 6 cm under the slip asphalt, in the detail and far LODs.
- Island: one closed ring 0.80 m off the boulevard edge and 0.60 m off the slip and mouth asphalt, bevelled noses
  (0.2 m chamfers) where the kerbed width falls to 0.90 m: 19.6 m2. Kerb: sunk foot (-3 cm), battered face, rounded
  arris, 0.22 m flat top at 12 cm; pink pavers at 11.6 cm, tucked 2 cm under the kerb top. Detail LOD only, like every
  other kerb (detail far distance about 1.2 km).
- Paint: solid white boulevard edge (0.15 m) along the gore; yellow chevrons (0.2 m bars) in both tapers where the
  gore is at least 0.7 m wide. Draped by the existing paint pass.
- No barrier faces (kerbs were never barriers); no change to axes, lanes, Motion, the map, traffic or marks outside
  the gore.

## Checks
`tests/check-sevillaisland.sh` (Linux via hostman; `SEVILLAISLAND_PPM=<file>` writes a top-down view,
`SEVILLAISLAND_PROBE=1` prints the surfaces across the boulevard edge). It samples the built meshes:
island identity (only the new kerb and pavers raised in the gore), 0.45 m clearance of every raised vertex from the
carriageway in 16 directions, the boulevard edge band 2.9..3.6 m (x 208..248) holeless, a 10 cm gore grid (flush
asphalt or paint, one island piece, no holes, no coplanar overlaps), the E pilot t 17..24 with a 4.99 x 1.98 m body
grown 0.25 m against raised geometry in both LODs, both slips driven with the body grown 0.3 m against the island in
both LODs, gore paint present, and a shifted-map fallback (note present, generic walk back, barrier count unchanged).
`tests/check-roadguards.sh` lays asphalt at set distances from the kerb face and requires the late check to refuse
anything inside the margin.

| check | before | after |
|---|---|---|
| E pilot raised contacts (detail / far) | 689 / 0 | 0 / 0 |
| exit / entry slip island contacts | 115 / 101 | 0 / 0 |
| gore holes / coplanar overlaps | 138 / 80 | 0 / 0 |
| raised pieces in the gore | 3 | 1 (19.4 m2) |

## Compromises
- The island follows the map and the generic slip widths; the real island may sit a little further east (Q_8690)
  but no survey of its corners exists.
- The kerb is detail LOD only, as elsewhere. Shots in the native app were not taken in this job.
