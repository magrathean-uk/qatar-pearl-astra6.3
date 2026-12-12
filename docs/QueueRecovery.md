# Recovery from overlapping traffic queues

The ten 20-minute drives covered 58,454.7 m, up 4,206.1 m (7.75%). None of the 30 measured journeys had a player hit, a fixture contact or a continuous stop over 30 s. The longest stop was 16.6 s. Each journey used the normal map, the shipped start, density 1, all 17,073 fixtures and 120 Hz controls on Linux Hostman. A separate check of traffic against traffic still found overlaps away from the player in 13 journeys.

## Where the queues formed

The reference is `47372c9` from [Traffic clearance](TrafficClearance.md). I reproduced its ten default journeys before changing the traffic decisions. The supplied v22 and v22extra logs capture the first eight seconds of a stop. Later snapshots showed which vehicle actually held the queue.

* At Al Safliya the entry waiting for the inner track could project into the outer track. On seed 3201 the two tracks and an entrant were part of the same chain. The inner track has no direct exit in the lane graph.
* At Medina Centrale, car 155 on 3536 gave way to 12560 while the Cruiser waited to enter on 12560. Its centre was close to the beginning of that connector. Its body was clear of the circulating car's turn.
* At Viva Bahriya the player on 4718 and six traffic cars waited in a circle. Each short link left unused space before the next stop. At Fasht Al Heraif a 1.7 m link left about 0.17 m between the two connector trims. The car could commit to the full spur 6892 before its next steering decision.
* At Gewan, cars 928, 1002 and 1035 waited on each other on 4698, 18805 and 18809. On another drive car 1024 could not withdraw from the Cruiser's turning envelope with 1046 and 1030 close behind it. The loop's entry and exit share a junction.

## Decisions in Motion.cpp

1. Remember the blocking vehicle by stable ID. A nearby leader can differ from the vehicle occupying the exit or holding priority. Follow the wait edges through stationary drivers and the hands-free player, bounded by the population. A moving or reversing driver breaks the cycle. The extra `wait` lines in `debugState()` report the other ID, cycle length and reverse travel left. The player uses ID 4294967295. Reason 7 means a metered turning loop.
2. Keep the entry nose clear of both circulating tracks, count committed approaches on multi-lane rings and reserve extra room where no turn leads out. Give a tight exit priority over an arriving driver. On a road that returns to its own entrance, admit one turn at a time and allow 17 m per vehicle, with a minimum capacity of one. A stopped entrant cannot claim priority from the circulating driver needed to make room.
3. Check dead-end capacity as soon as the next lane is selected. A slow circulating driver can take an available through exit to relieve a waiting approach. Reconsider a turn only before reaching its start. Check priority and space for the whole vehicle beyond the turn. In a stopped cycle, allow a queue to close up using normal car-following where a whole empty link would otherwise be required. Occupied crossings, opposing turns, leader braking and swept-body checks still apply.
4. On adjacent offset junctions reserve space for an opposing left turn already in progress. Check a stationary neighbour against the full swept body before passing. Allow extra braking space if a waiting car already sees the Cruiser as its obstacle.
5. A trapped car can withdraw through its actual incoming connector onto the approach. If followers have already closed up, check a line of up to six stopped vehicles every 0.25 m along their individual paths. The group can back up to 14 m at 1 m/s. Check simultaneous body positions and the player's predicted turn. A car already inside the planning margin can start moving away only when its separating gap increases and exceeds 0.15 m. Recheck every step against the current bodies. Give the other driver time to clear the crossing after reversing.

The shared API, player pose and steering, route choice for the player, mapped paths, manual inputs, traffic density, random draws at route selection, spawn and removal rules, collision response and telemetry are unchanged. Traffic decisions can change the times of subsequent arrivals and turns.

## Results by start

Each cell shows metres travelled and longest stop in seconds, before → after. A stop means continuous speed below 0.3 m/s. The harness counts impacts from the simulator.

| Key | Seed 12345, 1,200 s | Seed 451, 600 s | Seed 3201, 600 s |
|---:|---:|---:|---:|
| 0 | 2545.5 / 5.4 → 3494.3 / 0.8 | 1211.0 / 438.5 → 2184.5 / 9.2 | 1248.2 / 360.6 → 2245.3 / 0.2 |
| 1 | 7178.4 / 45.1 → 7307.3 / 5.4 | 4136.5 / 0.2 → 4195.1 / 0.2 | 4332.9 / 0.2 → 4330.5 / 0.2 |
| 2 | 7174.3 / 8.2 → 7203.9 / 8.1 | 4797.1 / 1.9 → 4799.5 / 1.9 | 4722.8 / 4.1 → 4820.8 / 1.1 |
| 3 | 6195.0 / 2.4 → 6087.2 / 2.7 | 4116.9 / 4.1 → 4294.9 / 1.3 | 4398.5 / 0.4 → 4376.1 / 2.1 |
| 4 | 5979.9 / 28.9 → 6276.7 / 16.6 | 3430.4 / 6.1 → 3246.7 / 13.7 | 832.4 / 474.2 → 3250.7 / 6.5 |
| 5 | 3391.4 / 361.8 → 4302.9 / 3.8 | 2760.3 / 0.2 → 2757.1 / 0.2 | 2732.0 / 0.3 → 2739.4 / 0.2 |
| 6 | 6503.1 / 194.2 → 6990.4 / 3.1 | 960.3 / 441.2 → 4392.5 / 5.8 | 960.3 / 449.4 → 4528.8 / 2.1 |
| 7 | 6199.9 / 236.2 → 6746.2 / 9.4 | 4548.7 / 1.8 → 4327.7 / 7.1 | 4414.1 / 1.5 → 4480.4 / 8.0 |
| 8 | 3144.1 / 328.1 → 4151.9 / 1.9 | 2431.3 / 0.2 → 2431.3 / 0.2 | 2428.6 / 0.2 → 2428.6 / 0.2 |
| 9 | 5937.0 / 0.2 → 5893.9 / 0.2 | 3428.9 / 0.2 → 3477.5 / 0.2 | 3421.6 / 2.0 → 3421.6 / 2.0 |

