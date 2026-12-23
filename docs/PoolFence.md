# Pool fence (Drive 23)

`src/PoolFence.hpp`, `pearl::poolfence::build(Scene&, const MapData&)`, header only, portable C++23. Called once from Landmarks.cpp. No other public API.

## What it builds
The green privacy screen round the Beach Centrale pool (OSM park 1033522181, right of eastbound Pearl Boulevard), in the `pearl::poolsite` frame (u down the Boulevard, v into the park).

- Fence centreline is `poolsite::rim`: the front run at v -12 from u -39 to +52, the east side at u 52 and the curved rear line. Fabric 2.1 m over the deck (+.11), dark green square steel posts through it at 1.5 to 1.85 m (each run divided evenly, target 1.65 m).
- Fabric bay: lime at the top fading to a deeper lime-olive at the foot, darker hems, top rail, pool-side tension rail and bottom rail. Bays in front of the hut (u -37..-27) and the main building (u 38..52, east side) carry an olive instance tint; every bay has a small deterministic brightness jitter.
- Warm stucco piers with stone plinth and coping on all 19 rim vertices, square to the corner bisector, set 8 cm in.
- Entrance by the small hut: closed double hinged gate across u -32..-28 on a warm masonry sill at the deck edge (top +.10 over the deck). Dark green tube frame, kick plates, braces from hinge foot to latch head, two iron hinges and straps per leaf, lock case, handle, drop bolt with guides and a keeper in the sill. Both leaves are shut.
- Nothing crosses the rigid roof footprints (hut u -37..-27 v -10.5..-5.4, main u 38..50 v -10.5..18).

## Instancing and LOD
Eleven meshes, 98,904 B (ceiling 295,000 B): bay x3, post x2, pier x3, gate x3. 160 bays, 140 posts, 19 piers, 1 gate, 820 instances. Bays are one unit-length mesh scaled along x per instance; posts and piers are unscaled.

| piece | near | mid | far |
|---|---|---|---|
| bay | 0-55 m | 55-220 m | 220-1600 m |
| post | 0-55 m | 55-220 m | none |
| pier | 0-80 m | 80-400 m | 400-1600 m |
| gate | 0-70 m | 70-300 m | 300-1600 m |

### Shared LOD bounds
The renderer picks a band by the world centre of the mesh's local AABB (`render::bounds`, `render::place`). The variants of each piece have different extents (the near post has a cap and sleeve, the far bay no bottom rail), so before this they switched at different distances: a pop or a missing bay at each boundary, and `check-landmarks.sh` failed "LOD bounds mismatch".

`src/PoolDetail.hpp`, `pearl::pooldetail::shareBounds(Scene&, const uint32_t* first, const uint32_t* last)` (or `shareBounds(scene, ids)` for a plain array), gives every mesh in the set the union AABB. For each of the six extremes a mesh does not reach it appends one unindexed vertex at the position of the real vertex that does, with the normal, UV, colour and material of the mesh's own extreme vertex on that side. No index, triangle or existing vertex changes, so the drawn shape, smoothing and colour are as before; the material set, `render::bounds` box and water flags are kept. Idempotent, at most six vertices a mesh; here 17 vertices (816 B) over the eleven meshes.

Calling it for another set (slides, any piece with LOD variants):
1. Add every variant with `scene.add` into a `uint32_t ids[N]`, near first, all in the same local frame (same origin; the instances differ only in mesh and band).
2. After the last add and before any `bounds` is taken, call `pooldetail::shareBounds(scene, ids)`; for a variable count use `shareBounds(scene, v.data(), v.data()+v.size())`.
3. Place each variant with the same `p`, `yaw`, `scale` and `pitch/roll`, contiguous bands, in order near to far. A set whose variants are placed differently is not one set.
4. Do not edit vertices of those meshes afterwards; re-call the helper if you must.

## Collision
21 `RoadBarrier` faces, one per run: the rim edges with the front edge split at the gate. Top at deck + 2.1 (2.21), lower edge -0.06 (the grass return). They form one closed ring on the rim, so every joint is shared and there are no free wall ends. Nothing is added on pavements or roads.

## Fails closed
`build` adds nothing (no meshes, instances or faces) unless `poolsite::valid(map)` holds.

## Check
`tests/check-poolfence.sh` (Linux lane). It proves: empty or altered controls add nothing; byte ceiling; triangle lists, unit normals, no atlas materials; contiguous LOD bands for every placement; through `render::bounds`/`render::place`, identical world centres and contiguous start/end for all 500 transitions and exactly one band drawn on both sides of every boundary; the shared-bounds helper keeps indices, real vertices and materials, appends only real variant positions, gives identical local min/max, is idempotent, and a raw (unshared) set fails the centre check; bay spacing and full ring coverage; plan footprint of every drawn edge within 0.31 m outside and 0.40 m inside the rim, clear of both roofs and at least 2.27 m from every footway and road edge near the site; a continuous near-band raster along the ring; the gate closed across the opening with sill and hardware; the wall ring on the rim; and, through `BarrierContact.hpp` (the code Motion uses), no contact for a Land Cruiser body anywhere on the carriageway or footways, contact on all 91 front approaches including the gate, and contact from the pool side at the rear.

Caveats: the fabric is opaque Cloth (no alpha in the contract), so "transparent-ish" is carried by the tint gradient and the olive tint where buildings stand behind. Ground under the fence is owned elsewhere; the posts and piers sink 0.2 m below the deck so they meet the grass return.
