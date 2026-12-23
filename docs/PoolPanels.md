# Pool panels (Drive 23, Beach Centrale play tower dressing)

`src/PoolPanels.hpp` dresses the PoolSlides tower from a bare scaffold into the
fitted splash structure seen from Pearl Boulevard: dark green printed boards in a
steady rhythm under and along the decks, timber diagonal panels, rail net infills
on the top deck, a green square panel and round green and blue dials on the cage,
a green and timber tank board on both faces (Boulevard and pool) and fluted bronze
and green finials on the four ring corners. Original botanical artwork built as
thin geometric layers (palms, foliage masses, orange flowers, gold bands). No text,
signage, characters, pasted images or atlas use.

References: aquaDay31 build stills (flumes, opening), park31 ref-0 and ref-2,
eastCircle26 frames Q_9114, Q_9124, Q_9132. Used for layout, rhythm and colour only.

## API

```cpp
#include "PoolPanels.hpp"
pearl::poolslides::build(scene, map);   // existing
pearl::poolpanels::build(scene, map);   // Landmarks.cpp, right after it
```

- Header only, C++23. Depends on `Pearl.hpp`, `PoolSite.hpp`, `PoolDetail.hpp`
  and reads (never edits) the `PoolSlides.hpp` setout: deck levels, ring, tank,
  hoops, plan.
- Fails closed: nothing unless `poolsite::valid(map)` passes (same gate as
  PoolSlides), `detail::mount()` confirms the PoolSlides tower is still the
  u,v -2..2 deck stack at 2.0/3.8/5.4 with the ring at 9.0, the layout is within
  150 placements and every band is complete and inside 355,000 bytes.
- Appends 3 meshes and 3 instances (near 0-95 m, mid 95-320 m, far 320-1600 m) at
  the surveyed tank centre, same origin and yaw as PoolSlides. Bands share one
  bounding centre via `pooldetail::shareBounds`. Existing meshes and objects
  are untouched. Does not need the slide meshes themselves, only their plan.
- Materials: Paint (boards, prints, timber, dial faces, leaves), Metal (net
  frames, brackets, dial rims, finial vases), Cloth (rope net). UVs in [0,1];
  no reserved pairs.

## Layout (venue frame, metres from the tank centre)

| row | y | faces | notes |
|---|---|---|---|
| skirt | 0.30-1.80 | S, E, W (3 boards), N (2) | hung from the low deck slab; N stair side open |
| low deck | 2.06-2.94 | S (timber X in the middle), E, W | N left open for twin chutes and stair |
| mid deck | 3.86-4.74 | S (2), N (timber X middle), E (2), W (2) | loop entry and both bridges open |
| top deck | 5.46-6.34 | rail net infills S, N, W (3), E (2) | fast run gap open |
| cage | 6.45-7.96 | S, N square panel; dials u +-1.45 at 7.0 | outside cage bars |
| tank | 7.98-10.25 (+crown to 10.62) | S, N tank boards | clamped to the ring bar |
| ring corners | 9.04-9.95 | 4 fluted finials | seated on the ring |

Rail rows sit between the internal stair stringers (|u| or |v| <= 1.9225) and the
rail bars (1.975..2.025): board 1.925-1.94, print layers at 1.952, 1.963, 1.971.
Cage and tank pieces sit outside the cage, ring and hoop ends: 2.085-2.135.

Mounting: every board, net, square panel and dial has at least one bracket that
reaches into PoolSlides structure: mid-rail clips (deck +0.5), slab hangers into
the low deck, clips onto the near-band cage bars (u +-0.4, +-1.2), clamps onto the
ring bar for the tank boards. Finials are seated in the ring corners. Brackets are
drawn in the near band only (4 cm parts are sub-pixel past 95 m).

## Budget (Linux, pearl-poolpanels)

| band | verts | tris | bytes |
|---|---|---|---|
| near | 4,178 | 2,454 | 229,992 |
| mid | 1,204 | 612 | 65,136 |
| far | 264 | 123 | 14,148 |
| total | | | 309,276 (cap 355,000) |

144 placements (52 pieces, 92 brackets), cap 150. Landmarks with panels after
poolclub and no slides: 38,565,492 B; adding PoolSlides' 1,038,888 B gives about
39.6 MB, inside the 40,000,000 B cap.

## Check

`tests/check-poolpanels.sh` (bash, C++23, -Wall -Wextra -Werror,
_GLIBCXX_ASSERTIONS, ulimit -v 1800000, timeout 90) builds `tests/PoolPanelsTest.cpp`
with `src/Map.cpp` and runs it on `assets/pearl.map`. It covers the gate (empty,
moved node, missing carriageway), the PoolSlides setout guard, placement and byte
caps, build after PoolSlides with every existing mesh and instance unchanged, same
origin and yaw as PoolSlides, band distances and shared bounding centre, the
Geo::validate rules (finite, unit normals, no degenerate or mis-wound triangles),
no repeated triangles (LandmarksTest rule), Paint/Cloth/Metal only, plain UVs,
detail falling with range, every board kept opaque in the far band, every bracket
joining its piece to slab/rail/cage/ring, pieces clear of slabs, rails and each
other, every deck opening, stair and the fast-run cage gap clear, at least 3 cm
from every chute surface (closest 4.8 cm), clear of every post, both hoops and the
tank.
