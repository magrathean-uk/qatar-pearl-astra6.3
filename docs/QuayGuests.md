# QuayGuests layer

Owner: QuayGuests worker. Files: src/QuayGuests.hpp (header only, portable C++23), tests/QuayGuestsTest.cpp and tests/check-diners.sh (lane test), this file. Hooks: src/Quays.hpp records each table's set variant, calls `guests::seat` at the end of `quays::build` and includes the header at its end; src/StreetLife.cpp `animateStreetLife` has one call, `quays::guests::animate(f, cam, time)`.

## Integration
- Guests sit on the chairs of the Quays table sets that were just placed (same seat centres and facings as `quays::detail::tableSet`), so every body lies inside its table's 0.95 m footprint. The pedestrian sweep and `quays::blocked` are unchanged: no body reaches a clear walk, promenade or path.
- World build order is unchanged; nothing in Terrain, Roads, Landscape, MedinaLife, vehicles, boats or the pedestrian placement is touched.
- Read-only queries for tests and the lead: `guests::guests()`, `parts()`, `seatedRef()` (counts), `solve(guest, t, amp)` (pose in the guest frame), `restInstances(guest)`, `emit()`, `chairs(set)`, `personas()`, `postures()`, `pairings()`. State is process global and rebuilt by every `quays::build`.

## What it seats
- Morning business: about a quarter of ordinary tables (31 % with the hero corner), 41 % at cafe POI venues. 139 guests at 82 of 239 tables: 45 pairs, 31 people alone, 6 tables of three. The terrace ahead of the hero frame (camera box x -437..-432, z -837..-828, yaw 65 deg) always has at least four occupied tables, nearest first.
- Twelve personas: white thobe with ghutra and double agal (short beard; older with grey beard), white thobe with red shemagh and moustache, grey winter thobe, black abaya and shayla, abaya with gold cuffs and a plum shayla, two in white shirt and navy blazer (business breakfast), visitor in linen blouse, olive trousers and a terracotta pashmina with sunglasses, visitor in navy polo and chinos, long rose dress with oat cardigan and mauve hijab, blue oxford shirt and jeans. Six skin tones, four hair colours. Pairings are plausible (Qatari friends, couples, business meeting, visitors); no table seats the same persona twice and neighbouring tables never repeat the same people and postures.
- Postures: forearms on the table leaning in; upright with a hand by the cup and the other on the thigh; leaning back, legs crossed, cup held at the chest; hands together on the table; alone with a phone. Legs planted, crossed right over left, or ankles crossed (abaya and dresses never cross over).
- Body: 1:1 seated anthropometry (seat top 0.49, hip joint 0.585, shoulders about 1.05, crown 1.32 to 1.40 m, shoulder joints 0.34 to 0.36 apart, upper arm 0.295 and forearm 0.255 scaled by stature 0.93 to 1.03). Hips on the cushion, soles on the pavers, two-bone arm IK from torso-attached shoulders so elbows flex and hands reach their targets exactly.
- Tableware per guest (shared meshes, placed clear of hands, the table lantern and the other places, on the top): cappuccino or espresso with saucer and spoon, karak tea glass on a saucer for the Qatari guests, water tumblers, a croissant plate; an empty saucer where the cup is in hand.

## Motion (dynamic, within 30 m)
Upper bodies are separate parts (torso about the hip, head on the neck, upper arms, forearms with hands, a cup) driven by `solve()`: tables share a conversation clock and turns alternate; the speaker leans in, lifts and turns the free hand palm up with a 1.45 Hz beat and nods on the same beat; the listener tilts and nods; slow weight shifts in roll and pitch; glances towards the canal; the cup comes to the lips with a head tilt every 24 to 40 s; phone readers look up now and then. Every term is smooth, so there is no pop (largest wrist or elbow step 1.4 cm at 30 Hz).

## LOD and cost
- 0 to 30 m: lower body static, upper parts dynamic (about 6 instances per guest). Each part is emitted only while the renderer hides its static copy (same bounding-centre distance test), and gestures fade to the rest pose before the farthest part reaches 30 m, so the swap is exact (checked vertex for vertex).
- 30 to 44 m: the same part meshes as static instances in the rest pose. 44 to 170 m: one coarse whole figure per persona, posture and legs (about 380 triangles). Tableware to 50 m.
- Detailed guest about 1350 triangles (lower 292, upper 1063). Guest geometry 3.19 MB (Quays total 4.20 MB, 2329 instances, limits 10 MiB and 3500). quays::build with guests takes about 470 ms on Hostman; animate costs under 0.01 ms per frame.
- Views: check-quays west 36k, westclose 33k, lcstop 36k, market3 35k quay triangles (limit 45k); check-streetlife Qanat key about 80k (limit 100k). Hero frame: 7 guests in shot from the box centre, 5 facing the camera, 43 dynamic parts.

## Checks
`bash tests/check-diners.sh` (lane test): counts and occupancy bands, POI venues busier, variety (personas, postures, legs, no twins, no repeated neighbours, no two guests in one chair), every mesh validates with no atlas materials, geometry and triangle budgets per guest, every body vertex inside its table footprint, hips on seat, feet on ground, human scale, rest hands reach their targets, seats blocked for walkers, tableware count, 90 s of motion with attached joints, no jumps and no forearm through a table top, exact dynamic and static swap and the static copies present in the scene, the hero frame from five eyes, per-frame cost and band, deterministic rebuild. check-quays and check-streetlife stay green with the guests in place.

## Caveats
- Software checks and flat-shaded software look-dev only; native Metal look at teaA is for the lead. The ghutra drape is a single smooth surface that turns with the head.
- The far figure faces straight ahead (head turns are dropped beyond 44 m).
- Quays.md budget numbers predate the guests; the figures above include them.
