# Street 201 paint to the first zebra

Qanat, Street 201 (way 256499053) northbound from the default seat past the two east service drives (771916793, 771916794) to the zigzags of the first zebra (footway 771916803). `src/Street201Paint.hpp` is a portable plan; `Roads.cpp` emits its ribbons just before the drape, drops the generic centre dashes inside its window and the generic give-way rows across the two drives. Everything else (zigzags, zebra, kerbs, gutters, grates, covers, turf, geometry, collision) is unchanged.

## Frame

Stations s are metres north along the way from the first drive's node (way node 5, -386.32, -761.07); u is metres east, the travel right going north. Second drive node 12.46 m, zebra node 33.07 m, zigzag zone 22.57 to 30.07 m, zebra bars 31.44 to 34.90 m. Carriageway half width 3.1 m with a 0.3 m concrete gutter at |u| 2.80 to 3.10.

## Reference

Film 01, Q_0864 to Q_0886, mainly Q_0871, Q_0876 and Q_0882, plus the spray27 crops of the drive mouths:

- a regular rhythm of short centre dashes from the start of the street to the zigzags, including across both drive mouths;
- on the right, a line of short broken white blocks on the street side of both mouths, heavily worn, then a continuous edge towards the beacon;
- no give-way rows painted across the drives themselves.

Projecting the Q_0871 centre dashes with the calibrated drive-01 eye height (1.46 m) gives a dash plus gap of roughly 5 to 6.5 m. The horizon line is uncertain, so the generic residential 1.5 m dash and 5 m gap is kept.

## Before (Linux probe of the shipped build)

- Centre paint between -8 m and the zigzag at 22.47 m: one generic dash at -8.00 to -6.50 m and a 0.47 m fragment at 5.49 to 5.96 m. 28 m of bare centre in front of the default seat.
- Generic two-row give-way blocks inside the drives: first drive u 5.56 to 6.40, s -0.05 to 2.25; second drive u 5.84 to 6.76, s 12.01 to 14.61.
- Nothing along the east edge except the gutter.

## Now

| Mark | Stations (m) | Offset u (m) | Size |
| --- | --- | --- | --- |
| Centre dashes | -1.5 to 0, 5 to 6.5, 11.5 to 13, 18 to 19.5 | 0 | 0.12 m wide, continuing the generic dash at -8 to -6.5 |
| Mouth blocks | 21 blocks from -4.6 to 15.9 | 2.545 to 2.695 | 0.5 m long on a 1.0 m pitch |
| Solid right edge | 17.2 to 22.1 | 2.56 to 2.68 | 0.12 m wide |

- The longest bare centre stretch before the zigzag is 5.0 m, one gap.
- Clearances: 0.105 m from the gutter to the blocks and 0.12 m to the solid edge. The edge ends 0.37 m before the kerb-side zigzag starts and 11 m before the zebra bars. The west grate (s 20.98 to 21.88 m) and the west crossing at the first junction are clear.
- All marks are ribbons with U 0 to 1 across, like `lineAlong`, so the existing mark wear treats them as narrow, worn lines. There are no shader changes.
- At the 2.5 degree bend on the second drive node, the centre dash uses a mitred row. A 0.5 m block stays as one quad, so it is offset by less than 1 cm.

## Guards and fallback

`Plan` needs Street 201 with 13 nodes, residential, two-way, one lane each way and a 3.1 m half width. Nodes 5, 4 and 3 must be within 5 cm of the survey. Both drives must be 3-node `service=driveway` roads, 2.9 m half width, starting exactly on nodes 5 and 4 and ending within 5 cm of the survey. If any guard fails, the generic paint is used, including the give-way rows.

## Checks (Linux, hostman)

`bash tests/check-street201paint.sh`

- Plan checks cover node stations, mark counts (4, 21 and 1), row offsets and stations, the centre window, `open()` splitting and six single-guard fallbacks (drive end moved 8 cm, drive missing, street width, node 5 moved 10 cm, one-way, zebra node moved 20 cm).
- In the real build, centre and edge coverage were sampled every 5 cm against the plan and the zigzag was kept. Nothing is painted east of u 3.2 between -6 and 18 m.
- All 162 vertices of the 54 triangles sit 10.0 mm above the asphalt.
- Nothing overlaps other paint, metal covers, studs, grates, gutters, kerbs or repair patches.
- In the fallback build, with the second drive's end moved 8 cm, the generic give-way rows return (24 triangles) and the edge marks disappear. Barrier count (10,735) and non-paint triangle count are unchanged.
- Cost: 16 more paint triangles and 1,728 more bytes than the fallback build. Roads total 97.46 MB against the 98 MB cap.

`check-roadpaint` passes: 0 floating, 0 sunk, and both Street 201 zebras have 0 samples off.

## Not done

- No left edge line. The footage shows one on the west kerb, but it is outside this brief.
- The right edge does not continue through the zigzag zone. The kerb-side zigzag already occupies u 2.0 to 2.7 there.
- No native Metal capture in this job. The visual check is a flat Linux raster of the road meshes from the default seat (in the job directory).
