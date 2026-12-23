# Pool slides (Drive 23, Beach Centrale)

`src/PoolSlides.hpp` builds the slide play structure in the shallow splash zone of
the outdoor pool behind the green fence in OSM park 1033522181, right of eastbound
Pearl Boulevard. Original procedural geometry; the reference photos were used for
proportions, colours and layout only. No people, mascots, signs or lettering.

## API

```cpp
#include "PoolSlides.hpp"
pearl::poolslides::build(scene, map);   // Landmarks.cpp, once
```

- Header only, C++23, depends on `Pearl.hpp` and `PoolSite.hpp` (survey frame).
- Fails closed: adds nothing unless `poolsite::valid(map)` passes (all eight map
  controls present once, unchanged, with their role tags), the plan is complete and
  every band is complete and inside the byte cap.
- Appends 3 meshes and 3 instances (near 0-95 m, mid 95-320 m, far 320-1600 m), each
  at the surveyed tank centre x=1068.82, z=-28.99, y=0, yaw atan2(sinA,cosA)
  (+41.8 degrees). Mesh coordinates are venue local (u, y, v); the instance yaw maps
  them onto `poolsite::world`. Existing meshes and objects are untouched.
- Materials: Paint (troughs, decks, stairs, parrots), Metal (frame, rails, tank),
  Cloth (canopies), Concrete (near-band footing pads). No reserved UV pairs.

## Budget (measured on Linux, pearl-slidefaces, after shared bounds)

| band | verts | tris | bytes |
|---|---|---|---|
| near | 11,520 | 11,896 | 695,712 |
| mid | 4,080 | 3,872 | 242,304 |
| far | 1,330 | 1,130 | 77,400 |
| total | | | 1,015,416 |

Vertex counts include the unindexed extrema `pooldetail::shareBounds` appends (2 near,
4 mid, 5 far). Target 1.04 MB met, cap 1,104,000 B. Integrated Landmarks measured at
39,271,632 B, inside its 40,000,000 B cap. Terrain and Landscape are not touched.

## Survey based (G's measurements, `PoolSite.hpp`, poolPlan30)

- Frame: u down the Boulevard, v into the park, origin the dark tank centre.
- Tank rim 10.05 m over (0,0); amber canopy peak (-4.9, 8.02, 2.4).
- Street-side red loop at the surveyed pipe u=1.3 (survey v=-5.6 lies outside the
  shallow zone, so the helix is pulled to v=-4.8 to keep every post in the water).
- Parrot finials topping out at 11.4 m.
- Footprint u -9.65..10.76, v -5.18..8.09 (allowed -10..11, -5.5..9.5); all post
  bases and pads inside the shallow water zone u -10..11, v -5..8.

## Inferred from Drive 23 crops and the 2022 photos

- Tower about 4 m square, decks at 2.0 (lime), 3.8 (turquoise), 5.4 (lime); square
  ring at 9.0 with emerald cage bars and two crossing hoops (apex 11.0) carrying
  the tipping bucket (radius 1.05 m, depth 1.4 m) on four hangers.
- West module under the amber canopy (deck 3.8, roofs at 5.5 turquoise and 7.0
  amber), east module (deck 3.4, coral roof 4.9), bridges between them.
- Chutes: east and west red/green loops (1.25 turns, R 1.2 m), fast red/green run
  down the +u flank off the top deck, orange/yellow run down the -u flank, yellow
  closed tube spur toward +u, blue twin chute into the pool from the low deck. All
  run out 0.25 m above the bed, 0.2 m over the water surface at +0.045.
- Green stairs from the pool to the low deck and inside the tower.
- Colours are muted vinyl/powder-coat tints, not saturated.

## Bounded geometry (runaway fix)

The first draft ran away to more than 17 GB: the loop chute's ease-out height was
computed from an arc length that already included the heights it was setting, so
the heights fed back to infinity, the path length became NaN and the post loop
`for(;;)` in `plan()` never reached its break while pushing posts. Now:

- `loop()` eases over the planar arc length measured first, clamped to [0,1], and
  rejects non-finite, zero or out-of-range input with an empty path.
- Every loop runs on an integer count clamped before the int cast (`steps()`,
  `kMaxSamples` 2048, `kMaxSpan` 64, `kMaxHolds` 64); there are no float-stepped
  or open `for(;;)` loops left.
- `resample`, `spline`, `pipe`, `bar`, `rail`, `stair` refuse empty, duplicate,
  non-finite or huge input. A non-usable chute path marks the plan broken.
- `Out` has a per-band ceiling of 20,000 vertices and 60,000 indices; past it, or
  on a bad index, the band is marked full and `build()` adds nothing.

## Shared bounds and faces

- `build()` runs `pooldetail::shareBounds` on the three bands, so every band has the
  same full-vertex box (y up to the 11.402 m crest vertex from the near band, even in
  the far band, which draws only up to the hoop apex). Drawn heights are therefore
  checked on indexed vertices only.
- Guard rails along adjacent deck edges and the bridges used to plant two identical
  posts on every shared corner (25 per band in near and mid), which Landmarks rejects
  as repeated triangles. `mesh()` now passes one list of planted rail posts to every
  `rail()` call and a post within 1 mm of one already standing is not built again.
  No face welding, no mesh-wide filter; every remaining post keeps its position.

## Check

`tests/check-poolslides.sh` (bash, C++23, -Wall -Wextra -Werror, _GLIBCXX_ASSERTIONS)
compiles `tests/PoolSlidesTest.cpp` with `src/Map.cpp` and runs it on
`assets/pearl.map` under `ulimit -v 1000000` and `timeout 40` where available.
It covers the map guard (empty, moved node, missing way), degenerate input to every
helper (NaN, infinity, 1e30, empty, duplicate points, bad steps, old draft loop
values), the vertex ceiling, band layout and contiguity, finite unit normals, frame
round trip, CCW winding against normals, index range, tints, materials, footprint,
top heights, tank rim and amber peak, byte and triangle budgets, the Landmarks cap,
deck corners on posts, loop arms on columns, chute starts on deck edges, run-outs in
the pool, no uphill, no span over 2.4 m, one post under every hold, 0.9 m vertical
clearance where chutes cross, and no post rising through another chute or deck.
Top height, tank rim and amber peak are read from indexed vertices; the full-vertex
boxes must match across both band changes, at most six vertices may be unindexed,
and no band may repeat a triangle by position (normals and UVs ignored, as
`tests/LandmarksTest.cpp` checks).

`tests/check-slidefaces.sh` builds and runs this check and `tests/LandmarksTest.cpp`,
each binary under `ulimit -v 1500000` and `timeout 90`.
