# Giardino, Pearl Boulevard

The six buildings east of [Giardino Court](GiardinoCourt.md) use the four corners of each original way. The 11 December extract has `height=35`, `building=yes` and no level count on all six. The survey corrects only `pearl:height` when those source values and the zero base still match. All six placements replace the generic building, including the roof. The earlier court remains independent.

## Heights and registration

The reference set is the eastCircle26 reconstruction, `EastFaces26/side.csv` and the matching front and west return rectifications. Each frame is sampled at 19 pixels per metre with 2 m ticks and a 1 m margin on either side. Wall 0 runs left to right when viewed from the boulevard. Wall 3 ends at its left corner. Paired measurements give the front first and the return second. All heights, offsets and pitches are in metres.

| Way | Main frames, wall 0 / 3 | Hits | Plane offsets | p99 heights | First floor + pitch | Crown |
|---|---|---|---|---|---|---|
| 1430847211 | 9005 / 9001 | 776 / 458 | +3.64 / −0.76 | 27.4 / 27.4 | 4.45 + 3.52 | 27.5 |
| 1430847212 | 9016 / 9007 | 414 / 152 | +2.76 / −0.76 | 29.0 / 27.2 | 5.60 + 3.54 | 29.0 |
| 1430847213 | 9030 / 9022 | 1571 / 92 | +2.92 / +0.20 | 24.0 / 23.3 | 5.43 + 3.46 | 26.3 |
| 1430847214 | 9056 / 9044 | 455 / 142 | +3.56 / +2.12 | 25.7 / 22.9 | 5.72 + 3.68 | 25.9 |
| 1430847215 | 9068 / 9059 | 400 / 90 | +1.88 / +1.88 | 26.7 / 26.6 | 5.49 + 3.52 | 26.4 |
| 1430847216 | 9080 / 9067 | 380 / 81 | +3.48 / +1.56 | 25.6 / 26.9 | 4.23 + 3.46 | 26.5 |

The plane offsets describe the camera solve. I left the walls on the map. The percentiles sample tracked features, so they miss some smooth friezes, open roof rails and sloping roofs. On 13 the dentils are around 23 m, the upper lip near 25 m and the tiled silhouette near 26.3 m. The pale end blocks are especially obscured by palms. The crown heights are estimates. The hundredths in the floor layout keep the repeated openings aligned with the observed bands.

## Street elevations

* **11** has five four-bay coral rows and a lighter attic with two outer lights. The inner pair are deep loggias. Arched doors, white quoins and narrow projecting iron balconies continue around the long side to a paired white bay. Q_9000 shows the upper band through the palms.
* **12** has four wide axes and a narrow ochre strip. The two central galleries reach the sixth upper floor. The left stack finishes below a glazed sunshade and the opposite end rises above the parapet. The return includes a blind, coursed shoulder.
* **13** has fourteen axes above the hedge. Two paired sets of narrow openings bring each of five upper rows to sixteen lights. `B1430847213-0-9017.jpg` and `B1430847213-0-9030.jpg` show the pale balustrades on the outer pairs, black ironwork inward of them, and stepped porticoes under a broad central lintel. Q_9024 shows a mostly blind rose return. The deep white cornice carries a short tiled slope around a flat service deck.
* **14** has six bays over three open ground bays. The two outer pairs project on different floors from the middle pair. A pale roof balustrade steps up in the centre.
* **15** has five rows with a broad central pair, narrow amber panels and separate corner windows. The paired recesses turn the corner behind the forward wing. Q_9060 and Q_9072 show the turn and the lighter roof.
* **16** has six rows, honey-coloured end panels and paired balconies behind pale glass guards. Shallow arches span the central pair under the roof and half way up. Q_9072 shows the punched window stack beside the blind shoulder.

The return rectifications often include the previous house. I used the street frames to distinguish overlaps. The backs, hidden portions of the side elevations, hedge-screened ground floors, roof setbacks and recess depths are inferred. The row adds no landscape, signage, temporary structures, photographs or textures.

## Integration and checks

`src/GiardinoRow.hpp` is private to Districts. One kit per district build shares window stacks, balconies, dentils, quoins and balustrades. A single matching ring is required, allowing rotation and reversed winding. Each permanent shell has cuts for the inserted openings. At 185 m from each insert's bounding centre the recessed panes and detailed ironwork switch to simpler panes and guards with matching bounds. The silhouette, roof, large mouldings and pier positions persist. Regenerate the map-dependent horizon and lighting bakes with the integrated change.

Run `bash tests/check-giardinorow.sh` on Linux. It checks each trigger and split-site fallback, projected roof area, corners, glazing on all walls, floor pitch, balcony depth, near and far coverage and the whole Districts budget against a 35 m control. The software views use the levelled camera poses from `circleShots26.txt` at 832 × 468, with a 53.22986° vertical field of view. They exclude all other layers and native shading. The optional `--views` switch writes the two camera views and six front elevations as PPMs in the test stage.

For the asset-only check use the [survey environment](map.md) and the map immediately before this change, with the neighbouring court already present.

```sh
SURVEY_PYTHON=/path/to/survey/python bash tests/check-giardinorow.sh --survey pearl-wide.osm.pbf previous.map
```

The rebuilt map must match the shipped file byte for byte. The comparison against the earlier map permits exactly one derived height change per listed way.
