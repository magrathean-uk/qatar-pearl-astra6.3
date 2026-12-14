# Eastbound Pearl Boulevard 80 / 60 disc

Drive 23 (World Driving Tours, Q_8658 to Q_8694, levelled Q_8664) shows a round limit disc on the narrow paved median just past the Street 181 box, and a wider run of the same footage (Q_8658 to Q_8663, pairSpot29) shows a second, identical disc on the right verge with the same facing. It reads a car beside 80 above a black rule and a box lorry beside 60 below. It stands on a black cast standard with a flared foot, a fluted lower shaft, a turned collar and an acorn finial. Behind the standard, below the disc, is the dark framed back of a plate that faces the other carriageway. About 3.5 m before the disc there is a tall black column with white side panels, with a yellow and black striped pin on either side of it along the median. `src/EastSpeed.hpp` holds the registration, seats and contacts. `SignsModels.cpp` (`east::`) builds the three templates, and `Signs.cpp` adds two lines.

## Map

Ways 1083260460 (approach, 2 nodes) and 151530856 (21 nodes) are one-way, two-lane secondary roads, 6.8 m wide, asphalt, tagged `maxspeed=80` with no `maxspeed:hgv`. The two discs repeat one limit on either side of the carriageway, so they register together. The lorry limit of 60 comes from the boards alone. Registration checks both ids, the node counts, the first nodes and the shared joint to 5 cm, flat input heights and the road, oneway, highway, lanes, width, surface, bridge, tunnel, layer, maxspeed and lorry-limit tags. If any check fails, or any seat is not clear of every carriageway and trench, none of the five placements is made.

## Placement

Stations are axis26 eastbound stations (docs/EastPaint.md, docs/EastDates.md). 151530856 starts at s 1644.28. Offsets d are negative on the driver's left. The seats are the brief's measured game-mesh registration (eastPlot28, eastT28), not the optical solve, which drifts about 2.6 m sideways here.

| Template | World x, z | y (paver top) | s / d on the mapped centrelines | Brief |
| --- | --- | ---: | --- | --- |
| `east_80_60` | 158.830, −127.960 | 0.1412 | 1644.92 / −4.749 | 1645.0 / −4.75 |
| `east_column` | 155.370, −128.770 | 0.1405 | 1641.41 / −4.698 | 1641.5 / −4.70 |
| `east_pin` (near) | 153.962, −129.118 | 0.1405 | 1639.96 / −4.698 | |
| `east_pin` (far) | 156.778, −128.422 | 0.1405 | 1642.86 / −4.698 | |
| `east_80_60` (right) | 155.903, −115.601 | −0.105 | 1645.16 / +7.950 | 1645.25 / +7.95 |

The optical solve puts the ring centre at s 1644.82, which is 0.18 m short of the chosen seat. The two frames differ by up to 0.09 m because axis26 is not exactly the way polyline. The right disc: four centre observations (Q_8658 1175,595; Q_8660 1263,583; Q_8662 1414,570; Q_8663 1525,557; eastFit29) solve to s 1645.236, d +10.677 with residuals under 1.3 px. The optical d drifts about +2.6 m here, so the line corrects to d +8.08. The seat is the measured verge top nearest that line on the game mesh (pairPos29: d +7.95, paver layer, y −0.105, 4.55 m from asphalt), at s 1645.25 on axis26. The test reads 17 built Roads and Terrain probes there, all `Pavers` at exactly −0.1050. The d +5.5 to +6.3 step (−0.018) and the d +4.8 kerb strip (0.1405) were rejected as nearer the optical drift than the film. It reuses the `east_80_60` template and the left disc's yaw. The two discs are 12.70 m apart across the carriageway. The disc centre stands 2.60 m above the verge (world 2.495). The optical solve gives 3.12 m above the carriageway, but its depth is affected by the same drift, so the template height is kept. The pins are 1.45 m either side of the column, from the parallax of the pins and the column in levelled Q_8664. The disc and the column face eastbound traffic. Near x 151.04, z −130 (s 1637) the lamp seat stays free; the nearest contact is 2.9 m away.

