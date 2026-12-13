# Apartments above the west side of the splash court

The 12 m outlines on Andalucia Way include shops and parking. Only the street wings carry apartments. The [private builder](../src/AndaluciaHomes.hpp) adds four linked roof sections north of the gap and six to the south. The existing tiled aprons, lower façades and ground shops stay in place. Districts omits generic flue pots under the new rooms and immediately in front of their windows.

| Mapped building | Street walls, numbered from zero | Modelled roof heights |
| --- | --- | --- |
| 771591918 | 19 to 29, including the blue cut corner at 21 | 20.63 m over the short ochre run, 21.23 m over the corner, 24.81 m over the cream shoulder and 25.07 m over the recessed stair head |
| 10697762 | 15, chamfer 17 and the return along 19 | 21.96 m above the paired stair, 21.48 m on the chamfer and 20.62 m at the west end |

Each fit requires a single uncovered building with a tiled Medina roof and the correct ID, OSM element type, street, building type, level count and heights. All 56 or 31 corners of the cleaned outline must match within 15 mm, including the inside of the court. Both windings and any starting corner work. A mismatch leaves that building on the ordinary Districts path.

## Fit to the walk

The day walk, rectified wall panels, court point cloud and overhead view give complementary measurements. The upright panels give the order and spacing of openings. The overhead view locates the pool, deck, access gap and the deep notch behind the long return. Hidden rear elevations, exact hip pitches and the divisions between roofs are estimates. The original tiles rise to 13.21 m, so the lower tiers are compressed to keep the glazing above them.

In Q_0516 and Q_0545 the powder blue corner cuts across the view of the distant towers. Its upper wall follows the diagonal from (70, 173.29) to (84.42, 162.35), set back about half a metre. A 0.644 m projecting bay has a stone soffit, paired narrow lights and a pink tiled brow. Small pergolas shelter the doors on either side. Two rows of straight lintels and an arched upper row wrap round the flank. Their sills line up with the neighbouring open loggias and timber shade.

In Q_0570 and Q_0585 the east front steps back about 4.2 to 4.7 m from wall 15. The ochre elevation has six unequal bays. A pale triangular pediment spans the adjacent pair of recessed balconies. The cream chamfer carries a wider red pergola with dark metal guards on three sides. Wall returns stop short of the pool deck and the notch at x 33 to 41 m.

## Geometry and distance

The wall mesh leaves a cut for each aperture. Timber casements sit 0.207 m back and loggia doors sit 1.53 m back. A few recessed doors use the residential blind quadrant of the existing interior atlas. The wings share opening and terrace meshes. The tiled hips meet a closed deck, and only the exposed difference in height gets a party wall.

At 115 m the windows keep their depth, with fewer arch segments and simpler rails. At 332 m flat dark panes fill the same cuts. Balcony slabs, pergola outlines, pediments and the stepped roof profile remain. Each set of distance variants shares a bounding sphere.

| Wing | Near triangles | Middle triangles | Distant triangles |
| --- | ---: | ---: | ---: |
| North | 29,442 | 8,506 | 1,274 |
| South | 33,022 | 8,782 | 1,462 |

These counts include all placements in each band before frustum culling. Together the wings add **1,057,488 mesh bytes and 577 placements** against a control with the same two podiums and the street tag withheld. On the supplied map the complete district uses 106,112,652 mesh bytes and 136,313 placements. The 80 camera views peak at 698,204 triangles and 778 batches.

## Portable checks

Run `bash tests/check-andaluciahomes.sh` and `bash tests/check-districts.sh` on Linux from a staged source tree with the real map. The [focused test](../tests/AndaluciaHomesTest.cpp) exercises the public builder, rejects changed sites and compares the lower street geometry, tiles and flue placements with the control. It checks mesh validity, duplicate faces, shared distance bounds, roof area, 4,381 roof samples, overhangs, stair support, window depth, balcony doors and clear spaces.

The sightline checks cast rays through small regions of the solved Q_0516, Q_0546, Q_0570 and Q_0587 cameras in all three bands. They check for nearby plaster and glazing where the old scene exposed distant towers. They omit trees, lighting and the rest of the scene. The native comparison should use the complete scene, particularly the blue corner in Q_0545 and the pediment and chamfer in Q_0585.
