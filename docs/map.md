# Map: assets/pearl.map

Real geography of The Pearl, Gewan Island, the Abraj Quartier entrance and about 1 km of mainland round the Pearl interchange, plus a distant skyline. Read it with `pearl::loadMap(path)` (src/Map.cpp); helpers in src/Map.hpp.

## Source and credit
Map data (c) OpenStreetMap contributors, licensed under the Open Database License 1.0 (https://www.openstreetmap.org/copyright). Extract: Geofabrik GCC states, 11 December 2026 (`gcc-states-261211.osm.pbf`, sha256 ca57b8af...515f). assets/pearl.map is a derivative database under the same ODbL terms; any credits screen must show "(c) OpenStreetMap contributors".

## Rebuild (asset pipeline only, never shipped)
Python 3.12 venv with pyosmium 4.4 and shapely 2.2 (uv, in the build cache). About 2 min at nice 15, under 1 GB RAM.
```
python -I tools/survey_extract.py gcc-states-261211.osm.pbf pearl-wide.osm.pbf   # 4 streaming passes, 6.5 MB result
python -I tools/survey.py pearl-wide.osm.pbf assets/pearl.map report.json        # ~8 s, deterministic
bash tests/check-map.sh
```

## Coordinates
docs/CONTRACT.md: metres, origin 51.5500 E 25.3700 N, +x east, +z south, y=0, sea at y=-1.5. Local projection with WGS84 metres per degree at the origin latitude (lon 100645.7 m/deg, lat 110778.4 m/deg; constants in Map.cpp and survey.py match). Equirectangular, so distances drift under 1 m at the box edges; local geometry is exact to the centimetre. `lonLatToWorld` / `worldToLonLat` convert. Points are written at 1 cm.

## File format (PEARLMAP 1, UTF-8 text, LF)
```
PEARLMAP 1
# comments
origin 51.55 25.37          (reader rejects any other origin)
count <ways>
W <id> <closed 0|1> <npts> <ntags>
P x z x z ...               (npts pairs, one line)
key<TAB>value               (ntags lines; \\ \t \n escaped)
...
END                         (missing END = truncated file, rejected)
```
The reader validates every count, number and escape and throws `std::runtime_error` naming the line. Load time about 70 ms for the full file.

## Contract rules applied
- Ways keep OSM along-way order. `oneway=-1` is reversed and written `oneway=yes`; `1`/`true` become `yes`; roundabouts and motorways default to `oneway=yes`.
- Rings: `closed=true`, no repeated closing vertex, no duplicate consecutive vertices. All rings are hole-free: polygons with holes (land, courtyards, landuse) are cut vertically through each hole into hole-free pieces, so a renderer can ear-clip each ring on its own.
- Nodes are single-point ways.
- Road and path vertices are never simplified, so junctions share exact coordinates (bitwise equal floats). Roads crossing the detail-zone edge are cut at the last inside vertex; each piece keeps the OSM id and gets `pearl:part=N`.
- Land, landuse and water rings are simplified at 0.25-0.3 m, buildings at 0.15 m, skyline at 1 m.

## Kinds (tag `pearl`) and derived tags
| kind | what | derived tags |
| --- | --- | --- |
| land | closed land polygons from natural=coastline, land on the left, clipped to the box; real channels, marinas, lagoons and islands preserved. Everything not land is sea. | pearl:mainland=yes/no |
| water | inland water: Gewan crystal lagoon, canals mapped as water, pools, fountains | |
| beach, area, plaza | beaches/sand; landuse, leisure, natural, parking, amenity areas; area=yes highways | |
| road | drivable centrelines (motorway..service, living_street, links) | pearl:width (carriageway m), pearl:lanes (total), pearl:lane_width |
| path | footway, cycleway, pedestrian, steps, track | pearl:width |
| barrier, tree_row, waterway, rail, line | hedges, walls, fences, kerbs; piers, breakwaters | |
| building, buildingpart | footprints with OSM name, building, building:levels, roof:*, colour, material | pearl:height, pearl:min_height, pearl:roof_height (m) |
| skyline | buildings >= 90 m outside the detail zone (West Bay, Lusail) | as building |
| tree, signal, lamp, point | natural=tree, traffic_signals, street_lamp, crossings, stops, POIs | |
| place | district labels; synthetic ones carry osm=synthetic and pearl:inferred | |
Kept OSM tags include highway, name, name:en, name:ar, ref, lanes, lanes:forward/backward, turn:lanes*, junction, bridge, tunnel, layer, sidewalk*, footway, crossing, maxspeed, surface, service, access, destination*. Dropped: source, notes, contact, wiki ids, opening hours, other-language names.
Way.id is the OSM id; tag `osm` = node, way, relation or synthetic (land polygons 1..n, synthetic places 900000+).

Width defaults when OSM has no `width`: lanes x lane width (motorway 3.65, trunk 3.6, primary 3.5, secondary 3.4, tertiary 3.3, residential 3.1, service 2.9, living_street 2.8 m). Lanes default to 1 per direction (2 for motorway/trunk/primary/secondary), parking aisles 1-2. Heights: `height`, else levels x 3.4 + 1 m, else by building type (apartments 24 m, hotel 30, villa 8, default 10).

## Detail zone
Box x -4200..2600, z -3300..2300. Land faces touching the box frame are mainland (Lusail north, Katara/Legtaifiya south, 9.7 km2); their detail is kept only within 1.1 km of the Pearl interchange on Lusail Expressway (-2780, -330). The Pearl and Gewan Island (6.8 km2 together, causeway-linked) are kept whole. Mainland land polygons are still emitted in full inside the box so the horizon is land, not sea.

## District centres (x, z)
| district | x | z | source |
| --- | ---: | ---: | --- |
| Abraj Quartier (entrance, gateway towers) | -1527 | -267 | OSM place |
| Porto Arabia | -982 | -46 | OSM place |
| Marsa Arabia | -603 | 69 | area centroid |
| Qanat Quartier | -517 | -851 | OSM place |
| Costa Malaz / Marsa Malaz (Kempinski) | -36 | -675 | OSM place |
| Medina Centrale | 139 | 203 | area centroid |
| Viva Bahriya | 724 | 324 | OSM place |
| Gewan Island (crystal lagoon) | -1330 | -620 | inferred from footprints |
| Katara (mainland) | -2523 | 1017 | OSM place |
Landmarks: Abraj Bay Towers 1-4 (170 m) at (-1552,-343) to (-1109,-522); Hilton Doha The Pearl (150 m) at (-1020,-539); gateway towers flanking Pearl Boulevard (120 m) at (-1686,-302) and (-1701,-149); Porto Arabia towers (110 m) round (-1100, 200); Giardino Mall (454,-215).

## Lane examples
- Pearl Boulevard eastbound 151542340: secondary, oneway, 2 lanes, 6.8 m, (-2090,-322) to (-1739,-228), meets 151542337 at an exact shared vertex. Westbound is the separate carriageway 151542341/162348035, north of it (right-hand traffic).
- Pearl Boulevard 563391868 at the interchange: 3 lanes, 10.2 m, 80 km/h, turn:lanes through|through|slight_right.
- Abraj roundabout 120453639: secondary, junction=roundabout, 3 lanes, 10.2 m, 50 km/h; part 151530852 is bridge=yes layer=1.
- Link 162348041: 2 lanes, turn:lanes left;through|through;right.
- Qanat Quartier Drive 256498977: residential, two-way, 2 x 3.1 m.
- Street 100 1034270119: tertiary, 4 lanes, 13.2 m.
- Tunnels: 18 road ways (for example First Street 321115328, layer -1, 2 lanes); bridges: 44 road ways.

## Recommended spawns (x, z, yaw; yaw 0 = north, positive to the right)
- **03 at 53:20, Abraj bridge**: x=-1815.4, z=-243.8, yaw=1.805 (103.4 deg, east-south-east). Pearl Boulevard eastbound (way 151542340), right lane (1.7 m right of the centreline), about 120 m before the two 120 m gateway towers and the cable-stayed footbridge between them. Matches the frame: towers either side, cables across the carriageway, right-hand lawn.
- **01 at 04:50, Qanat Quartier**: x=-714.8, z=-558.0, yaw=1.429 (81.9 deg, east). Qanat Quartier Drive (way 256498977), eastbound lane (1.55 m right of centre), Mercato and Teatro Palazzo facades on the left, green strip with palms towards Pearl Boulevard on the right, bend ahead. *Inferred*: the frame shows no sign; the match rests on the facade colours, the left-side parking under trees, the parkland on the right and the left-hand bend. Check against the 01 drive before final capture.

## Stats (this build)
6676 ways, 54.9k points, 1.66 MB. land 21 (16.5 km2 in box, largest ring 749 vertices), water 122, beach 36, area 665, plaza 3, road 1855 (155.7 km; 655 named, 864 oneway, 446 with lanes, 60 with turn:lanes, 75 roundabout ways, 44 bridges, 18 tunnels), path 1173 (86 crossings, 54 bridges), barrier 73, building 1084 (658 with height or levels, 133 named), buildingpart 16, skyline 115 (to 301 m), tree 168, signal 24, lamp 5, point 1092 (446 crossing nodes), place 12.

## Caveats
- OSM is thin on street furniture here: only 5 street lamps, 24 signals and 168 single trees are mapped. Place lamps and trees procedurally along roads and paths; use mapped ones as anchors.
- Sidewalks are mostly implicit (10 roads carry sidewalk tags, 2 sidewalk ways). Infer from road class.
- 426 buildings have no height or levels; their height is a type default.
- One building ring fails shapely validity after simplification (self-touching); renderers should tolerate it.
- Elevation is not in the file. Use bridge, tunnel and layer tags.
- Pearl Boulevard eastbound at Abraj is tagged 2 lanes in OSM; the 03 frame shows 2 lanes at that point.
