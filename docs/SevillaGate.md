# Sevilla Street gate and UDC slab

Private StreetLife detail in `src/SevillaGate.hpp`, hooked from `buildStats` into the existing `furniture` Chunker
(no new mesh pass, material, prop, collider or moving part). Evidence: Drive 23 Q_8666 .. Q_8682 (`gateGrid28.jpg`,
`exitGrid28.jpg`), `eastM28.txt` fixes, `eastT28.txt` / `eastTerrain28.npz` probes and `eastPlot28.png`.

## Map identity (negative guard)
Built only when all of these hold, else nothing is built and the note "sevilla gate anchors changed" is added:
Sevilla Street mouth way 489611783 (pearl=road, name:en Sevilla Street, nodes (230.45,-74.44) (228.41,-83.57)
(227.52,-92.02) within 5 cm); Pearl Boulevard 151530856 with the segment (187.51,-117.07)-(199.44,-115.01);
building 489619959 (closed, pearl=building, addr:street Sevilla Street).

## Sites (world metres; measured by tests/SevillaGateTest.cpp)
| piece | x | z | ground y | yaw | to asphalt | nearest |
|---|---|---|---|---|---|---|
| west pier | 218.10 | -85.95 | -0.105 (Land) | -0.105 | 6.95 m | footway 771845170 edge 1.39 m, lamp 4.97 m |
| east pier | 235.51 | -87.79 | -0.055 (Grass) | -0.105 | 4.45 m | lamp 3.00 m, footway 3.27 m |
| UDC slab | 191.67 | -106.20 | -0.105 (Land) | -1.400 | 6.65 m | trunk 2.44 m, footway edge 2.15 m, sign 14.2 m |

- Piers are placed off the mapped mouth centre at z -87 (228.05, -87.00), along its perpendicular, plaques facing out
  of the mouth towards the boulevard. The raw optical fixes (228.24,-86.05 in the road; 214.74,-87.12) are not used.
- The recovered 13.5 m spacing does not fit the map: the implicit Sevilla Street pavement reaches 6.6 m east of
  centre and the mapped 2 m footway 771845170 runs 7.6 m west of centre, so a pier at 6.75 m sits on the walk (west)
  or the pavement (east). East pier at 7.5 m (on the grass verge, 0.3 m behind the pavement footprint); west pier at
  10.0 m (behind the footway). Span 17.5 m. If the lead prefers the measured span, the footway must move first.
- UDC slab at the planned s 1681.5 point, on paving to the eastbound driver's right, face turned back along the
  boulevard segment (exactly facing approaching drivers).
- Ground heights are the registered game surface (TerrainField within 2 cm); every base sinks 8 cm below it.

## Geometry
- Pier (703 vertices, 500 triangles): 1.24 m plinth, step, 0.95 m cream shaft to 3.02 m, cream frame with dark
  metal inset plaque and small brass boss on the boulevard face, three-layer cap (1.06 / 1.20 / 1.00 m), lathed
  pineapple finial with six shell ribs, tip 4.10 m above ground.
- UDC slab (860 vertices, 430 triangles): 1.10 x 0.22 m wine red board, curved top rising from 2.72 m to 3.00 m at
  the viewer's right, 10 cm pale crown band and top edge, UDC in 35 mm proud strokes, three stacked chevrons
  pointing to the viewer's right, pale lattice foot (posts, rails, crossed laths) under the board. Arabic and
  English row text is illegible in the footage and omitted.
- Proud parts are rooted inside their face (no coplanar surfaces); Stucco, Metal and Paint only.
- Cost 125,928 B (123.0 KiB) static geometry, measured as the scene difference with the guard map.

## Checks
`tests/check-sevillagate.sh` (Linux via hostman; `--related` also runs check-streetlife.sh): anchors, footprints off
carriageway, kerb, pavement, buildings and water (grown 0.3 m), distance to asphalt, registered ground, footpath,
landscape solids (trees, palms, lamps, benches), parked cars from Motion, StreetLife props, planned road signs,
walkers over 900 s, mesh validity and extents, tip heights, facing, cost under 150 KiB, determinism and five negative
guards (mouth node moved, mouth renamed, building retagged, building removed, boulevard node moved).
`SEVILLAGATE_PROBE=1` prints the road footprint east of the mouth.
