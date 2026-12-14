# Street 100 Beach Centrale No Parking post

Drive 23, Pearl Boulevard (Street 100) eastbound, frames Q_9102 to Q_9114: the one small black cast No Parking post on the rose pavers outside Beach Centrale, right of the carriageway, just before the third flower run's soil edge. Signs owns it as one placement, `park_tow`, from `src/ParkTow.hpp` (plan, seat, registration, contact) and `tow::model` in `src/SignsModels.cpp` (mesh).

## Seat

- Frame: exit leg 151530016, axis26 stations from s 2259.4 at its first node, d signed with driver right positive. The seat lies on polyline vertex 10, so the frame there uses the vertex-averaged tangent (yaw 124.76 deg; the Q_9112 camera reads 123 deg).
- The six-station optical solve puts the post centre at (1021.751, 1.962, -101.631), s 2558.513, d +9.837. That solve carries the outward bias seen on the flower strip (real centre solves d 10.5, sits at d 8.35 in the sim).
- Seat = the solve moved +0.007 m along and 2.407 m in: s 2558.52, d +7.43, world (1023.129, 0.1663, -103.605). On the bare polyline frame this reads s 2558.567, d 7.431.
- Height: TerrainField at the seat is Ground::Paved (EastWalk paver extension, 0.150 at the walk rising to 0.170 at the bed). The foot ring reads 0.1652 to 0.1674; the seat is 0.1663. The rendered Terrain triangle under it is Pavers at 0.1663. There is no grass or land fallback: the test fails if the seat or any point of the foot ring is not Paved.
- The soil edge (d 7.96, Ground::Land) is 0.53 m beyond the post. The plaque's outer edge is at d 7.87.

## Fitting

Measured against the 0.63 m disc in towRead31, tow4K31, nearTow31 and Q_9112 (vertical ratios, as the composites are horizontally foreshortened):

| Part | Size and height (m) |
| --- | --- |
| Disc | 0.63 diameter, centre 2.38; red field, blue centre 0.77 R, one red stroke 0.072 wide rising from lower left to upper right as the driver sees it |
| Cream panel | 0.59 x 0.248, centre 1.89; "ممنوع الوقوف" over "No Parking" |
| White plaque | 0.87 x 0.613, centre 1.42; red tow truck lifting a car, soft legend, two outward arrows at the foot |
| Post | fluted cast plinth (16 flutes, r 0.145 to 0.072, to 0.30), collar, bulb (r 0.088 at 0.50), shaft r 0.04, finial tip 2.85; foot ring r 0.165 |

The disc and stroke are untextured Sign geometry (u = v = 0.5). The two boards are textured quads on dark plates. The mesh is 1,110 triangles, 1,390 vertices, 80,040 bytes, with no coplanar overlaps. Its contact is one round footprint (r 0.165, height 2.85).

## Atlas

`tools/signs/panels.tsv` gains `tow_no_parking` (176 x 74) and `tow_plaque` (176 x 124), drawn by `tileNoParking` and `tileTowPlaque` in `tools/signs/make_atlas.mm` with CoreText (GeezaPro-Bold, HelveticaNeue). Nothing is taken from photo crops. A new eighth-column form `@x,y` pins a late panel to a free road-quadrant rectangle outside the shelves; the tool refuses one that overlaps another panel or its bleed. Both panels sit in the unused corner right of `warn_hump` (x 1862, y 10 and 104).

The regenerated Sign.png differs from the previous one only inside x 1852..2047, y 0..237 (pixel comparison of the decoded RGB). Every older panel and its bleed is byte for byte unchanged. The file grew from 1,448,818 to 1,463,569 bytes (+14,751), under 2 MiB.

