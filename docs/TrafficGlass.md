# Traffic glass

`TrafficGlass.metal.h` draws an analytic cabin behind the clear windows of
background traffic and parked cars: styles 0 (saloon), 2 (shuttle van),
3 (compact), 4 (full-size SUV), 5 (hatch), 6 (pickup) and 7 (luxury saloon).
The LC300 (style 1) keeps [PassengerGlass](PassengerGlass.md) untouched. The
mesh stays opaque and writes normal glass depth. There is no second scene,
transparent draw, texture, history or extra buffer field.

## What it shows

* Daylight through the far side windows, windscreen and backlight, graduated
  with the view ray's height and the far aperture's own belt, roof and B/C
  pillar positions. The shuttle uses its three side bays and pillars.
* Rounded front seats with headrests, a rear bench with two headrests (two
  rear rows in the shuttle), the dash and instrument hood and the cabin
  mirror, all lit from above and softened by projected pixel size.
* A driver on the left seat only for moving instances (`dynamicObject` 1).
  Parked cars (static instances) are always empty, as in PassengerGlass.
* Cooler grey film: clear windscreen, light front door film, darker rear
  door, quarter and backlight film per style. The shuttle's rear bays and
  liftgate glass keep a dark privacy film (30 %), so only faint seat shapes
  read through them.
* Edge darkening near each opening's frame and a brighter upper band, from
  per-opening UVs. The existing deferred reflection, roughness, coating and
  temporal paths run on top unchanged.

## Mesh tags

`VehiclesGlass.inl` runs on the near trim of `buildCar` (pass 0 only)
before `tintGlass`. Clear glass is `Glass` with the exact `kGlass`
colour (plus `kVanSideGlass` on the shuttle). Triangles are joined into
openings through shared corner positions; each opening gets one pane from its
largest triangle:

| pane | meaning |
|---|---|
| 0 | windscreen, including the wrap round the A pillars |
| 1 | front side glass (ahead of the B pillar) |
| 2 | rear side and quarter glass |
| 3 | backlight or liftgate glass |

`U = 1040 + 2 * (style * 4 + pane) + u`, `V = v`, with `u, v` in [0, 1]
across the opening (`v` down from its top). The range 1040-1104 sits clear of
the LC300 range 1024-1029 and the 2048-series mirror tags. Positions,
normals and indices are not changed. The far LOD meshes, the panel van, the
LC300 and every other glass surface are untouched. Style 4's two painted
headrest decals on the backlight were removed; the cabin draws real ones.

`kCabins` in `TrafficGlass.metal.h` is the single table of cabin planes,
pillars, seat rows, headrest height and film per style. Vehicles.cpp includes
the header as C++ (the Metal part is behind `__METAL_VERSION__`), so the
tagging and the shader read the same numbers, and the portable test checks
the table against the built meshes.

## Shader hook-up (in Pearl.metal)

1. `#include "TrafficGlass.metal.h"` directly after PassengerGlass.
2. `traffic::encode(o,v,m,s);` directly after `passenger::encode`.
3. `if (i.mat==traffic::marked) traffic::decode(i,view);` directly after the
   passenger decode line in both `material` and `rearMaterial`.

`traffic::marked` is `Count+2`, a private stage tag that never reaches the
G-buffer. Decode restores `Glass`, the eye-relative position and the
colour before normal material handling.

## Distance

The cabin fades to the mesh's own tinted glass colour (the `tintGlass`
gradient, or the shuttle side glass colour) from about 35 to 58 m for moving
cars and 64 to 106 m for parked cars, or earlier for tiny windows, so it has
gone before the default 60 m traffic and 110 m parked LOD switches. No pop.

## Cost

Per covered glass pixel: one ray against six planes, up to sixteen
ellipsoids for the moving shuttle (eleven to fourteen for cars), no loops over data, no
texture reads. Only tagged near trim pays.

## Checks

* Portable: `bash tests/check-trafficglass.sh` (Linux via hostman-run).
  Every tagged triangle is whole, in one slot of its own style, Glass, inside
  the cabin envelope; all four panes exist; parked mesh keeps the tags; far
  meshes and the LC300 carry none; table planes and seats are ordered.
* Metal fixture, Mac only, no app:
  `hostload run --pool xcode --wait 300 --strict --label pearl-trafficglass -- bash tests/native-trafficglass.sh`.
  Renders every style parked and moving from five views (side, quarter, rear,
  front and street). In every view the parked car must differ from the same
  car with untagged panes, so a missing cabin fails from any direction. The
  driver must appear only when moving in the side, quarter and front views.
  The far seat (side) and the passenger headrest (front) must not change with
  occupancy. From the side the headrests must read against the far window and
  the cabin must be brighter than the untagged panes. The moving cars in the
  rear and street views are pictures for inspection only: the headrest hides
  most of the driver from behind, and in the street view the A pillar of
  several styles stands in front of him.
  The LC300 frames must be bit-identical with and without the traffic hooks.
  The fixture prints the frame directory.
