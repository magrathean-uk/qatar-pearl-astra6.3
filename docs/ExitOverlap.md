# Adjacent exits at one node

Linux full-geometry endurance, start 0, seed 3201, density 1, 120 Hz. From
1217.5 s two cars stood on adjacent connectors of node 1396 for good, and the
hands-free Cruiser behind them on lane 2492 (next 10971) stopped at 1228 s.

## What the replay showed

* Lane 2491 turns into 10972 towards 3799. Lane 2492 runs straight on
  through the 1.6 m connector 10971 to 2494. 10972 angles across the end of
  2492, but the two connectors neither cross nor share a target, so the graph
  lists no conflict between them.
* Car 1467 (style 5) slowed to 5.4 m/s and entered 10972. Car 1253 (style 2)
  came up beside it on 2492 at 12.6 m/s. Both pair-braked at 9.5 m/s2 from
  1216.9 s. 1467 stopped 2.06 m into its turn at 136.8 degrees; 1253 stopped
  0.44 m into 10971 at 107.6 degrees with its flank 0.118 m from 1467's nose
  corner. Each holds the other as leader with gap 0 (cycle 2).
* 0.118 m is inside every recovery cushion. The ordinary pass needs 0.15 m on
  the passer's sweep. The withdrawal plan needs 0.3 m at its first 0.25 m
  sample, and the reverse step's 0.1 m box grows to about 0.14 m at the 29
  degree angle, so 1467 could not take even its first reverse step. 1253 has
  the Cruiser 2.2 m behind it and a queue of four stands behind 1467. No room
  behind was ever reported.
* 1253's own path runs straight past 1467's nose. Sampled every 5 cm, it never
  comes closer than the 0.118 m the two already stand apart.

## Decision

`ExitOverlap.inl` is private to `Motion::Impl`. In `sideLockCheck`, after the
existing pass rules have refused, a driver may take the pass when all of these
hold:

* both cars are on connectors of the same node, entered from different lanes,
  neither on a ring, on one level, headings within about 45 degrees;
* each holds the other as its leader, both stand still (speed under 0.05 m/s)
  and have idled more than 4 s; neither is passing, withdrawing or changing lane;
* the two bodies stand between 0.05 m and 0.15 m apart;
* every 5 cm pose along the passer's own path, out to the same reach as
  `sweepClear`, stays at least 0.05 m from the partner and no more than 2 cm
  closer than the pair stands now.

The partner keeps the passer in its corridor and waits. The passer's
per-step swept check against every body, the Cruiser checks and all other
rules stay unchanged. OpposingTurns (head-on), ForkReserve (an approach lane)
and TurnStand (the Cruiser) are outside this scope.

## Verification

Linux Hostman, same compiler flags and world fixtures as
`tools/measure/endurance.sh`, 1,860 s, density 1:

| Start | Seed | Baseline (m) | With the hook (m) | Impacts | Contacts | Off road |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 3201 | 8,720.9 | 10,027.2 | 0 | 0 | 0 |
| 1 | 3201 | 12,769.4 | 12,769.4 | 0 | 0 | 0 |
| 0 | 12345 | 13,478.0 | 13,478.0 | 0 | 0 | 0 |
| 1 | 12345 | 12,035.9 | 12,035.9 | 0 | 0 | 0 |

The three control drives match the baseline exactly. Start 0 now passes node
1396 and stops later at a different junction, 1385 s at -1680.6,-251.0: car
1608 on lane 5048 (next 6233) and car 1664 at the end of connector 6230 hold
each other. One of them is on a lane, so this rule does not apply there.

`bash tests/check-exitoverlap.sh` replays the logged poses on the shipped
graph with the follower and the autopilot Cruiser. It checks that the old
rules still refuse every pass and withdrawal, that only the straight driver is
offered the pass, and that the pass is refused for the Cruiser, a follower, a
one-way wait, an unsettled stop, a moving partner, an opposing partner and a
partner on its approach lane. Then it drives the scene at 120 Hz. Both drivers
reach their own exits. Rectangles at ticks and midpoints stay at least 0.117 m
apart, with the Cruiser 1.38 m away, no hit, and peak braking 9.5 m/s2. The
check needs the hook in `src/Motion.cpp` and exits 3 without it.
