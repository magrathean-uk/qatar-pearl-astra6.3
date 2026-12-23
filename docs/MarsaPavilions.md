# St Regis crossing pavilions

`src/LandmarksMarsaSpan.hpp` adds the hero street furniture of the Via Marsa Arabia crossing to St Regis. `buildLandmarks` calls `marsaspan::build(scene, map)` last. It appends 12 meshes and about 1130 instances and changes nothing else. Roads, deck, paving, kerbs and grading belong to the shared roadbed job.

## Registration

It builds only when both one-way carriageways are present at full length (186.5 to 191 m) with their surveyed end points within 0.3 m:

| Way | From | To |
| --- | --- | --- |
| 618658227 inward | (-930.32, -26.33) | (-751.32, 32.69) |
| 135192368 return | (-748.88, 27.13) | (-927.86, -32.65) |

Everything is placed in the station frame of the shared centreline: station 0 at XZ (-929.09, -29.49), axis (.9491, .3150) with +s towards the island and St Regis, +d to the right (-.315, .9491), length 188.6 m. The walk is 0.14 m above the deck. On any other map, a partial map, or a moved or shortened way, it adds nothing.

## Deck height helper

`MarsaGrade.hpp` supplies the common curved deck height, origin and axes. All feet, floors, rail bays and median discs follow that curve. The 2.73 m crest lies 91.05 m along the crossing.

## Geometry

| Item | Placement | Model |
| --- | --- | --- |
| Pavilions | Stations 17.8, 47.82, 77.8, 102.0, 131.9, 161.95, 184.0 at d = ±7.94, origin on the local deck | Regular octagon, shelter 4.0 m across flats, eaves 4.5 m. Salmon cornice bands topping at 2.83, 3.42, 4.03 and 4.59 m with sloped weatherings between stepped cream tiers (apothems 2.00, 1.78, 1.55, 1.31 m). Two-pitch red hip to 5.44 m, terracotta urn to 6.05 m. Walls 0.24 m thick |
| Passage | Right through each pavilion along the walk | 1.24 m clear, 2.46 m high, ceiling at the head, reveals in the wall thickness |
| Windows | Road and rail faces | 0.92 m wide from 1.12 to 2.28 m, lower half walled, salmon sill; see-through |
| Shelter floor | Separate instance per pavilion | Paver octagon, chord-fitted plane across ±1.88 m of the local grade (within 0.022 m of the walk) |
| Lanterns | Stations 6.9, 25.13, 40.59, 59.24 (measured), then 70.5, 85.1, 94.7, 109.3, 124.6, 139.2, 154.65, 169.25 at d = ±6.04 | Belled cast base, fluted shaft, collars, globe centre about 5.35 m above the walk, ribbed globe with clear bowl and Lamp upper body (lit at night), cap and finial to 5.95 m |
| Bollards | d = ±5.80, evenly 2.1 to 2.8 m between successive lamps and the span ends, so each lamp sits midway between two bollards | Black cast, collar rings, ball head, 1.13 m |
| Balustrade | d = ±9.68 from 0.45 m to 188.15 m, broken 1.13 m either side of every pavilion | Square posts with bronze collars and round bronze finials. Bays about 2 m, pitched and stretched per instance between posts on the walk. Bottom, frieze and capping rails, 17 open bowed balusters per bay bellying 78 mm away from the road with square bronze shoes, round frieze rings with bronze bosses. No infill; 82 % see-through between 0.2 and 0.85 m in the test |
| Keep-right discs | Posts at 9.58 m (facing inward traffic) and 170.8 m (facing traffic leaving St Regis) | 0.70 m blue disc, white border and down-right arrow on a black post, grey back and rolled rim; Sign material with UVs in [0,1] |

The blue disc above the west divider measures 0.70 m across using the filmed focal length and distance. Triangulation of 14 views between frames 5067 and 5082 puts its centre 9.58 m into the crossing and 1.49 m high, with a median residual of 0.24 px. The post is centred across the kerb, within 14 cm of the reconstructed lateral coordinate.

The lamp rhythm continues the measured pattern: each pavilion is flanked by a lamp about 7.3 m either side, giving 11 to 15 m spacing. East and west sets use the same unscaled meshes, rotated 180 degrees for the -d side so the outward faces and the rail belly face away from the road.

## Contact

Each pavilion is solid on its eight wall faces, since the passage through it is narrower than a car. Lamps, bollards and the keep-right post carry round contacts of their own foot radius on the graded walk. The balustrade stands 16 cm in front of the solid coping. `tests/check-marsaspan.sh` loads the roads alone and still meets that coping first. `tests/check-solids.sh` drives into a pavilion on both sides, a lamp, a bollard and a cabinet.

## Efficiency

All repeated items are instanced. Near and far bands: pavilions 150 m then far to 6000 m, lamps 95 then 1600 m, bollards 55 then 260 m, rail bays and posts 60 then 420 m, floors 90 m, discs 700 m. Far meshes are fitted to the near bounds by the existing `Lod` helper. Near triangle counts: pavilion 796, lamp 1740, bollard 672, rail bay 3024, post 252, disc 271. If every near instance were visible the kit would draw about 733k triangles in 12 batches; in practice the bands cut this to a fraction.

## Accuracy

Stations, offsets, pot top, cornice heights, passage size and lamp spacing come from the 183 registered cameras (spanDense17, pierMedian17, finials within ±0.4 m of the listed stations) and the brief. Tier apothems, cornice projection, urn profile, lamp and bollard profiles, baluster spacing and bow, sign size and the rail height of 1.09 m are visual estimates from Q_5069 to Q_5172 and P_0850. The red hip is modelled as a regular two-pitch octagonal hip; the slight asymmetry seen in some frames is not modelled. Small terracotta up-light cups seen on brackets on some pavilions are left out.

## Checks

`bash tests/check-marsapavilions.sh` (Linux lane) checks registration and zero effect elsewhere, the grade helper, mesh validity, repeated faces, materials and sign UVs, LOD pairing, budgets, pavilion stations and sizes on both sides, cornice heights, eaves and shelter widths, the clear passage, see-through windows over walled lower halves, floor fit, buried feet down the 7 % grades, lamp and bollard spacing and stagger, rail bays meeting posts on the walk, rail gaps at the pavilions, open balusters, clearance of the 5.5 m road edges, the median discs and their facing, and the call from `buildLandmarks`. `check <dir>` with the built test binary writes five CPU review sheets (kit on a plain deck, no textures or Metal lighting).
