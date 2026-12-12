# Roads layer (src/Roads.cpp, src/Roads.hpp)

Owner: Roads worker. Builds every `pearl=road` way in assets/pearl.map (1855 ways, 155.7 km, service roads included) into drivable surface, kerbs, implicit pavement, markings, bridges and tunnels. Portable C++20; depends on Pearl.hpp, World.hpp, MotionRoad.hpp, Geo.hpp (triangulation) only.

## API
- `buildRoads(Scene&, const MapData&)` (World.hpp): appends meshes and instances, never edits existing entries. About 140 ms on Apple Silicon -O2.
- `buildRoadsStats(Scene&, const MapData&)` (Roads.hpp): same, returns counts, bytes and notes.
- `RoadFootprint(map)` (Roads.hpp): `onCarriageway(x,z,y)`, `onPaved(x,z,margin)`, `inTrench(x,z)` so Terrain, Landscape and StreetLife can keep plants, lamps and grass off the road and open tunnel trenches.

## Authority and levels
- Width, lanes, lane offsets and deck height come from MotionRoad.hpp (`roadWidth`, `laneWidth`, `lanesPerDirection`, `laneOffset`, `wayHeight`), so the drawn deck is the driven deck. Centreline samples every 7 m: 99.86% covered, 99.8% within 6 cm of `wayHeight` (misses are at clamped acute merges on the mainland interchange).
- Road 0.000 (graded on bridges and tunnels), markings +0.010 along the surface normal, decals +0.005 (reverse-Z Depth32Float keeps these clean to the band limits), kerb face 0.12 m, kerb top 0.124, pavement rising 1.5% away from the road. Pavement outer edge drops to 0.25 m below the deck so it meets Terrain's ground at -0.105/-0.055 without a gap.

## Geometry
- Ways are split at junction nodes (3+ branches on exact shared vertices) and joined through 2-branch nodes into chains; width changes taper over 12 m.
- Junctions: each arm is trimmed back to where its kerb line meets its neighbour's plus a class fillet (service 3 m, residential 4.5 m, tertiary/secondary 7 m, primary 9 m, roundabout 5 m). The junction patch is one triangulated polygon made of the arm end sections and Bezier corner fillets, so the surface is seamless, has no kerb or line across any opening and no overlap with the ribbons. Corner kerbs and pavement follow the fillets. Arms too short for the radius are clamped (739 arms, mostly mainland interchange slips).
- Surface: 7 columns across (dusty gutters, darker wheel paths), world-planar UV at 0.25 tile/m so ribbons and patches tile continuously, low-frequency tint drift for old and new lay. Repair patches and manhole covers as near-band decals.
- Kerbs: Stone, 0.24 m wide, UV 1 tile per metre along the kerb (joints from the slab texture). Black and white 1 m painted blocks within 16 m of marked crossings on residential and tertiary roads (Street 201) and round roundabout islands.
- Pavement: residential/tertiary 2.4 m terracotta pavers, boulevards (rank <= secondary) 1.6 m grey verge strip, service 1.5 m (none on parking aisles and driveways), none on motorway/trunk. Honours sidewalk=no/left/right/separate. Each vertex probes the carriageway grid and shrinks the pavement or drops the kerb so nothing is laid over another road, a junction or a median gap (height aware, so bridges keep their own).
- Bridges (44 ways): kerbed footway, cream parapet wall 0.92 m with a white rail on posts every 2.4 m (01_0302), outer fascia and soffit 0.95 m under the deck, piers every 28 m where the deck is above 3.2 m.
- Tunnels (17 ways, 18 in OSM; one is a building passage): concrete retaining walls to +0.9 m beside the open trench, cut-and-cover roof (soffit -0.5, top -0.02) where the road is 4.6 m down or more, portal headwalls at each transition.
- Roundabouts: 60 islands from grouped `junction=roundabout` ways with black and white kerb, cobble apron and raised grass; tiny ones become a painted disc. The ring's inner edge gets no kerb of its own.

## Markings (RoadMark, white 0.93)
- Two-way: short dashes 1.5/5 m on residential (Qanat), 3/6 m on tertiary, double solid on multi-lane secondary and above. Lane lines 3/9 m. Edge lines on secondary and above; the travel-right edge of one-way boulevards is dotted 0.3/0.9 m as in 03_3200.
- Lines are emitted only on the trimmed ribbons, so none run through junctions or level links.
- Crossings: 78 marked crossings matched from crossing nodes and `footway=crossing` paths (crossing 2621574361 on Street 201 included). Zebra bars 0.5 m on 1 m pitch, 3 m long. On residential and tertiary roads the centre line becomes a zigzag and the kerb edges get 1 m broken blocks for 13 m each side. `traffic_calming=table` crossings get yellow ramp triangles (flat, see constraints).
- Turn arrows from `turn:lanes`, `turn:lanes:forward/backward` (150 arrow sets): through, left, right, slight and merge, combined per lane, at 14 m and 48 m before the junction end.
- Give way: double dashed transverse line plus triangle on minor arms entering a roundabout or a higher class road (761).
- Speed bumps: yellow and black 7 cm humps for any `traffic_calming` bump/hump node. The current map has none outside crossing tables.

## Chunks, LOD, budget (real map)
- Detail: 120 m chunks, 0-1100 m. Markings: 120 m chunks, 0-650 m. Decals (patches, grates, covers): 0-260 m. Far LOD: 480 m chunks, 1012-9000 m, plain 3-column ribbons and junction patches, no kerbs.
- 1542 meshes and instances, 1.50 M vertices, 1.27 M triangles, 83.0 MB (surface 67.6, markings and decals 9.6, far 5.8). Vertex positions are chunk-local; normals unit; winding CCW from outside; every mesh passes Geo::validate.

## Integration constraints
- Terrain must not draw ground over `RoadFootprint::inTrench` (open tunnel ramps dive to -6 m) and should keep its grass under pavement at or below -0.055.
- `wayHeight` drops every bridge way to 0 at both ends, so multi-part bridges (Abraj roundabout part 151530852) dip at the joints. Roads follows it so cars do not float; fixing it belongs in MotionRoad.hpp.
- Crossing tables and bumps are not raised: Motion has no bump height. A raised table needs a height term in MotionRoad first.
- Pearl Boulevard eastbound east of the Abraj towers: a bridge ramp (per `wayHeight`) passes over the boulevard only 0.06 m clear of the deck soffit near -1271,-207 (test prints it). Needs a MotionRoad height or layer rule for that bridge; Roads cannot raise it on its own without breaking driving.
- Piers are skipped wherever their footprint would land on a road below.
- Junctions are flat at the mean arm height. Arms meeting at very different deck heights (none on the island) would show a step.
- Landscape and StreetLife: place lamps, signs, bins at kerb offset hw + 0.24 + pavement/2; `RoadFootprint::onPaved` answers whether a spot is paved.

## Checks
tests/check-roads.sh (lane test): builds the real map, validates every mesh, upward asphalt normals, centreline coverage and deck height against MotionRoad, markings 4-30 mm above the deck, budget < 95 MB, Street 201 start, crossing 2621574361 zebra and black and white kerbs, bridge 256498981 parapet and rail (deck 1.0 m mid span), Abraj start and lane lines, all nine spawns on asphalt, footprint queries. `ROADS_PPM=<dir>` writes top-down views of both sites.
