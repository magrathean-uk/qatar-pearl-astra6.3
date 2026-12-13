# Qatar Cool at Street 181

The 11 December OSM extract has one closed industrial way, 489605875. It has neither a height nor a level count. The 9 m default gave the Pearl Boulevard approach two rows of blue glazing in place of the cream building. The survey now sets only `pearl:height` to 30.9 m. Source height and level tags take precedence.

## Registration

Building 09 in `scene181map26` is the long enclosure north of the signals. The `CoolUV27` plot uses (231, −194) m as origin. Its u axis runs 31.4° south of east and v points towards the boulevard. The Drive 23 tracks in `coolStats27.txt` give these wall samples. The heights are 99th percentiles of tracked features above local ground, in metres.

| Face | Tracks | Median plane | Height | Rectified frames |
| --- | ---: | ---: | ---: | --- |
| Lobby south | 107 | v +42.86 | 11.32 | 8616, 8636, 8646 |
| Lobby west | 146 | u −35.03 | 11.22 | 8596, 8606 |
| Middle south | 182 | v +28.92 | 20.09 | 8638, 8648 |
| Upper south | 363 | v +17.18 | 30.94 | 8624, 8634, 8644 |
| Upper west | 198 | u −17.02 | 30.33 | 8572, 8582 |

The 55 middle west points cluster around u −20.58. Their 28.73 m upper tail includes the higher wing. The southern step has 39 hits in the 19.2 m bin and 31 in the 18.8 m bin. The model uses 19.8 m at the top of the rake.

The opening corner of the mapped 43.12 by 42.88 m lobby is at (−30.68, +37.65) in these coordinates. The model keeps the survey's relative setbacks with roughly +5 m in u and −6 m in v. The west end of the middle wing starts at (−16.5, +23) and the 52.2 m upper front starts at (−11.8, +11.4). The eastern middle wing stops further back at v +16.5 to stay inside the stepped outline. The long west return bends in above the map recess. The north-up CGIS image `southSky27.jpg` shows the long roof behind the street frontage. The hidden returns, rear heights, depth of openings and parts behind trees are inferred. Only the architectural envelope is modelled.

## Geometry

The private Districts hook checks the ID, source type, name, tags, derived height, all 14 corners and a single piece. Rotation of the point list and reversed winding are accepted. The original ring carries the plinth and every ground wall. The two lower roofs have openings for the next wing. The upper deck closes the shell. Stepped soffits, cream drip edges and terracotta slopes finish at 11.3, 19.8 and 30.9 m. The eaves project 0.73 m perpendicular to each wall.

Four pale screened arches face the boulevard. Seven closely spaced arches and a separate corner light turn onto the west side. The stone shafts have flared capitals. The sill returns, radial bars, blind niches in threes, paired upper lights, circular reliefs and pale balustrades follow the 17 px/m rectifications in `Corner27`. The principal reveals are 0.31 m deep on the south, 0.95 m on the west and 0.64 m upstairs. The raised mouldings and darker recessed surfaces keep the depth legible in indirect light.

One permanent shell holds the walls, piers, eaves and roof decks. Eight shared details use `storeVariants<2>` with identical culling bounds in both distance bands. The switch at 185 m drops the deep returns, bars and turned balusters. Both versions fill the same cuts. The map-based horizon sees a single crown over the site. Rebuild the horizon and geometry-dependent lighting after integration.

## Focused check

Run `bash tests/check-coolcorner.sh` on Linux with the shipped map. It checks the guard, split-site fallback, one shell, roof coverage, three heights, near and far inserts, sight lines and the Districts budget against a 9 m control. A second control removes the way entirely. The difference from that control must equal the isolated building.

The eight software views use the measured `signals26.sh` cameras at 832 × 468 and a vertical field of view of 51.87871°. They include only this building, without other layers, native shading or bake data. The street bounds allow for the offset between the map and levelled footage. The optional `--views` flag writes those views and two elevations as PPM files in the stage.

For the asset check, use the [survey environment](map.md) and the map immediately before this correction.

```sh
SURVEY_PYTHON=/path/to/survey/python bash tests/check-coolcorner.sh --survey pearl-wide.osm.pbf previous.map
```

The rebuild must match the shipped file byte for byte. Only the derived 9 to 30.9 m height change is permitted against the previous map.