The legend is deliberately small and soft (two ink passes at partial alpha), as it reads in the frames. Lines, top to bottom: "ممنوع الوقوف", "منطقة سحب المركبات", "No Parking", "Tow Away Zone"; each Arabic line pairs with the English line in the same position. This is a caption reconstruction, not a transcription: the frames (towCompare32) resolve only four soft lines of text (a wide Arabic line, a shorter one, two English lines of two and three words), never their words. The earlier "Maximum Waiting / Obstruction Only" reading is withdrawn; it made no sense on a no-parking plaque. The legend carries no number and no time limit. In panels.tsv the plaque's Arabic column holds both lines split by "|".

The legend change (13 Dec 2026) touched only the plaque's two Arabic and two English lines: decoded RGB against fdc0244 differs in 2,820 pixels inside x 1900..1999, y 149..201, all within `tow_plaque` (1862..2037, 104..227). The truck, arrows, frame, colours, the cream No Parking panel, every other panel and src/SignsAtlas.hpp are unchanged; the tool reproduces all other pixels exactly. Sign.png is 1,463,205 bytes.

## Preview

`tools/signs/preview.sh out.png x z yawDeg ...` renders the signs from a driver pose in software. `tools/signs/preview.cpp` samples the raw rgb24 dump at `kAtlasSize` (4096) stride, with u = 2 + x/4096, v = y/4096 clamped to the sheet; it refuses a dump of any other size (an old 2048 dump, a truncated or padded file) with exit 2 and a message, and only UVs inside [2,3] x [0,1] sample the atlas. preview.sh keys its cached dump by the PNG's SHA-256, rebuilds the binary when any of its sources or a src header is newer, writes caches through temporary files, and writes only out.png and its cache under `$CLEAN_DEV_BUILDS` (or TMPDIR), never the source tree. `bash tests/check-signpreview.sh` (Linux lane; uses ffmpeg when present, else the stdlib python3 decoder `tests/signpreview_decode.py`, about 70 s) checks six texels from the real Sign.png (one per quadrant plus the tow plaque's truck and legend) against an independent decode, the edge clamps, refusal of 2048, short, long, empty and missing dumps, and a small render.

## Registration (fails closed)

The post is placed only when all of these hold:

- `poolsite::valid`: park 1033522181, the leg, the five footways and area 1040286830 are present once, with role tags and centimetre fingerprints;
- leg nodes 9, 10 and 11 are within 5 cm of the survey;
- the Signs planner's carriageway and trench margin (0.45 m) is clear;
- no other placement is within 1.2 m.

It reads none of EastSpeed's tag controls (`maxspeed:hgv`), so EastSpeed's control map still changes only EastSpeed. ParkTow appends before EastSpeed, so the exit disc stays the plan's last placement.

## Checks

`bash tests/check-parktow.sh` (Linux, stage with src, tests, assets/pearl.map and assets/textures/Sign.png):

- atlas rects inside the road quadrant, clear of every other panel and bleed; Sign.png under 2 MiB;
- mesh validity, cost, foot inside its contact, finial height, no z-fighting, outward plinth faces, atlas UVs only inside the two panels, faces toward the driver, disc, field and stroke areas;
- one placement, instance equal to the plan, seat derived from the solve, d in 7.35..7.52, facing the eastbound driver;
- TerrainField Paved under the foot ring at the seat height (+-3 mm), soil edge beyond, rendered Pavers below;
- clipping: no Landscape or Terrain geometry (plants, petals, beds, lamps) above the pavers inside the post's oriented box plus 3 cm; the nearest raised geometry is 3.5 cm beyond that skirt. Landscape solids are 11.4 m away, other sign contacts are beyond 100 m and the asphalt is 4.04 m away;
- driver rays from the kerb lane 18 m back hit the red ring, the blue field, the red stroke and both textured boards;
- fail closed: a moved or missing park polygon, or a moved footway control, removes only the post and leaves every other placement identical and in order. A moved node, a retag or a missing leg also removes it.

`tests/check-signs.sh` (4,075 checks, 0 failed) and `tests/check-eastspeed.sh` stay green. `check-signs` needs `assets/spawns.txt` in the stage.
