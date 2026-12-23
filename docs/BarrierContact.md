# Road wall contact (Motion::setRoadBarriers)

The Land Cruiser collides with the vertical road wall faces built by the road layers (`Scene::barriers`, `pearl::RoadBarrier`).
Code: `src/BarrierContact.hpp` (geometry, private to Motion) and the wall block in `Motion::Impl::collide` (`src/Motion.cpp`).
Check: `bash tests/check-wallcontact.sh` (portable, lane `test`).

## Use

```cpp
motion.init(map);
motion.setRoadBarriers(scene.barriers);   // returns the number of faces kept; replaces any earlier set
```

- `init` clears the set; `reset` keeps it; an empty vector removes all wall contact.
- Faces are world metres with absolute y, the same frame as `Motion::groundHeight` and the road decks.
- Traffic ignores the faces (traffic keeps to its lanes); only the driven player collides.

## Geometry

- A face is the vertical quad from its top edge a..b down to lowA/lowB at the same x,z. Either winding works and both
  sides block: the car is pushed back to the side its centre is on, so the inner and outer faces of a 0.32 m parapet
  behave as one wall.
- Kept: finite values, |coordinate| up to 1e6 m, planar length from 2 cm, height from 5 cm at one end at least.
  A top below its lower edge is taken as swapped. Anything else is dropped without touching the kept set.
- Contact is the body rectangle (4.95 x 1.98 m) clipped to the face's own span and measured along the face normal, so
  a wall made of many short pieces slides like one long face (no snag on the joints). A free wall end (one not shared
  with another face within 5 cm at an overlapping height) inside the body pushes the body off along its own axes
  when that is shallower.
- An end shared at a sharp corner is not a free end, so the face round the corner can push the car sideways by most of
  its width. `solid::walls` (src/SolidShapes.hpp) leaves 6 cm open there. Use it for closed outlines.
- Height test at every touching point, using the car's own ground there (deck, grade and body pitch): the face
  blocks when its local top is more than 0.25 m above that ground (lower: kerb, tapered end, driven over) and its local
  lower edge is under 1.95 m above it (higher: a raised deck or overhead face, driven under), and it is at least
  5 cm tall at that station. Sloping ramps and tapering parapets are interpolated linearly along the face.
- Response reuses the existing contact impulse (restitution 0.12, tangential friction capped at half the normal
  impulse, hit telemetry from 0.5 m/s), so fast head-on impacts arrest and glancing ones slide on.
- Broad phase: an 8 m grid of the face segments, queried within the body half-length plus 0.5 m each collide pass.

## Results (synthetic map, real fixed steps)

Head-on at 22 m/s in both windings and with a paired face: body stops at the face (overlap under 1 mm) and comes to
rest. Reverse at 8 m/s: stops at the face. Oblique at 36 m/s along one long face and along 7200 half-metre pieces in
either winding: no crossing, end speed 34.8 m/s in all three. 8 m deck: without walls the car falls to the ground,
with parapets it stays on the deck. Ground car under a raised deck, kerb-high, overhead, buried and parallel faces:
no contact. Tapered end: blocks where tall, driven over where run down. Ramp: blocks along the grade and passes over a
ground wall under the raised ramp. 41800 faces: no measurable step cost.

## Limits

- No public statistics for wall contacts (the header has none; `telemetry().hits` counts them with all other hits).
- Lane fitting and traffic do not see the faces; a face placed inside a lane will stop the player there only.
- The body is a box with a 0.25 m step and 1.95 m roof; wheels do not climb faces.

## Contact on the streets

In the Mac application and the full driving measurements, the road layer supplies [the wall faces](RoadFaces.md) before the first control input. The fixed-step [driving test](../tests/DrivenWallsTest.cpp) starts at five positions on each of four road sections, facing across the carriageway. It drives in forward and reverse towards both edges under throttle for three seconds at 120 Hz. It measures actual displacement and the greatest drop from the deck as well as the impact count. The lamp and sign fixtures are deliberately absent from this check.

The two directions at the final exit station are open to traffic at the merge. The five stations along the long Ras Saihan straight also have no parapets. The test requires 76 arrests and 24 free runs. Disabling the face input allowed all 76 expected arrests to fail. With both layers connected all 100 checks passed on Linux. Use `bash tests/check-drivenwalls.sh` to repeat it.
