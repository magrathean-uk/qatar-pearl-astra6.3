# StreetLife layer

Owner: StreetLife worker. Files: src/StreetLife.cpp (placement, schedules, animation), src/StreetLifeModels.cpp (templates), src/StreetLife.hpp (stats and read-only queries), src/StreetLifeKit.hpp (internal template API), tests/StreetLifeTest.cpp, tests/check-streetlife.sh (lane test). Portable C++26; depends on Pearl.hpp, World.hpp, Geo.hpp, MotionRoad.hpp and Roads.hpp (RoadFootprint).

## Integration
- `buildStreetLife(scene, map)` (World.hpp) appends meshes and static instances, then calls `buildSigns(scene, map)` last, as World.hpp's order expects. Build time about 100 ms on the real map (RoadFootprint included).
- `animateStreetLife(frame, camera, time)` appends to `frame.dynamic`; it never clears it, so call it after the frame's dynamic list is reset and in any order with drawVehicles. State is process-global, rebuilt by every buildStreetLife; animate is a no-op before the first build.
- Link src/StreetLife.cpp, src/StreetLifeModels.cpp and src/Roads.cpp (for RoadFootprint).
- Limbs and floating boats use Instance.pitch and roll with the Geo.hpp convention (roll, then pitch about the right axis, positive nose up, then yaw). If the renderer applies pitch differently, legs swing the wrong way; this is the only renderer assumption.

## What it builds
- Key 1, Street 201 (q294, q310, 01_0290): the red iron pillar hydrant with its red inverted-U guard 0.85 m beyond it (northbound) on the left (west) pavement at the survey position (-377.8,-810.7), snapped to the pavement 5.1 m from the centreline at the graded road height plus kerb (y 0.73 on the crest approach). The second guarded hydrant beyond the bridge a few metres before crossing (-315.41,-920.48). Green bin on the apartment side, black bin and a waist-high chain on black posts with gold finials along the park edge (z -789 to -761), clear of the crossing. The white T-shirt stroller walks the right-hand park path (way 771916787, z -745 to -814), stopping at its ends.
- Key 2, Pearl Boulevard eastbound under the tower footbridge (f3205): 18 cones on the south kerb strip at 3.2 m, a queue of four at the kerb, a blue-coverall worker by the cones and two pavement walkers. Nothing on the carriageway.
- Pedestrians: about 100 (85 walking) in Qanat, Porto Arabia, Medina Centrale, Viva Bahriya, Marsa Malaz and Abraj, on mapped footways and promenades and on the implicit pavements of residential, tertiary and secondary roads. Outfits: white and cream thobe with ghutra and agal, black abaya and shayla, white T-shirt, navy polo, blue coverall. Pairs meet half way and stop to talk with gestures, then step aside in the last 1.2 s of the talk and pass each other clear, small standing groups chat beside the routes, walkers pause at route ends and turn round once in the first 1.2 s of the pause. Every schedule is swept over its full cycle at build time; anyone who would touch a building, carriageway, trench or water is dropped. The sweep steps 0.05 s. The land, water and building rings are filed by 4 m bands of z, so a step tests the few edges that cross its band instead of a whole coastline.
- Gait: 60% stance with the foot planted (it moves back exactly one stride per cycle), two-link IK from hip to ankle, heel rise before push-off, swing lift, inverted-pendulum bob of about 4 cm, opposite arm swing. Robed figures take shorter steps and show only ankles and sandals under the hem. Articulated (11 instances) within 38 m, one mid-stride figure to 170 m, nothing beyond.
- Pontoons: all 127 mapped `pearl=line man_made=pier` ways (23 km). Floating pontoons sit 0.42 m above the sea with composite decking and white service pedestals; fixed jetties at -0.28 on piles. Finger piers traced as outlines (Porto Arabia Piers A-U) get a deck filling the gap between the two edges instead of two overlapping strips.
- Boats: about 670 alongside the pontoons (24 m and 16 m motor yachts, 9 m centre-console boats with T-tops and twin outboards, 6.5 m launches), 72% berth occupancy. Hard-chined hulls with sheer, flare and a boot stripe, teak decks and swim platforms, stainless rails and stanchions, dark glass bands, flybridge, radar arch and dome, cleats, fenders, two mooring lines each. Every hull and a sea-room margin is checked against land and inland water, pontoon decks and other boats. Within 45 m they bob, pitch and roll gently (dynamic), static mid LOD to 130 m, far LOD to 1000 m. Two launches cruise slowly on checked clear lanes in the marina and swing round over 8 s of the 10 s stop at each end.

## Budgets (check-streetlife)
- 258 meshes, about 13 MB unique geometry, 1575 static instances.
- Visible triangles (static in band and in front, plus dynamic): key 1 about 40k, key 2 about 62k, inside the Porto Arabia marina about 89k, Qanat about 44k. Dynamic instances under 70 at those points; animate under 0.05 ms.

## Checks
`bash tests/check-streetlife.sh` (lane test): every mesh validates, no atlas materials, budget, hydrant position, side, height and guard order, cones off the carriageway, boats on water, apart and at sea level, moving boats on water, launches without a jump in place or heading and with room to swing at both ends of every lane, people deterministic in every field whatever the order of the times, 25 minutes of all pedestrians at 20 Hz without a jump or a spin at a stop and with talking pairs at least 0.55 m apart, 4 minutes of all pedestrians at 20 Hz: on walkable ground, lowest sole within 3.5 cm of the ground, stance-foot slip under 2.5% of samples (only during start and stop fades), T-shirt stroller present, visible-triangle and dynamic budgets at four views. `STREETLIFE_PPM=<dir>` also writes look-dev renders of the boats, furniture and a walk cycle per outfit.

`bash tests/check-walkersweep.sh` (lane test) builds the sweep a second time with a walk along every whole ring, requires the same kept people in both, and compares the water and building queries with the map's rings.

## Caveats
- Walkers take a sharp bend of their route in one frame: the heading changes at once and the line kept to the right steps with it.
- Path heights: footways use the Terrain path level (-0.018) and 0.13 on Roads pavement; bridge and pier footways are not used for walking.
- Pontoon decks are StreetLife's; if Terrain also draws pier areas (15 `pearl=area man_made=pier` polygons) they may overlap fixed jetties.
- Ground under people is the route height, not a terrain query; graded road pavements use MotionRoad wayHeight.
- Mooring lines are static, so they stay fixed while near boats bob a few centimetres.
- The hydrant and guard positions are survey estimates; the exact crossing, posts and signs belong to Signs.
