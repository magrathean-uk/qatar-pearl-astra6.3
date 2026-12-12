# Roadside fixtures: player contact

Tree and palm trunks, street lamps, benches, sign posts, gantry legs, shelters, booths and gate posts placed by the
Landscape and Signs layers now stop or deflect the player's Land Cruiser. Traffic ignores them (it keeps to lanes).

## Integration (one line)
In `Engine::init` (src/App.mm), straight after `motion.init(map);`:

```cpp
#include "WorldObstacles.hpp"   // top of App.mm
applyWorldFixtures(motion, map); // after motion.init(map); needs buildLandscape and buildStreetLife (buildSigns) first
```

No native stub is needed: the adapter is header-only and uses Landscape.cpp, Signs.cpp and SignsModels.cpp, already in the app.
Cost at init 145-205 ms on the Linux runner (it replans signs, deterministic).

## API (src/Motion.hpp, additive)
- `Fixture { p, radius, height, kind }`: round footprint, p is the base on its own ground or deck (grade included).
- `size_t Motion::setFixtures(const std::vector<Fixture>&, bool keepInLane = false)`: after init; replaces the set.
- `Motion::fixtures()` the kept set, `Motion::fixtureStats()` offered/kept/inLane/invalid plus, since the last reset,
  collide passes, circle tests, contacts, hits and the most circle tests in one pass.
- src/WorldObstacles.hpp: `worldFixtures(map)` (landscapeSolids() plus signs::obstacles(planSigns(map))) and
  `applyWorldFixtures(motion, map)`.

## Rules
- Contact is a true circle against the car's footprint box: the impulse acts at the touching point, so a head-on hit stops
  the car in front of the post and a corner clip yaws it off. The post never ends up inside the body (max depth 0.000 m).
- Deck and grade: the car's ground under the fixture follows the body pitch (`y + tan(pitch) * along`). A fixture whose
  base is more than 1.2 m above or below that is on another deck (overpass, underpass, the Street 201 crest over the
  Qanat) and is never touched; one too low to reach the body (top under ground + 0.2 m) is skipped too.
- Phantom blockers: a fixture reaching into any lane or junction connector corridor (lane half width 0.5 * lane width,
  1.3-1.9 m, connectors 1.5 m) at its own deck is dropped. Its visual stays; it simply does not collide. Nothing is moved.
- Parked and moving cars more than 1.3 m off the car's own ground under them no longer collide or get stunned (before,
  parked cars collided at any elevation and traffic below a bridge could be hit from the deck). On the current map no
  parked car sits beside or under a raised deck (0 found), so this guards the general case.
- Buildings, walls, the canal banks, the Marina Drive boom and OSM tree/lamp/bollard nodes are unchanged.

## Measured (tests/check-fixtures.sh, Linux runner)
- 17,129 offered, 17,088 kept, 41 phantoms dropped: trunk 6014/6021, palm 3984/3992, lamp 6646/6668, bench 249/249,
  post 165/165, pole 8/8, gantry 2/2, shelter 5/6, booth 2/2, gate 13/16.
- Kerb excursions at 20 km/h into real fixtures: trunk, palm, lamp, sign post and bench each stop the car head-on at
  contact distance (5.5 m/s impact, under 0.12 m/s after); corner clips register one hit and yaw the car 0.8-3.4 deg.
- Grade: post on the ground under the Street 201 crest (deck 2.35 m) 0 contacts, same post on the deck hit; post at
  deck height on the ramp (1.80 m) hit, on the ground beneath it 0; Street 201 with every world fixture 0 contacts.
- Nine starts, default traffic, autopilot with fixtures applied: 75 s and 300 s, 0 hits, 0 fixture contacts. 300 s worst
  standstill 2.3 s (key 3), odometers identical to the same runs without fixtures. Tour 75 s: 435.0 m, 0 hits, 0 contacts.
- Cost: 2 collide passes per 120 Hz step, mean 3.0 circle tests per pass, max 13; step time within run-to-run noise of
  the bare runs (85 against 87 us per step including traffic).
- tests/check-motion.sh, check-tour.sh, check-drive.sh 75 and 300 pass unchanged.

Run: `bash tests/check-fixtures.sh [seconds] [compare]`; `PEARL_FIXTURE_PHANTOMS=1` lists dropped fixtures.

## Dropped phantoms (kind, x, z, base y, radius)
Owners of Landscape and Signs may want to move these visuals off the lanes; the adapter will then pick them up.
- lamp 752.4 842.4 y 0.10 r 0.22
- lamp 1436.4 390.0 y 0.10 r 0.22
- lamp -2876.6 -1333.9 y 0.10 r 0.22
- trunk -2871.2 -1322.8 y 0.10 r 0.18
- lamp -434.3 -770.9 y 0.10 r 0.22
- lamp 19.3 42.4 y 0.10 r 0.22
- lamp 1027.5 638.3 y 0.10 r 0.22
- palm 1141.0 382.2 y 0.10 r 0.23
- lamp -2367.2 -378.7 y 0.10 r 0.22
- trunk -2373.0 -382.0 y 0.10 r 0.15
- lamp -2383.1 -373.5 y 0.10 r 0.22
- lamp 1482.5 1055.1 y 0.10 r 0.22
- lamp -2667.7 -687.0 y 0.10 r 0.22
- lamp 1594.3 1318.4 y 0.10 r 0.22
- trunk 1597.7 1310.7 y 0.10 r 0.34
- lamp -812.2 -433.5 y 0.10 r 0.22
- palm -2691.9 617.7 y 0.10 r 0.21
- palm 418.3 -568.2 y 0.10 r 0.20
- lamp 1636.6 949.2 y 0.10 r 0.22
- lamp -347.3 544.7 y 0.10 r 0.22
- lamp -2428.0 -61.6 y 0.10 r 0.22
- lamp -2221.9 547.1 y 0.10 r 0.22
- palm -2227.3 542.7 y 0.10 r 0.21
- lamp -2620.3 -319.6 y 0.10 r 0.22
- lamp -2006.6 421.9 y 0.10 r 0.22
- lamp -857.6 -1182.5 y 0.10 r 0.22
- lamp -2223.0 339.3 y 0.10 r 0.22
- lamp -1425.9 -259.1 y 0.10 r 0.22
- lamp -730.0 103.9 y 0.10 r 0.22
- trunk -2648.3 -161.2 y -0.04 r 0.26
- palm -2626.7 -320.5 y -0.04 r 0.22
- trunk -2628.3 -314.1 y -0.04 r 0.11
- palm -2630.6 -157.0 y -0.04 r 0.21
- palm -2621.0 -157.8 y -0.04 r 0.20
- trunk -2602.8 -128.2 y -0.04 r 0.22
- trunk -2594.2 -138.4 y -0.04 r 0.31
- palm -2595.1 -131.5 y -0.04 r 0.18
- gate -2495.0 -567.8 y 0.11 r 0.50
- gate -1076.4 -560.7 y 0.11 r 0.50
- gate -1295.4 -259.9 y 0.11 r 0.50
- shelter -625.8 -546.1 y 0.10 r 1.70

## Caveats
- StreetLife props (hydrants, bins, chain posts, cones) are not fixtures yet; they could join through the same adapter.
- Benches use the Landscape layer's own 0.75 m circle, not their 1.8 x 0.6 m box.
- Only the player collides with fixtures; the autopilot does not steer round them (none stands in a lane after filtering).
