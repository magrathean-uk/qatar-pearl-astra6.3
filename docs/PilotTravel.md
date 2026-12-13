# Public junctions on the hands-free drive

The heading score can prefer the circulating arc indefinitely. Street 178, Neewat Adam and Ras Umm Abda are closed one-way streets split into several graph edges by side entrances. They have no roundabout flag. On the Al Safliya start the counter advances at the three-way roundabout on Hayr Al Khirregana, but every arc on the inside track has exactly one successor, another circulating arc. `forceExit` cannot choose a turn in a different lane.

## Decision and commitment

`PilotTravel` belongs to the resettable pilot. It retains at most 32 actual directed turns, newest first. A crossing is observed when the car reaches the planned connector or goes directly from its approach to its target lane. This second case matters for short connectors. Ordinary straight links and forks offering only driveways do not displace useful junctions. Forecasts consult the same selector without recording visits. Traffic's goal-free choice is unchanged.

* On a split turning circle, returning to an already entered outgoing arc completes the circuit. Take the first usable exit, even when the original entry came from a different connector.
* At a repeated public fork, favour an untried branch, then the least recently taken one. When returning to the same junction along the opposite lane of a diversion, resume the original street in the original direction where possible. At a T, the only legal turn back onto that street can lead the other way.
* On a return to a tagged roundabout with a known usable exit, pass over an exit that would strand the pilot outside the gentle public network. Normal first visits retain the original heading and roundabout rules.

A new branch must be non-tight, connected in both network checks and public under the existing 90 m, four-link access check. Without a suitable alternative the ordinary choice stands. No name, way ID, key, seed or RNG draw enters the policy.

## Inside track

A lane change requires a completed lap of forced circulating turns. The adjacent lane must be on the same directed edge, belong to a separate circulating track, lead to a usable exit and have three lane widths of approach left before the next turn. Check the adjacent section for other bodies and two seconds of approach travel. When occupied, continue circulating. At the start of a clear section commit to its outer track, blending both lane centres and tangents up to the next connector. The lane matcher allows the initial separation only for that manoeuvre. The player still moves solely through normal vehicle dynamics.

Steering and predicted occupancy share the same route samples. During a diversion, sharp right and very oblique left turns allow for rear-axle pursuit and a sample of overshoot, with a wheelbase minimum. This avoids cutting across the inside of previously unvisited exits. The adjustment expires after 32 recorded turns or a reset. Tight-turn handling, body tests, yielding, speeds and telemetry are unchanged.

## Reproduce on Linux

Run `bash tests/check-pilottravel.sh` after integrating the private Motion hook. It drives five real approaches at 120 Hz and replays a blocked merge. It also checks skipped connectors, forecast agreement, first visits, access, network and bend exclusions, history expiry and reset.

For the longer comparison run `bash tools/measure/endurance.sh 1860 12345 1 4 "0 1 2 3 4 5 6 7 8 9 G V"` and `bash tools/measure/endurance.sh 1860 3201 1 4 "2 9"`. These load the actual wall and fixture geometry. Count distinct pairs of rounded X/25 and Z/25 from the one-second track records. An odometer alone cannot distinguish travel from another lap.

## Observed spread

Linux, density 1, seed 12345, with walls and fixtures. The paired comparison uses the first 960 seconds of each drive. The last column shows the first second after divergence more than 80 m from every sample in the last 95 seconds of the stock lap.

| Start | Stock cells | New cells | New cells at 31 min | Clear at (s) |
| --- | ---: | ---: | ---: | ---: |
| 0 | 48 | 224 | 224 | 150 |
| 2 | 155 | 344 | 562 | 328 |
| 4 | 31 | 229 | 397 | 135 |
| 5 | 212 | 274 | 415 | 628 |
| 8 | 49 | 229 | 397 | 142 |
| 9 | 78 | 303 | 519 | 220 |
| G | 308 | 313 | 460 | 865 |

All seven cleared the original circuit. The 14 full runs recorded zero impacts, fixture contacts or off-road ticks over 31 minutes each. Control 1 matched its full stock trace byte for byte. Starts 0, 1, 3, 6, 7 and V eventually reached the separate customers-only service return at The Diplomatic Club on Linux.

The two Street 178 starts with seed 3201 also cleared their first circuits. They later stopped in traffic near (299, 188) and (336, 111) for the last 900 and 976 seconds respectively. This selector cannot resolve a queue on a committed route. It also leaves a loop alone when all outward connections require a tight turn, a dead end or restricted access.