The generic planner had placed a `speed_80` board on the right verge of 151530856 at s 1668.63, 23.6 m after the disc and facing the same way. When the disc registers it is withdrawn, so there is no repeated pair. If registration fails, it comes back. Nothing else in the plan moves or reorders.

## Dimensions

Measured from levelled Q_8664 against the disc width (86.7 px). The brief's rim OD is 0.87 to 0.95 m, and I used 0.92 m.

- Disc: 0.92 m. Red ring inner radius 0.357 m, dark outer edge 9 mm. Centre 2.60 m above the pavers (world y 2.74). The picture gives 2.57 m between the foot and the centre. The optical solve gives 2.94 m above the carriageway, ±0.25 m. I used the pixel ratio and kept the result inside the optical tolerance (0.20 m low).
- Finial top 3.315 m, which is 0.715 m above the centre (measured 0.72 m). Pole 78 mm, foot 0.41 m across, collar at 0.60 m.
- Dark plate 0.73 × 0.41 m, centred 0.665 m below the disc centre. It sits behind the pole, because the pole crosses it in the picture. Its east side has a raised 30 mm frame. The face towards westbound traffic was not filmed, so it is plain dark grey. No legend is invented.
- Column 3.20 m tall (top 3.22 m with the lid). The plan is a D shape: a 0.40 m half-round front towards oncoming traffic and a square back 0.22 m deep. White side panels run from 0.66 m to 3.06 m. On the front are two dark housings, one with a glass lens, and a four-slot grille. It is cosmetic only, with no enforcement or detection behaviour.
- Pins 1.00 m tall and 0.20 m across: yellow 0 to 0.24 m, then black, yellow, black and yellow bands, and a black domed cap from 0.84 m. This follows the bands in Q_8664.

## Faces and materials

The disc reuses the Q_8004 `dualLimit` artwork (`BoulevardSigns.hpp`, unchanged), scaled by 0.46/0.45 about its centre. The Drive 23 frames show the same layout at this site. Each symbol, counter and digit opening occupies its own part of one plane. All face triangles use plain `Sign` UVs (u = v = 0.5), and the atlas is unchanged. The standard, column and pins use `Paint`, the straps `Metal` and the lens `Glass`. No frame face is coplanar with the plate edge.

## Linux check

Run `bash tests/check-eastspeed.sh` on Linux. It builds Map, Roads, Terrain, Signs, SignsModels, Motion and Landscape.

- Pair (wave 29): the plan holds 5 owned placements, 2 discs. Templates are unchanged at 58 (+3), with 224 placements and 1,721,412 B. The second disc adds one instance, no mesh and no bytes. Both discs use the same mesh and yaw.
- Templates: disc 1,384 triangles (93,600 B), column 184 (19,056 B), pin 204 (11,760 B). The total is 124,416 B against the 170 KiB aim. Signs is now 58 templates, 223 placements and 1,721,412 B, with 375,740 B left under 2 MiB. Atlas triangles are unchanged.
- All three meshes pass `Geo::validate` and contain no coplanar overlapping triangles. Printed enamel equals the backing (0.66286 m²) to 1e-5. Column and pin walls face outward. The foot geometry below 0.75 m stays inside each contact radius.
- Control map: adding `maxspeed:hgv` to 151530856 removes all four placements and restores the generic `speed_80`. Every other placement keeps its key, position, yaw and order. Moved nodes, a dropped node, `maxspeed`, `lanes`, `oneway`, `bridge`, a raised node height, a driveway laid across the column seat, a driveway laid across the right disc seat, and an empty map each suppress the group. The withdrawn board is still only the right-verge `speed_80` at s 1668.63, d +3.65.
- Readability: rays from the simulator eye (1.635 m) to 20 ink points must return the expected colour on the front face. From the right lane, every point is visible at 10, 15, 20 and 25 m. From the median lane, every point is visible at 10 and 15 m. At 20 m 16 of 20 are visible, and at 25 m 13 of 20. The column hides the car pictograms, as it does in Q_8660 and Q_8658. The right disc shows all 20 points from both lanes at 10, 15, 20 and 25 m, with no occluder. The metal reverse and the dark plate are checked from behind on both discs.
- Support: 17 probes per seat on the built Roads and Terrain all hit `Pavers` between 0.1400 and 0.1445 m. Each seat is within 2.5 mm, and each base is buried 30 to 40 mm.
- Clearance: no vertex lies over a carriageway or trench. The disc edge is 0.89 m from eastbound asphalt and 0.86 m from westbound asphalt. The right disc axis is 4.55 m from eastbound asphalt, with none within 12 m on the far side. Other sign contacts are 23.4 m away, the nearest Landscape solid 9.19 m (from the right disc), and no Landscape triangle lies within 1.5 m of any contact.
- Motion: all five contacts stay in the combined world fixture set, and none is dropped as in-lane. A car driven through both lanes from s 1618 to 1662 makes no contact and no hit. A car steered into the column from the median lane stops 2.78 m short, measured to its centre.
- `check-signs` (3,949 checks) and `check-boulevardsigns` pass with this change.

