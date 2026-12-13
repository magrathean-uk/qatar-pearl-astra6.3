# Pool fence (Drive 23)

`src/PoolFence.hpp`, `pearl::poolfence::build(Scene&, const MapData&)`, header only, portable C++20. Called once from Landmarks.cpp. No other public API.

## What it builds
The green privacy screen round the Beach Centrale pool (OSM park 1033522181, right of eastbound Pearl Boulevard), in the `pearl::poolsite` frame (u down the Boulevard, v into the park).

- Fence centreline is `poolsite::rim`: the front run at v -12 from u -39 to +52, the east side at u 52 and the curved rear line. Fabric 2.1 m over the deck (+.11), dark green square steel posts through it at 1.5 to 1.85 m (each run divided evenly, target 1.65 m).
- Fabric bay: lime at the top fading to a deeper lime-olive at the foot, darker hems, top rail, pool-side tension rail and bottom rail. Bays in front of the hut (u -37..-27) and the main building (u 38..52, east side) carry an olive instance tint; every bay has a small deterministic brightness jitter.
- Warm stucco piers with stone plinth and coping on all 19 rim vertices, square to the corner bisector, set 8 cm in.
- Entrance by the small hut: closed double hinged gate across u -32..-28 on a warm masonry sill at the deck edge (top +.10 over the deck). Dark green tube frame, kick plates, braces from hinge foot to latch head, two iron hinges and straps per leaf, lock case, handle, drop bolt with guides and a keeper in the sill. Both leaves are shut.
- Nothing crosses the rigid roof footprints (hut u -37..-27 v -10.5..-5.4, main u 38..50 v -10.5..18).

## Instancing and LOD
Eleven meshes, about 98 KB (ceiling 295,000 B): bay x3, post x2, pier x3, gate x3. 160 bays, 140 posts, 19 piers, 1 gate, 820 instances. Bays are one unit-length mesh scaled along x per instance; posts and piers are unscaled.

| piece | near | mid | far |
|---|---|---|---|
| bay | 0-55 m | 55-220 m | 220-1600 m |
| post | 0-55 m | 55-220 m | none |
| pier | 0-80 m | 80-400 m | 400-1600 m |
| gate | 0-70 m | 70-300 m | 300-1600 m |

## Collision
21 `RoadBarrier` faces, one per run: the rim edges with the front edge split at the gate. Top at deck + 2.1 (2.21), lower edge -0.06 (the grass return). They form one closed ring on the rim, so every joint is shared and there are no free wall ends. Nothing is added on pavements or roads.

## Fails closed
`build` adds nothing (no meshes, instances or faces) unless `poolsite::valid(map)` holds.

## Check
`tests/check-poolfence.sh` (Linux lane). It proves: empty or altered controls add nothing; byte ceiling; triangle lists, unit normals, no atlas materials; contiguous LOD bands for every placement; bay spacing and full ring coverage; plan footprint of every drawn edge within 0.31 m outside and 0.40 m inside the rim, clear of both roofs and at least 2.27 m from every footway and road edge near the site; a continuous near-band raster along the ring; the gate closed across the opening with sill and hardware; the wall ring on the rim; and, through `BarrierContact.hpp` (the code Motion uses), no contact for a Land Cruiser body anywhere on the carriageway or footways, contact on all 91 front approaches including the gate, and contact from the pool side at the rear.

Caveats: the fabric is opaque Cloth (no alpha in the contract), so "transparent-ish" is carried by the tint gradient and the olive tint where buildings stand behind. Ground under the fence is owned elsewhere; the posts and piers sink 0.2 m below the deck so they meet the grass return.
