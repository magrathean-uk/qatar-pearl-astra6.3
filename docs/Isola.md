# Isola Dana and Ras Saihan

The survey box ended at x = 2600, which cut off the eastern tip of The Pearl. The Ras Saihan causeway bridge stopped over the water at x = 2326 and the tip was clipped into frame-touching land slivers. Terrain classed those slivers as mainland and pushed their frame edges 6 km east as far ground.

## Change

- `tools/survey.py`: `MAIN` reaches x = 3600. `LEGACY_MAIN` keeps the old 2600 crop. The extractor runs both boxes over the same collected OSM data (tags are copied per run). Within each kind, ways the legacy crop emits come first in id order, which reproduces the earlier per-kind indices exactly. Ways that only the wider box adds come after them, also in id order. The report gains `beyond_legacy`.
- `assets/pearl.map`: regenerated from the 11 Dec Geofabrik GCC extract (`pearl-wide.osm.pbf`). 6676 to 6712 ways. Imagery and registered geometry elsewhere are unchanged.
- `src/Terrain.cpp`: `kBoxX1` = 3600, so the sea grid covers the tip and the open sea starts at the new edge.

## Map delta

| Kind | Before | After | Appended at the end of the kind |
| --- | ---: | ---: | --- |
| land | 21 | 19 | none; faces 18 and 19 completed, slivers 20 and 21 merged |
| water | 122 | 124 | 876260659, 876260666 |
| beach | 36 | 45 | 151514600, 151523703, 151523705, 151523707, 151523709, 151523713, 151523715, 151523716, 151523717 |
| area | 665 | 666 | 1081419002 (Isola Dana landuse) |
| road | 1855 | 1866 | 151514601 (Ras Saihan), 151523681, 151523683, 151523685, 151523693, 151523694, 151523695, 151523696, 151523701, 151523702, 876260665 |
| barrier | 73 | 74 | 1252209063 (clipped at x = 3600) |
| building | 1084 | 1096 | 876260658, 876260660 to 876260664, 876260667 to 876260672 |
| point | 1092 | 1094 | 1643270449 (turning circle), 4773740635 (Isola Dana) |

Existing ways that changed in place:

- Land 18 is now the whole tip, 636 vertices, x 2340 to 3466, `pearl:mainland=no`. It was a 21-vertex sliver tagged mainland.
- Land 19 is the southern mainland edge piece at z = 2300, x 2232 to 3318, still mainland and still touching the south frame. It was a 5-vertex sliver at x = 2600.
- Area 1251924894 goes from 26 to 46 vertices.
- Road 251205915 (Ras Saihan bridge, layer 1) gains its east abutment at (2344.58, 1206.21) and is 118.0 m long.

Every other way keeps its index within its kind and its content, byte for byte. Absolute file indices shift where earlier kinds grew (water, beach, area), which is what the existing callers expect: they find ways by id or by kind at run time.

## Road

Ras Saihan runs from Pearl road 251205918 at (2229.64, 1232.03) over bridge 251205915 to (2344.58, 1206.21). From there way 151514601 continues 1926.8 m to the turning circle at (3266.99, -416.84). All eleven new roads join 151514601 at shared nodes. Every Isola road is tagged `access=private`, matching the gated island.

The bridge uses the generic deck profile in MotionRoad.hpp. The crest is about 3 m and both abutments are at grade. Mid-span is over the sea, and the road beyond is on dry ground with surface y = 0.

### First access junction

[Qatar Centre for GIS satellite imagery](https://services.gisqatar.org.qa/server/rest/services/Imagery/QatarSatelitte_WGS84/MapServer) shows a continuous curve past the spur to the first occupied islet. The source centreline also followed an area boundary at (2650.26, 968.44), making the road turn 76° and then 77° in 6.4 metres. The exporter omits just that vertex on 151514601, preserving the land polygon and the actual junction with 151523695. This reduces the maximum deflection of the road to 4.83°. The coverage date of this imagery is unknown. No imagery is embedded.

## Limits

- Motion's autopilot keeps to lanes from which it can drive on indefinitely. The Isola network is a dead-end tree with no U-turn at the turning circle, so traffic does not enter it, and an autopilot car placed there either drives out or holds. Drivers can continue by hand or use the [dedicated I drive](Causeway.md) to follow the approach and stop at the eastern tip.
- No new starts: the ten in `assets/spawns.txt` are unchanged and all on road.

## Checks

`tests/check-isola.sh` (lane test) builds `tests/IsolaTest.cpp` with Map, Terrain, Roads and Motion and checks the following:

- way count, east extent, per-kind counts, the appended tails, and sorted legacy prefixes
- the bridge-road joint, the turning circle and the Isola Dana label
- the tip land face is not mainland and no land touches x = 3600
- all nine new beaches draw as beach; open sea lies east of Isola; Ras Saihan is dry and the causeway span is over the sea
- graph reach with one-ways honoured: the Pearl Boulevard entry and the Qanat Quartier start reach the turning circle, which reaches Qanat in return, and every new road connects both ways
- all ten starts are on road
- a hands-on lane-following drive from 251205918 over the bridge to the turning circle with no hits or time off the road, plus a bounded autopilot run on Isola

`tests/DistrictsTest.cpp` expects 1222 building, part and skyline footprints, which is 1210 plus the 12 Isola buildings.

To regenerate the map, run `python -I tools/survey.py pearl-wide.osm.pbf assets/pearl.map report.json` with pyosmium and shapely. The report shows `"ways": 6712` and `"beyond_legacy": 38`.