## Exit disc after the Viva Bahriya circle (wave 30)

Drive 23 (Q_8976 to Q_9149, levelled Q_8998 to Q_9010) shows the same car 80 / lorry 60 disc on its black standard on the median turf just after the east roundabout, on the outgoing Pearl Boulevard way 151530016 (axis26 s 2259.4 at its first node). The game had no board there. Eight camera fixes (RMS 1.2 px, newFit30) put the ring centre at x 789.554, z −203.682, s 2300.66, d −3.387, which is on the in-game kerb. The seat is the surveyed turf at s 2300.70, d −4.45 (groundSurvey30, groundTerrain30): world (789.782, 0.17, −204.722), grass layer, 1.2 m from asphalt. On the mapped polyline that is s 2300.84, d −4.450. It reuses the `east_80_60` template and contact (0.205 m, 3.315 m) and faces eastbound traffic on that segment (yaw 1.7488).

- Registration is independent of the pair: way 151530016 must be unique, open, 14 nodes, flat, with nodes 0, 3 and 4 within 5 cm of the survey and the same road tags as the pair (secondary, one-way, 2 lanes, 6.8 m, asphalt, `maxspeed=80`, no `maxspeed:hgv`, no bridge, tunnel or layer). The seat must also pass the planner's clear test. The pair can fail and the exit disc still stands, and the reverse.
- Duplicate board: the generic `speed_80` on the right verge of 151530016 at s 2284.21, d +4.37 (16.5 m before the disc, same flow) is withdrawn while the disc stands, and comes back when it does not. No other placement moves.
- Control: adding `maxspeed:hgv` to both 151530856 and 151530016 removes all six placements and restores both generic boards. Against that control Signs gains 3 templates and 124,416 B, as before. Signs stays at 224 placements, 58 templates and 1,721,412 B. A moved node, a dropped node, `maxspeed`, `lanes`, a raised node, a missing way or a driveway across the seat removes only the exit disc. Pair edits remove only the pair.
- Ground: 17 probes on the built Roads and Terrain all hit `Grass` at exactly 0.1700 under the 0.1700 seat.
- Clearance: the axis is 1.06 m from eastbound asphalt and the disc edge 0.60 m; westbound asphalt is 8.65 m away. Other sign contacts stay 23.4 m away and the Viva fork disc 28 m.
- Readability: all 20 ink points are visible from both exit lanes at 10, 15, 20 and 25 m.
- Motion: both exit lanes driven from s 2299 to 2335 make no contact. A car steered into the disc from the median lane stops 2.68 m short.

## Compromises

- The centre height follows the pixel ratio (2.74 m world), not the optical 2.94 m. The right disc uses the same template, so its centre is 2.60 m above its verge.
- The reserved lamp at s 1637 is not in the current Landscape build. The check keeps every contact more than 2 m from that seat.
- The column is a plain silhouette. Housing and grille sizes are estimated from the stills.
