# Shared engine interface
C++23, namespace pearl. Public data contracts in src/Pearl.hpp. Units metres. Right handed, +x east, +y up, +z south. Origin 51.5500 E, 25.3700 N. Plane y=0 street, water y=-1.50. All planar geometry in x,z (not x,y). Yaw zero north (-z), positive to right, in radians. A heading-aligned model faces -z, +x is vehicle right. Rigid positive yaw maps local (x,y,z) to (x*cos - z*sin, y, x*sin + z*cos).
Vertex pos in local metres, normal normalised, UV in texture tiles, c is sRGB 0-1 tint. Materials in Material enum. Mesh grouped by object archetype or spatial chunks ~80m across for culling, always triangle list, indices local, CCW outside, two sided rendering with known normals. Static Scene objects reference Mesh array indices; typical repeating architecture, plants, lamps and parked cars must instance rather than duplicate. Instance nearD/farD are viewing-distance bands from camera to bounding centre, renderer includes radius in frustum tests. Never duplicate detail over whole city. Target <300 MB of static geometry, <2000 visible batches, <=2M triangles in typical frame after culling. Use additional transforms in Frame.dynamic, replacing all dynamic instances each frame. Shared mesh buffers uploaded once.
All public angles radians, FOV vertical, camera pitch positive up. Positive roll lowers the right-hand side, as in Motion.hpp. Transform in roll, pitch, yaw order. Time seconds. No external runtime installs. Procedural noise deterministic. Every asset path relative to resources folder. No absolute paths in binaries. MapData ways are consecutive polylines and polygons (no repeated closing vertex), closed=true for rings, along-way order retained, one-way -1 reversed by extractor and tagged yes. For node use single point. Filtering by tag with way.get("name") returns empty if missing. Elevation inferred separately. Roads share exact mapped nodes at junctions.

Solid clipped hedge vertices use Leaves with U in [0,1] and V = −65536 on all corners of a triangle. The separate atlas tips keep their existing UVs. See [Hedge.md](Hedge.md).

## World layers
World.hpp declares the world build order. WorldBuild.hpp runs Terrain, Roads, Districts, Landmarks and Landscape side by side, so none of these five may read the scene of another or share changing state with it; StreetLife comes last and may. Terrain owns base land, sea, beaches, shore, ground landuse and grass polygons. Roads own all paving, markings, adjoining pavement, ramps and road bridges including Abraj road deck. Districts own procedurally detailed real building footprints, excluding footprints agreed with Landmarks. Landmarks own signature buildings, the two entrance towers and their pedestrian cable bridge. Landscape owns foliage, roadside trees, palms, hedges, street lamps and benches. StreetLife owns moving pedestrians, road signs, bus shelters, yachts, port pontoons and decorations. Vehicle owner creates LC300 cockpit, moving and parked car models and returns IDs via Fleet, renders player and traffic via drawVehicles. Local camera eye at (-0.365,1.635,0.08) from car centre ground or adjusted if coordinated. Environment sim passes Frame.sun as direction towards sun.

Textures at assets/textures/. Albedo+normals for Stucco, Concrete, Pavers, Stone, Sand, Asphalt, Grass, Bark, Wood and Tile will be divided by approximate mean albedo in shader for tinting. Use vertex tints to indicate desired final colour. Atlas conventions outside these materials:
* Facade with u in [0,1] v [0,1] selects one of 4 interior panes. U increasing to right, V increasing downwards from top edge. Upper-left residential light ivory curtains, upper-right residential Venetian blind, lower-left café through glass, lower-right boutique. Use UVs inset .006 from exact quadrant. Tint around .95. Only apply to actual inset glass panels on near and mid levels. Use ordinary Glass for normal windows.
* Leaves with u in [2,3], v [0,1] selects alpha-tested branch texture atlas, same orientation, U = 2 + atlas U. Upper-left date palm feather frond, top-right ficus twig, lower-left sidra twig, lower-right hedge. Root centred at bottom of quadrant; top/pinnae face towards top. Use inset .005 margins. Tint near white. Ordinary solid Leaves (untextured) MUST have u in [0,1] or >= 4 on the whole primitive to prevent accidental cutouts.
* Sign is normally an untextured surface. Signs using the legible artwork have U in [2,3], V in [0,1], top left at (2,0), like the leaf atlas. File assets/textures/Sign.png. Keep untextured Sign U in [0,1] or >=4 for the whole primitive to prevent incorrect mapping. Geo.box UVs can exceed these ranges, use Metal, Paint, Interior, etc. where appropriate.
* Metal with both UVs fixed at (1784, −1784) selects aged bronze. Reserve the pair for the two levels of the St Regis falcon. Its polished eye is selected by the casting colour. Other metal keeps its usual finish.

## Solid pieces
The layer that places a solid piece within reach of a car also supplies its contact, in the same function that places the mesh, or names the piece as open to the car in its own note. Nothing else in the engine knows that a piece is there. Within reach means less than about 6 m from a carriageway edge, or anywhere on a forecourt, court or island that a car can drive on.

