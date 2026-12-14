# Traffic clearance on bends and merges

From the normal Qanat start the front corner of the Land Cruiser hit car 362 on way 618352038
at 291.367 s. The driver reported an empty road. On Gewan's service loop 548147990 the driver
reported 45 m of space when car 844 was less than 5 m away. Both cars were giving way on the
opposite lane. The driver steers the rear axle along the route, so the nose sweeps out nearly
four metres ahead of that axle. Checking a box laid parallel to a lane sample missed the swing.

The reverse error also matters. A car waiting at a skew merge can register as a leader even
when there is room to pass. From Corso Venezia the player stood for over 17 minutes behind
a yielding car on 5968. At Al Safliya the car ahead stopped on connector 20432 because the
lane corridor included a rear corner in the next lane.

## Driver decisions

* Predict the Cruiser's oriented footprint every 0.25 m from the actual rear axle, heading,
  wheel angle and pursuit target. Use the steering rate and speed-dependent lock along the
  route selected by the existing driver. Look ahead 20 m or the longer braking horizon,
  limited by the known route. The forecast lasts one traffic step.
* For an opposing driver preparing to yield, find the first place along its approach and
  chosen turn that would block the Cruiser's sweep. Brake before reaching it, even if the
  give-way line is further ahead. Keep crossing priority for traffic already in the junction.
* Check a waiting vehicle where it stands, including its rear corners. For moving traffic
  compare simultaneous positions over the next second, following the traffic lane and its
  heading lag. This forecast uses constant longitudinal speeds and is renewed each driver
  update. Compare road heights with the 1.3 m tolerance used for vehicle contact.
* Limit acceleration through the normal controls. Budget 0.22 s for pedal and decision delay,
  4 m/s² for planned braking and 0.8 m at rest. Yield reason 6 in `debugState` identifies this
  clearance check. The original junction exit sweep remains reason 5.
* Confirm an apparent side-by-side blockage against the whole sweep. A stationary car
  giving way needs the 0.25 m clearance used by the contact proximity check. Require 0.35 m
  before starting other player passes. A car already turning beside a stationary neighbour
  can finish after both have waited, provided its sweep clears the neighbour by 0.3 m.
* An opposing driver already standing across the turn can use the existing 1 m/s reverse
  manoeuvre, up to 6 m on its own route. Look for a waiting place 0.4 m clear of the predicted
  sweep. Leave space behind that car and recheck each reverse step for other vehicles.

All control changes are private to `Motion.cpp`. The public API, manual controls, steering
commands, route choice, geometry, population rules, contact solver and statistics are unchanged.

## Linux measurements

Hostman, 12 December 2026, base `ffe196b`. These are 120 Hz journeys with the normal map and
17,073 world fixtures. A hit is a simulator report. One encounter can generate many hits.
A long hold is a journey with a continuous period over 30 s below 0.3 m/s.

| Journeys | Hits | Starts with hits | Long holds | Longest stop | Distance |
|---|---:|---:|---:|---:|---:|
| 10 × 1,200 s, seed 12345, traffic, base | 76 | 3 | 6 | 1,032.4 s | 46,318.5 m |
| Same traffic, revised | 0 | 0 | 5 | 361.8 s | 54,248.6 m |
| 10 × 1,200 s, traffic off, both builds | 0 | 0 | 0 | 0.2 s | 65,370.5 m |
| 20 × 600 s, seeds 451 and 3201, traffic, base | 0 | 0 | 6 | 474.2 s | 59,966.1 m |
| Same two seeds, revised | 0 | 0 | 5 | 474.2 s | 61,312.8 m |

The ten quiet traces matched byte for byte. Fixture contacts were zero. With traffic the
reported time outside `onRoad` went from 5.058 to 5.658 s in the default sweep and 2.609 to
3.259 s in the two-seed sweep. The quiet route clearance check found no bare ground or body
corner off paving. See [Route clearance](RouteClearance.md) for the junction fillets.

