# Start placement (spawnNear)

`Motion::spawnNear(point, bearing)` turns an approximate point and facing into a start on a lane centre. It is used
by tests and by the app's last-resort reset when no spawns file is loaded. Ordinary starts at coordinates
(`Motion::reset`), the ten starts in `assets/spawns.txt`, recoveries, seek, steering, traffic and collisions do not
go through it and are unchanged.

## The fault on 5fa4724

`spawnNear({2900, 0, 300}, 200 deg)` (tests/IsolaTest.cpp) picked the nearest lane by distance plus 12 m per radian
of turn, with any facing allowed. It returned (2916.88, 299.72) yaw -75.6, 84 deg from the bearing, at s = 56.2 of
56.2 m on a service stub with no way on. The autopilot held the brake for 90 s and the car never moved. Bearing 20
got the opposite lane of the same stub, also 84 deg off; it drove 613 m but finished back towards the causeway,
5 m along the bearing asked for.

## The rule

A lane point qualifies as a start when:

1. the car has at least 40 m of road ahead before a dead end, or the lane reaches the through network (`mainNet`).
   Room ahead follows connectors up to six links. A point too near a dead end slides back along its own segment
   to where 40 m remain, if the segment reaches that far;
2. the car body (with 0.1 m margin) is clear of ground solids at the start and for 12 m along the lane, as the
   lane-fitting pass already tests. Lanes drawn through gates, building arches or fenced compounds would otherwise
   pin the car against a wall.

Among qualifying points the old cost holds (distance + 12 m per radian of turn), searched in tiers, first hit wins:

| Tier | Facing within | Radius |
|---|---:|---:|
| 1 | 45 deg | 60 m |
| 2 | 45 deg | 120 m |
| 3 | 90 deg | 60 m |
| 4 | 90 deg | 220 m |
| 5 | any (old rule) | 60 m, then 220 m |

Tier 5 is the previous behaviour unchanged, so a sparse map (a lone short dead end) still gets the plain
nearest-lane start. A start is never turned more than 90 deg from the requested facing while any qualifying lane is
within 220 m, and the requested facing is never reversed. When the old pick already qualified and lay within
45 deg, tier 1 returns exactly the same point, since it is the minimum of a subset that contains it.

Tier 2 exists for the Isola case: the aligned through road lies 71 m from the search point, behind a
perpendicular stub 16 m away. An aligned road up to 120 m away beats a lane needing a 45 to 90 deg turn. Beyond
120 m, a nearby crossing lane wins over a distant aligned one, so a start does not jump to another neighbourhood.

No coordinates, way IDs or headings are special-cased.

## Results (Linux, hostman)

- Isola, bearing 200: (2969.1, 316.4) yaw -166.7 (7 deg off); 719 m in 90 s with normal traffic, reaches x 2661
  at the causeway end, 0 hits, 0 s off road. Bearing 20: (2972.1, 317.1) yaw 13.3; 723 m, 718 m along the
  bearing towards the island's north end.
- The calls in DriveCheck (3) and AbrajTest, and spawnNear at each of the ten `assets/spawns.txt` starts, return
  identical starts.
- The app's fallback `spawnNear({0,0,0}, 0)` moved from (-2.5, -3.9) yaw 57.5 to (-12.2, 3.1) yaw 46.2, and drives
  208 m in 30 s. It is used only when `spawns.txt` is missing.
- Map sweep (every 150 m over x -2600..3200, z -1600..1600, eight bearings, no traffic): 4,152 queries had a lane in
  reach and 1,442 changed. Among the changed queries, 20 s of autopilot covered less than 20 m from 592 old starts
  and from 27 new ones. A turn of more than 90 deg (up to 171 deg) remains only in tier 5, where no qualifying lane
  lies within 220 m. Those 27 stall on ground steps and kerbs beyond the 12 m clearance window; the old rule
  stalled at them too. The sweep used a probe build outside the repo.
- tools/measure/drive.cpp (the 40-drive endurance set) never calls spawnNear, so its starts and its
  197.0 km baseline are untouched by construction.

## Tests

- tests/check-placecar.sh (tests/PlaceCarTest.cpp, synthetic): a dead-end tip facing in backs down the same
  street and drives off; a start near a dead-end entrance stays there; the outbound lane gets out; a query beside
  a perpendicular stub gets the aligned road in both directions; ring starts keep the facing and the right lane;
  a lone 30 m dead end keeps the plain nearest-lane start. On 5fa4724, 6 of 17 checks fail.
- tests/IsolaTest.cpp: both Isola starts face within 45 deg, drive more than 300 m and 150 m along the bearing,
  and bearing 200 reaches the causeway (x < 2700). On 5fa4724 this gives 5 failures.
