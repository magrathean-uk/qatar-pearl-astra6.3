# Floresta fountain (FashtBasin)

Drive 23 ends at the Floresta roundabout at the end of Pearl Boulevard. OSM pool 1035280668 (natural=water, water=pool) sits in roundabout 151530851 (closed, 42 nodes, 3 lanes, 10.2 m). The stone, water and spray of that fountain are built in [FashtBasin.hpp](../src/FashtBasin.hpp). Plants, including the clipped hedge in each drum, belong to the planting layer.

## Sources

- Drive 23 stills Q_9208, Q_9219, Q_9224 and Q_9231 (isolaBend32 photogrammetry frames) for look and proportions.
- Qatar GIS aerial fasht32.jpg: pale outer water ring, dark terrace ring, pale central disc, four drums on the diagonals.
- The 300-camera point cloud plan and side view basin33.jpg: palm crowns over the drums at about 10.4 m radius, rings at 8.3, 10, 12.4, 15, 17 and 18 m.

## Registration

Terrain records the pool's ring index during its existing water pass and replaces only that generic flat pool. Before that, `fashtbasin::Site` requires:

- exactly one way 1035280668 and exactly one `pearl=road` way 151530851 (the map also has a 34-node `pearl=area` copy of the ring, which is ignored)
- the exact tag sets of both ways, closed rings, 19 and 42 nodes
- FNV-1a traces of the ordered centimetre coordinates (pool 0x36d93b1e, ring 0x2ec852cf), so any moved, reversed, rotated or dropped node fails
- every pool node within 0.3 m of the authored 16.75 m circle, and at least 1 m between the planter corners and the inner kerb (3.87 m on the real map)

If any check fails, Terrain notes the reason in `TerrainStats::notes` and keeps its generic pool. Recording the same way twice also fails closed.

## Dimensions (world metres, centre x 1205.45, z 45.30, north is -z)

| Part | Size |
|---|---|
| Island grass (Roads) | y 0.20. Every wall runs down to 0.12 and no surface lies within 3 cm of it |
| Outer water | r 12.1 to 16.86, surface 0.48, dark tiled floor 0.26 |
| Lip | r 16.86 to 17.24, rounded pale stone crown 0.54 in stone panels, tiled granite faces |
| Terraces | four dark warm grey-brown steps from r 12.1 to 8.3, tops 0.678, 0.875, 1.073 and 1.27, tiled granite risers |
| Central pool | r < 8.3, mineral blue water 1.23, floor 1.02 |
| Drums | four, r 2.65 at (±7.35, ±7.35), polished light grey tiled wall, stone rim 0.2 m wide at 1.92, soil pocket at 1.86 for the palm and the hedge (r 2.15, 0.55 high, planting layer) |
| Planters | four square stepped plinths at r 17.05 to the N, E, S and W, 2.9 m lower step to 0.62, 2.36 m upper step to 0.85, soil pocket at 0.81 |
| Ring jets | 20 at r 15.3, offset 9 degrees from the compass points, about 1.05 m high, at least 0.5 m clear of drums, planters and the lip |
| Central cluster | one 0.82 m jet and six 0.5 m jets at r 0.72 |

## Spray

The columns use the MedinaSpray encoding and time model (Jet, Drop, Foam, Fleck and Ripple), shifted onto the Boulevard clock lane as ClockBasin does. Every spray time is within 2.25 s and each jet's elapsed time is proportional to its flight progress. A vertical column cannot carry a single filament over its apex, so each column rises to just short of the crest, breaks into aerated lengths, and falls back as short separate lengths and drops. A boil of foam cones, beads and broken ripple arcs sits at the foot. Colours stay below 0.95 so no stream reads as solid white.

`MedinaSpray.metal.h` only animates the sites it lists. `medinaSpray::floresta` lists this one: the jet ring at r 15.3 within 0.6 m, y 0.43 to 1.756, and the central disc of r 1.3, y 1.18 to 2.38. **Caveat:** it repeats the bounds of `fashtbasin::admits(x, y, z)` as plain numbers, so a change to the jets or the water levels must be made in both. Every spray vertex passes `admits`.

## Meshes and LOD

There are 15 meshes and 58 instances. The stone and water near meshes use 128 segments to 220 m and the far meshes 40 segments from 220 to 1500 m. Water has its own meshes. The drums are one mesh per LOD with four instances each (near to 260 m, far to 1200 m). The planter is one mesh with four instances, to 900 m. The ring jets use three near and three far templates for 20 instances each (near to 140 m, far to 380 m). The cluster has one near and one far mesh. In total there are 15,408 vertices, 12,428 triangles and 0.848 MiB. Terrain grows by 0.833 MiB, from 53.41 to 54.24 MiB against the 55 MiB budget.

## TerrainField

`Ground::Pool` is unchanged over the mapped ring. Inside the 16.86 m water circle, `height()` returns the rendered top: 0.48 on the outer water, the step top on a terrace, 1.23 in the central pool and the drum rim or soil on a drum.

## Checks

`tests/check-fashtbasin.sh` runs on Linux. It checks the registration against 16 adversarial maps and the record-once rule. It also checks:

- the budget, bounds, finite and unit normals, and the materials used
- that every vertex normal is within 0.30 of its face (worst 0.433)
- that no flat surface lies at grass height
- that the water edges meet the stone faces on shared chords
- the spray lane, keys, weights, admission and colour, and the clock coherence of each jet
- jet heights and clearances
- the LOD bands, instancing and the field samples

Once `src/Terrain.cpp` carries the hook, the check also builds the whole terrain. It confirms that no generic pool water remains in the ring, that there is exactly one near and one far basin water mesh, that the field keeps the Pool kind, and that a perturbed pool falls back to the generic pool with a note.