* Walls, plinths and anything longer than about 2 m: vertical faces in `Scene::barriers`.
* Posts, bollards, urns and slender piers: a base point, radius and height in `Scene::rounds`.
* [SolidShapes.hpp](../src/SolidShapes.hpp) writes both. Landscape and Signs publish their own lists. A mapped building, wall, shore, tree, lamp or bollard is solid already, on the mapped line and not on the drawn one.
* The car steps over a top lower than 0.25 m and passes under a lower edge above 1.95 m.
* Keep contact at least 0.5 m clear of every mapped lane and junction connector. Motion drops a round that reaches into one. It does not check a face.
* Traffic ignores all of it. Contact never changes what is drawn.

`tests/check-solids.sh` holds these rules and lists the near-road pieces that still have no contact, by feature. See [Fixtures.md](Fixtures.md).

Cabin and body work share the vehicle coordinate frame. The cockpit and steering wheel are defined in src/VehiclesCockpit.inl, included within the vehicles namespace in Vehicles.cpp. The origin of the view and vehicle dynamics stays fixed. Reserve only the actual reflective face triangles of the cockpit's three mirrors as Chrome with V in [0,1] from top to bottom. Assign U from left to right as viewed from the seat. Use [2048,2049] on the left door, [2050,2051] on the right door, [2052,2053] on the centre rear view. Ordinary continental chrome, exterior mirrors, lamps, frames and backs keep regular UVs. A renderer without cabin reflection support treats the surfaces as chrome.

## Reserved UV ranges
The shader treats these ranges as special. A new range is added here before it is used.

| Material | U range | V range | Meaning | Owning header |
| --- | --- | --- | --- | --- |
| Leaves | [0, 1] | [0, 1] | Solid leaf. Above a 3 m crown the breeze moves it more as V rises | `src/Breeze.metal.h` |
| Leaves | [2, 3] | [0, 1] | Branch atlas with alpha cutout. The cutout tests U only | `src/Pearl.metal`, `src/Breeze.metal.h` |
| Leaves | [0, 1] | −65536, accepted in (−66000, −65000) | Clipped hedge and topiary leaf tile | `src/Hedge.metal.h` |
| Leaves | [0, 1], written as 0.5 | −24576, accepted in (−25000, −24000) | Hanging basket flowers | `src/EastBaskets.hpp`, test in `src/Pearl.metal` |
| Leaves | exactly 0.1, 0.5 or 0.9 | exactly −8192 or −16384 | Red or yellow petals. The vertex stage restores the plain V | `src/PetalLight.metal.h` |
| Sign | [2, 3] | [0, 1] | Sign atlas. The shader tests U only | `src/SignsAtlas.hpp`, test in `src/Pearl.metal` |
| Facade | [0, 1] | [0, 1] | Interior pane atlas | `src/Pearl.metal` |
| Facade | [0, 1] | [0.5, 1] | Shop room, only on instances that carry a room number | `src/Merchants.metal.h` |
| Stone | any | [0, 0.225] | Kerb joints and dirt, only below 0.38 m | `src/Pearl.metal` |
| Bark | [63.5, 128.5) | (−4, 96) | Date palm trunk: 64 + 4 × slot + taper U, 16 slots. V is metres up the trunk | `src/DateTrunk.metal.h` |
| Metal | 1784 ± 0.012 | −1784 ± 0.012 | Aged bronze | `src/RegisMonuments.hpp`, test in `src/Pearl.metal` |
| Metal | (6143, 6145) | −6152, −6160 or −6168, each ± 1 | Cast iron grate, manhole or hatch | `src/RoadIron.metal.h` |
| Glass | [1024, 1025], [1026, 1027], [1028, 1029] | [0, 1] | Land Cruiser windscreen, side glass, backlight | `src/PassengerGlass.metal.h` |
| Glass, Lamp | [−37, −31] | [−0.08, 0.08] | Packed WebGPU cockpit displays only. U is local X plus −32 for the instruments or −36 for the map. V is local height in metres. | `web/Bridge.cpp`, `web/shaders/instruments.wgsl` |
| Glass | [1040, 1104] | [0, 1] | Traffic and parked car glass: 1040 + 2 × (style × 4 + pane) + pane U | `src/TrafficGlass.metal.h` |
| Glass | 1024 and above | any | Left out of the night window and pane history paths | `src/Night.metal.h`, `src/Pearl.metal` |
| Chrome | [2048, 2049], [2050, 2051], [2052, 2053] | [0, 1] | Left, right and centre cabin mirrors | `src/RenderScene.hpp`, test in `src/Pearl.metal` |
| Paint | [3296, 3297.5] | (−3492, −3300] | Medina pool spray | `src/MedinaSpray.metal.h` |
| Paint | [3298, 3299.5] | (−3492, −3300] | Medina Centrale splash court | `src/MedinaSpray.metal.h` |
| Paint | [3300, 3302.25] | (−3492, −3300] | Clock basin, Porto Arabia entrance, Viva Bahriya and Floresta spray | `src/MedinaSpray.metal.h` |
| Paint | [3304, 3309) | (−3492, −3300] | Drive 23 pool slides | `src/MedinaSpray.metal.h` |
| Water | [−20480.25, −20476] | [20479.75, 20488.25] | Beach Centrale pool: depth in U, distance to the wall in V | `src/PoolLight.metal.h` |
