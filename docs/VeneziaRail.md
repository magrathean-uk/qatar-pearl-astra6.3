# Corso Venezia canal bridge rail and paint

Southbound on Corso Venezia over the canal (way 256498983, bridge) and on under the Nobili link (256498987). The driver faces +z; west is on the right.

## References
Drive 22 rectified stills Q_8430..Q_8506 (Q_8440, 8448, 8454, 8460, 8465, 8470, 8476, 8482), film 21 teatroRun22 Q_1171, crossCal22 and secondTeatro22 comparisons, native BEFORE lowbeam19/secondDrive22 Q_6978.. . No imagery is shipped.

## Rail (`src/VeneziaRail.hpp`, hooked in `Builder::edgeStrip` of `src/Roads.cpp`)
Only bridge rows of 256498983 (both footways; the east side matches what the footage shows behind the parked cars). Not `kCorsoBridge` 772666942, which keeps its diamond lattice.

| Part | Model |
| --- | --- |
| Plinth (existing parapet wall, lowered) | 0.40 m above the footway, 0.32 m thick, cream |
| Coping cap | 0.06 m, 0.03 m overhang each side, cream |
| Piers | ivory, 0.40 m square shaft on a 0.50 m footing, moulded band, 0.52 m cap, top 1.18 m |
| Pier pitch | even per side, 2.93..2.97 m (16 piers a side, deck rows z -700.2..-650.4) |
| Iron bays | black rails at 0.50 and 0.95 m, 45 degree diamond lattice at 0.20 m |

Piers and bays are two shared meshes (20,736 bytes) with 32 and 30 instances; bays are rolled to the chord (pitch) and stretched along it (scale.z = length / 2.6 m). Detail band only: piers to 600 m, bays to 320 m; the far LOD deck keeps its existing parapet. The barrier faces keep the original 0.92 m parapet inner, outer and end faces (plinth face plus a face above it), so contact is unchanged. Lamps are Landscape's and are not moved; the footway and plinth they stand beside are unchanged in plan.

## Paint (`Builder::paintVenezia`)
On 256498983 and 256498987 between z -700.2 and -636.6 (3.7 m past the link's south fascia at -640.34) the generic dashed centre line, studs and lane dashes are replaced by two solid 0.10 m centre lines 0.18 m apart (centre to centre) and solid 0.12 m edge lines 0.30 m in from each kerb. The east (parking) edge line breaks at the two service openings, z -699.4..-694.2 and -652.4..-647.6. Outside the stretch the generic lines resume (dashed south of -636.6). Paint is draped by `roadpaint::drape` like all other marks.

## Checks
`bash tests/check-veneziarail.sh` (Linux) builds the real map and a control with both way ids renamed. 13 December 2026 on hostman: net geometry -22,560 bytes (roads 97.297 MB against 97.318 MB control; cap 98 MiB); kit normals unit and windings valid; pier top 1.18, rail 0.95, coping 0.46; 16+16 piers on the span, bay ends 4 mm from the pier faces and 15 mm in height; no detail-band stucco above the plinth on the span; 54 of 54 control parapet barrier tops kept; double centre 113/114 samples, gap clear, west edge 113, east edge 101/101, east breaks 9/9; dashed centre beyond the link, no double line in the control, `kCorsoBridge` lattice unchanged, paint north of the span unchanged. `check-roads`, `check-roadpaint` and `check-nobililink` pass.

### Road faces
`tests/RoadFacesTest.cpp` requires every exported barrier's top edge on a rendered detail triangle. After 5093e50 exactly 60 faces failed that (hostman, 13 December 2026): the faces 0.52 m above the plinth (28 inner, 28 outer, 4 ends), each with a rendered low edge and nothing rendered at 0.92 m. They are accepted only when the face is exactly `kOrigWallH - kPlinthH` tall, its low edge is the top of an exported plinth face and a rendered edge, and an instanced bay or pier (full yaw, pitch, roll and scale) reaches the iron top (`kRailHi`) or pier top (`kPierH`) over the wall at every station 0.4 m or less apart. A copy moved 0.37 m along the wall or 25 m away, an ordinary 0.92 m parapet raised by 0.52 m, and a bay removed, turned 90 degrees or shrunk to 30 % are all rejected in the same run; all other faces stay strict. This is a product property, not a test gap: contact stops the car at 0.92 m where the visible barrier is iron and piers up to 0.95..1.18 m, so the invisible part sits inside the rail.

## Caveats
- The carriageway stays the mapped 6.2 m, so there is no room for a painted parking lane: the east edge line is at the kerb offset, not at the real parking edge.
- The 024/983 joint pad (z -700.7..-694.9) carries no line paint, as before; the double line starts south of it.
- A 2..5 cm break in all three lines at z -650.5, where the deck ends (draped across the step).
- Service opening positions are interpreted from Q_8440 and Q_8465, not surveyed.
