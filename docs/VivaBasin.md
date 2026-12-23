# Viva Bahriya water garden

The east Pearl Boulevard roundabout alternates eight square pools with eight clipped hedges. The layout follows the Qatar satellite fit in basinPlan26 and the levelled and raw driver frames Q_8928 and Q_8930 to Q_8955. Q_8930 shows the path crossing and clipped corner, Q_8940 the warm stone face and blue mosaic, and Q_8946 to Q_8951 the narrow, broken plume against traffic. The heights and colours are visual estimates. The drifting camera positions at the bend do not move the grid.

## Registration and levels

[The builder](../src/VivaBasin.hpp) requires the measured road way 151530026 and garden 1037325235. The area copy of the road cannot activate the garden. A changed footprint, lane layout or raised deck needs a new survey. There is no fallback placement.

The origin is (723.945, −215.842) in east and south metres. The first grid axis runs 36.44° south of east. Each axis has centres at −11.25, −3.75, 3.75 and 11.25 m. The fitted origin already accounts for the imagery offset.

| Row | Column 0 | Column 1 | Column 2 | Column 3 |
| --- | --- | --- | --- | --- |
| 0 | Pool 0 | Palm 1 | Pool 2 | Palm 3 |
| 1 | Palm 4 | Pool 5 | Palm 6 | Pool 7 |
| 2 | Pool 8 | Palm 9 | Pool 10 | Palm 11 |
| 3 | Palm 12 | Pool 13 | Palm 14 | Pool 15 |

The surveyed roundabout has turf at +0.17 m, flush with the back of the apron. The 0.68 m wide limestone paths reach a maximum radius of 22.55 m. Crossings share one stone each at +0.19 m. The clipped hedge shoulders rise to about +1.10 m. Each has a 1.6 m wide central opening. Landscape owns the date palms.

The 6.78 m square plinth rises to +0.57 m. The 5.12 m blue upstand reaches +0.73 m. A 4.87 m square pool sits 30 mm below its coping. Both distance bands have matching bounds and the same recess. The reflective Paint surface follows the Medina Centrale convention. Its rippled normals, changing depth tint, animated centre and impact rings avoid requesting a sea-level reflection pass for an inland pool.

Each plinth is solid to the car on its four sides. The hedges are open. The palms inside them have their own contact.

## Spray and draw distance

Two shared plume variants use the Medina ballistic flight at 9.81 m/s². Each of eight rising filaments breaks into velocity-aligned beads near the crest. The lower fringe lands slightly downwind. A finer outer spray adds broken strands, foam and flecks. The shader passes the highlights along these paths and moves the drops and foam locally. It does not integrate particles each frame.

The only new [Medina spray](../src/MedinaSpray.metal.h) acceptance region is eight disjoint 0.75 m discs at +0.68 to +2.00 m. Inverse rotation and cell parity exclude every palm. The Boulevard clock, static instance, material, UV, phase and weight checks are unchanged.

| Range from bounding centre | Geometry |
| --- | --- |
| Below 54 m | Fine spray, core, individual mosaic tiles and rippled pool |
| 54 to 68 m | Core and detailed pool |
| 68 to 132 m | Core and simplified pool |
| 132 to 420 m | Simplified pool, hedges and paths |

Hedges and paths remain across all nearer bands. The garden uses the existing Landmarks entry point and needs no additional runtime assets. Seven meshes and 41 instances add 768,144 bytes of vertex and index data. Before frustum culling, the entire garden at uniform detail costs 74,346 triangles at 25 m, 23,466 at 85 m and 7,682 at 150 m.

## Verification

Run `bash tests/check-vivabasin.sh` on Linux with the real map. The focused test compares Landmarks with a missing-road control, checks changes to the surveyed ways, replays the build, samples Roads triangles, tests both pool bands and inspects the packed spray clocks and guard. Set `VIVA_VIEW_DIR` for the two CPU depth views of pool 15 from 13 and 85 m, at 1.635 m eye height, 1.02 radians vertical field of view and 1664 × 936. They isolate the island and grass. Full lighting, textures, shader motion, palm planting and matched-camera assessment belong to the integrated Metal run.

On Linux the crests reached +1.843 and +1.937 m above street level. The furthest marked vertex was 0.7172 m from its measured centre and the last clock delay was 1.9361 s. Pool 15's core and impact covered 75 pixels vertically at 13 m and 11 at 85 m.