A separate check sampled full-size public footprints after each step on all ten default
traffic drives without the world fixtures. The smallest player separation along a separating
axis was 0.153 m. There were no overlapping traffic pairs in the near-player scan. These are
sampled results for these drives. They cannot guarantee clearance for all seeds.

## Regression and reproduction

`bash tests/check-meet.sh` runs three real starts at normal density (see the witnesses below for the encounters). It checks encounters,
full-size body separation, travel past the conflict, stop duration and hits. Each case failed
against the original driver.

| Start | Duration | Original result | Revised result | Minimum player gap in test area |
|---|---:|---|---|---:|
| Qanat, key 1 | 300 s | 3 hits | 2,068.7 m, no hits | 0.714 m |
| Corso Venezia, key 6 | 180 s | stuck at 969.9 m | 1,048.0 m, no hits | 0.311 m |
| Al Safliya, key 0 | 240 s | stopped for 27 s | 1,313.8 m, longest stop 4.93 s | 1.227 m |

The existing drive check at 75 s, tour, junctions, flow, motion (76 checks) and route
clearance checks passed. Reproduce the longer journeys and keep the per-start traces with
`debugState` at first contact and after eight seconds stationary.

```sh
export PEARL_TRACES="$PWD/result"
bash tools/measure/endurance.sh 1200 '12345' '0 1' 20
bash tools/measure/endurance.sh 600 '451 3201' '1' 20
```

## Remaining queues

Five default journeys still held for over 30 s. Key 1 resumed after 45.1 s. Keys 5, 6, 7
and 8 were stationary at the end. Queue follow-up should start with these observations.

| Key | Longest stop | Player position x, z at the eight-second report | Observation |
|---|---:|---|---|
| 1 | 45.1 s | −2352.75, 167.05 | 5647 waiting for exit room, reason 2 |
| 5 | 361.8 s | 714.42, 917.17 | 4718 waiting for exit room, reason 2 |
| 6 | 194.2 s | −2022.82, 446.47 | Gewan 4698, car 1024 across the turn with 1046 behind, reason 6 |
| 7 | 236.2 s | −2000.85, 440.30 | 4698 behind car 928 in a three-car wait with 1002 and 1035 |
| 8 | 328.1 s | 1462.95, 1044.80 | 5059 waiting for exit room, reason 2 |

Key 7 lost 717.2 m against the original drive despite avoiding its 27 hit reports. Key 2
lost 41.2 m. On the additional seeds, both Al Safliya and Corso Venezia still held, as did
Medina Centrale on seed 3201. Broader queue handling is separate from this change.

## Al Safliya after the sealed-ring guard

From 8c720ea the natural key 0 drive no longer brings an adjacent pair beside the Cruiser:
the guard ([Ring access](RingAccess.md)) keeps traffic off inside entry lane 254. Linux,
13 December 2026: 2,002.3 m, no hits, longest stop 0.16 s, passed, player gap 0.252 m,
encounter 0. The natural drive keeps every threshold except the encounter.

`tests/MeetTest.cpp` replays the pair recorded on Linux at c2978bf, the last build before the
guard (key 0, seed 12345, 127.750 s). Car 79 is on outside lane 255, car 108 waits at the line
of lane 254, and the pair formed 218 steps later as the Cruiser reached path 185 s 0.37. The test
finds that arrival on today's natural drive, clears traffic within 45 m of the clock 218 steps
earlier, places both cars and runs normal steps with the same box, thresholds and 240 s run.
The two cars must form the near-player pair, stay apart for the whole run and leave their lanes.
The pair scan includes every neighbour within 7 m of a car near the Cruiser, not only those with
a higher id. Without that, the encounter depends on spawn order: car 79 came 9.97 m from the
Cruiser on the old build and 10.55 m now, because today's pilot laps the ring at about 5.4 m/s
instead of 4.4 m/s. A negative control repeats the clearance without the pair. It fails only
on the encounter.