| Seed | Distance in metres | Stops over 30 s by journey | Longest stop in seconds | Seconds outside onRoad | Hits |
|---:|---:|---:|---:|---:|---:|
| 12345 | 54248.6 → 58454.7 | 5 → 0 | 361.8 → 16.6 | 5.658 → 5.700 | 0 → 0 |
| 451 | 31821.4 → 36106.8 | 2 → 0 | 441.2 → 13.7 | 2.267 → 2.225 | 0 → 0 |
| 3201 | 29491.4 → 36622.2 | 3 → 0 | 474.2 → 8.0 | 0.992 → 2.175 | 0 → 0 |

All ten default journeys ended in motion. On seed 451, key 4 was stationary for the last 2.0 s at the 600 s cut. An extension on that seed showed 11.71 km/h at 610 s and 3,590.2 m at 660 s with the same 13.7 s maximum stop. I also compared all ten traffic-free 1,200 s logs with the reference logs. They were byte-for-byte identical.

## Traffic clearance

I checked the public vehicle rectangles on all four separating axes after every step. The smallest player gap was 0.142 m. The smallest gap between two traffic vehicles with either within 12 m of the player was 0.098 m. Vehicles separated vertically by more than 1.3 m were excluded.

A diagnostic build recorded the ID of each driver moving backwards. It produced the same 30 journey results. Across 20 drives, 84 vehicles reversed for a combined 38,256 individual steps. The minimum separating-axis gaps on those steps were 0.4261 m to the player and 0.1044 m to another traffic car. The largest reverse step was 0.0085 m. Tracking consecutive positions by ID, the largest displacement in either direction was 0.2357 m per tick.

Expanding that check to every traffic pair found the following residual overlaps. Each sample represents one pair at one 120 Hz tick. Many samples can come from one encounter. The impact counter measures player hits and cannot establish this result.

| Seed | Drives with any overlap, before → after | Overlapping pair samples, before → after |
|---:|---:|---:|
| 12345 | 7 → 7 | 7896 → 8313 |
| 451 | 3 → 2 | 2354 → 18 |
| 3201 | 4 → 4 | 2192 → 2387 |
| Total | 14 → 13 | 12442 → 10718 |

The 18 distinct overlapping pairs in the revised drives included cars 244 and 234 on key 8, seed 12345. They began overlapping at 219.025 s near (1569, 904), about 176 m from the player. Their worst separating-axis gap was −1.968 m at 220.35 s. At (1229, 28) cars 74 and 73 were both braking on adjacent connectors 9944 and 9945 when their bodies met. A useful next check is whether drivers can reserve the overlapping part of these turns before either is committed. A trial that applied emergency braking to both predicted trajectories brought back long stops, including 279 s on key 3. Limiting that trial to opposing turns still increased overlapping pair samples across the 30 drives. Neither trial is in the final code.

## Remaining limitations

The default drives from keys 3 and 9 lost 107.8 m and 43.1 m. The largest alternate-seed loss was 221.0 m on key 7 with seed 451. The longest default queue was on key 4 near (−11, 176). The driver still spends much of key 0 circulating slowly at Al Safliya. Fixing the missing lane-to-exit connection would require separate route work. The unmodified road-centre test reports slightly more time outside its boundary overall. The quiet route clearance check uses the actual paved footprint.

Earlier attempts to release every short link disrupted the synthetic roundabout. Letting cars back without leaving time for another driver to use the space led to repeated stops at the two offset left turns near (−2500, 180). Allowing a waiting entrant to retain its gap claim held the Cruiser at Gewan even when the planned turn was clear. These cases motivated the narrower queue, crossing and priority checks.

## Reproduction

```sh
export PEARL_TRACES="$PWD/trials"
bash tools/measure/endurance.sh 1200 '12345' '1' 12
bash tools/measure/endurance.sh 600 '451 3201' '1' 20
bash tests/check-queue-recovery.sh
bash tests/check-queue-recovery.sh --long
```

The default regression checks the original Al Safliya, Medina Centrale and Corso Venezia locks. The optional long check adds the late loops and both alternate Marsa Malaz drives. It measures oriented body separation at each tick, including nearby vehicle pairs, independently of the impact counter. The focused test loads the map and traffic. Use the endurance script for the full fixture geometry.

To reproduce the outstanding traffic-only case, run `bash tests/check-queue-recovery.sh --fleet 8 12345 1200`. This stricter diagnostic checks every pair and returns a failure on overlap. The arguments are start key, seed and seconds. The normal and long regression checks cover the player's immediate traffic.

The Linux checks for drive (75 s), flow, motion (76 checks), clearance, tour, meet, junctions, fixtures, traffic body (84 checks) and underpass passed. All five synthetic junction cases recorded zero traffic overlaps and zero slams.
