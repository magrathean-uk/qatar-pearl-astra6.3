# Queue flow (hands-free traffic locks after 184b2fe)

Owner files: src/Motion.cpp (traffic decisions only), tests/QueueFlowTest.cpp, tests/check-flow.sh. No API, map, tour,
seed, density, steering or collision change. Evidence on Linux Hostman (hm-build-2), 12 December 2026.

## Finding
184b2fe did not break a working network: the pre-change build (eeb6401) and HEAD lock about as often. Over the ten
starts x five seeds (setSeed 1-5) at 300 s, a drive with the player standing over 30 s: eeb6401 25/50, HEAD 21/50.
Each change reshuffles which drives lock, so single-seed before/after comparisons mislead; judge on the sweep.

## Causes and repairs (src/Motion.cpp)
1. Ring links waiting for room on the next ring link. Every link of a full roundabout (Al Safliya 1603-1605-1607-
   6967-6969-6971-6973-6975 at -1170,-100) held for room ahead: a circle of waits. Round the ring a queue is now
   car-following (noRoom skips ring-to-ring connectors). Key 0 stalls 5/5 seeds before, 1/5 after.
2. Starting a movement into a body that cannot be passed. Connector conflicts only exist where centrelines cross; two
   one-way lanes laid on top of each other at a node (Marsa Malaz 4055/4068 at -350,-617) or a stop line inside a
   turn's sweep are not conflicts. exitBlocked holds a traffic car at its line while its swept path (connector plus
   its length and 3 m, body plus 0.15 m) meets a standing body across it or an oncoming body within 2 s. A car that
   waits on us (right of way, leader chain back to us, or the same check with a higher id) is not counted.
3. Giving way to a car that can never arrive. A car queued in a leader chain that comes back to us no longer takes
   priority at our line (Qanat 4577/4048 at -523,-984, car 72 for car 68 behind car 38 that stood on car 72's path).
4. Passing the player into contact. The player stops any car within 0.25 m (collide), so a traffic pass of the
   standing player now needs 0.35 m clearance, and a car stunned in a pass gives it back (key 8, car 83).
5. Nose-to-nose locks no pass can break. After 4 s mutual leadership with neither swept path clear, the traffic car
   (with the player always; else the higher id, or the other when it has no room) backs at 1 m/s along its own path,
   past the lane start onto the connector it came by, at most 6 m, only through clear space, until the partner's sweep
   clears it by 0.3 m. Deterministic; no removal or jump.
6. debugState prints a player line and, for why=2, the car standing in the exit (room=).

## Evidence
| sweep, 10 starts x 5 seeds, 300 s | stalls over 30 s | player hits |
|-----------------------------------|------------------|------------|
| eeb6401                           | 25               | 1          |
| HEAD (ddab6bb)                    | 21               | 0          |
| this change                       | 10               | 0          |

Default seed, 300 s (tools/measure/drive.cpp), longest standstill: HEAD (600 s log junctions8-new) keys 0, 2, 4, 5, 7, 8
locked; now key 0 38.5 s (from 261 s), 1 2.0 s and 2121 m with 0 hits, 2 4.5 s (3558.8 m), 3 3.7 s, 4 18.3 s, 5 1.5 s,
6 149.8 s, 7 119.8 s (466.9 m), 8 249.7 s (420.0 m), 9 1.4 s.

check-flow (240 s, default seed): HEAD keys 4/2/0 stand 57.5/138.9/78.0 s (fail); now 9.5/4.5/1.5 s (pass).
check-junctions, check-tour, check-motion (76/76), check-underpass pass.

## Open
- check-drive 75 still exits 12: key 7 reaches 422.1 m at 75 s against a 450 m floor (moving at 13.9 km/h, not
  locked; HEAD 404.1 m locked). Its 300 s drive locks at Marsa Malaz at 466.9 m.
- Key 8 at 1880,1240: car on 2508 just off 15153 and the player on 2598 overlap where the two one-way lanes meet;
  the car cannot back far enough (queue on 2545 behind it). Same class at key 7 and the gyratory at -437,-575
  (keys 6/7 on several seeds). These are lane geometry (overlapping one-way lanes, stop lines inside sweeps), not a
  decision rule: the fix is to offset the lanes or move the stop lines in the route build, a separate job.
- Remaining sweep stalls: k0s2, k2s2/s4/s5 (Abraj 5948 exitSwept), k6s1/s4/s5, k7s2/s4, k9s5.