| Run | Distance | Encounter | Player gap | Pair gap | Longest stop |
|---|---:|---:|---:|---:|---:|
| Natural | 2,002.3 m | 0 | 0.252 m | none | 0.16 s |
| Replay | 2,069.0 m | 1 (the recorded pair) | 0.252 m | 1.260 m (1.114 m whole run) | 0.16 s |
| Control, no pair | 2,050.9 m | 0, fails | 0.252 m | none | 1.16 s |

Car 108 stands on lane 254, which no new traffic can now reach. The runtime still drives a car
that is already there, so the replay remains a valid test of clearance and exit at this merge.

## Bend and merge witnesses independent of the traffic draw

From 3c998bb the natural key 1 draw brings no oncoming car within 10 m in the Qanat bend box
(nearest 45.6 m), so the bend case passed every threshold except the encounter. The Corso
Venezia merge still met two cars, but by the same draw. Both cases now follow the Al Safliya
pattern. The natural drives keep the box, travel past the conflict, distance, player gap, pair gap,
hits and 15 s stop limits, are not injected, and print their encounter count without requiring it.
Each encounter is required from a replay of a recorded opposing car in the same box.

* Qanat bend, key 1: car 156, recorded on Linux at 8c720ea (06ad519 identical) at 277.892 s on
  lane 3805 s 8.72, 4 s before it met the Cruiser at path 2584 s 0.403 (9.96 m, closest 3.13 m).
* Corso Venezia merge, key 6: car 141, recorded at 31e1c10 (src identical to 3c998bb) on lane 4572
  s 10.91 as it stopped to give way (reason 6), 4 s before the Cruiser entered the box at path 4574
  s 4.641 (3.48 m). On 8c720ea the same wait was car 150 at 3.41 m.

The survey drive gives the Cruiser's arrival at that path and its first step in the box. The replay
places the recorded car 480 steps before arrival and keeps every other car out of 45 m round the
encounter from a second before the Cruiser enters the box (or from placement) until 6 s after
arrival, so a car drawn from elsewhere can neither supply nor hide the encounter. The replayed car
must be met within 10 m with every original threshold, and must leave its lane. The control clears
the same area over the same steps without the car and must fail on the encounter alone.

| Linux, 13 Dec 2026 | Run | Distance | Oncoming within 10 m | Player gap | Longest stop | Result |
|---|---|---:|---:|---:|---:|---|
| 31e1c10 key 1 | Natural | 2,185.6 m | 0 | none | 0.16 s | pass |
| | Replay | 2,184.7 m | 1 (recorded car) | 1.114 m | 0.16 s | pass |
| | Control | 2,185.6 m | 0 | none | 0.16 s | fails on encounter only |
| 31e1c10 key 6 | Natural | 1,126.9 m | 2 | 0.784 m | 1.35 s | pass |
| | Replay | 1,126.9 m | 1 (recorded car) | 0.784 m | 1.35 s | pass |
| | Control | 1,126.9 m | 0 | none | 1.35 s | fails on encounter only |
| 8c720ea key 1 | Natural | 2,187.8 m | 1 | 1.114 m | 0.16 s | pass |
| | Replay | 2,187.2 m | 1 (recorded car) | 1.115 m | 0.16 s | pass |
| 8c720ea key 6 | Natural | 1,046.2 m | 2 | 0.715 m | 4.17 s | pass |
| | Replay | 1,047.7 m | 1 (recorded car) | 0.778 m | 4.17 s | pass |

Both controls also fail on the encounter alone at 8c720ea. Without the hold, the merge control there
met a car arriving after placement (5.63 m gap) and passed, which is why the area stays clear over the
encounter. Al Safliya is unchanged: one clearance at placement, its replay and control pass on both
builds. `bash tests/check-bendproof.sh` runs the whole file on Linux.
