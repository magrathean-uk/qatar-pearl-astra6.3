# Street 181 and Hayr Al Khirregana signals

Traffic and the hands-free Cruiser share one 50-second cycle at the [Pearl Boulevard yellow box](MedinaBox.md). The phase lengths are a gameplay approximation. The Drive 23 approach and junction26 plan establish the layout only.

## Clock and lamps

Include `MedinaCycle.hpp` and cache `pearl::medinacycle::present(map)` at map load. At this site, use `pearl::medinacycle::lamp(boulevard, motion.medinaSignalTime())` for the displayed `Lamp`. Pass `true` for both directions of Pearl Boulevard and their left bays, `false` for the cross street and its bays. No separate timer is needed.

| Simulation seconds | Boulevard U | Crossing V |
| --- | --- | --- |
| [0, 24) | Green | Red |
| [24, 27) | Amber | Red |
| [27, 29) | Red | Red |
| [29, 45) | Red | Green |
| [45, 48) | Red | Amber |
| [48, 50) | Red | Red |

`Motion::reset` zeroes the phase before populating traffic, including on a location jump. Both drivers use the phase at the start of each simulation step. `Motion::step` advances it once after movement. The accessor returns the current position in the cycle in seconds, in [0, 50). The 120 Hz App step adds exactly 3,000 integer units at 360,000 units per second. Other step sizes use the existing 0.1 s clamp and round to the nearest unit. Pausing simulation freezes the phase.

## Registered approaches

The origin is world (110, −137.4) in x,z. The unit axes follow (1, .365) for u and (−.365, 1) for v. Each stop bar runs across the incoming lanes at the signed coordinate of its mapped signal node. The final column is the shared point with the marked crossing, on the same axis. Values are in metres.

| Signal | Incoming way | Direction | Lanes | Bar | Crossing centre |
| --- | --- | --- | ---: | ---: | ---: |
| 9568795994 | 1034261944 | +u through | 2 | −28.835 | −12.557 |
| 9568795995 | 1028088154 | +u left | 1 | −28.724 | −11.541 |
| 9568795996 | 1028088156 | −v left | 3 | 15.431 | 7.317 |
| 9568795997 | 1028088157 | −v through | 1 | 17.005 | 7.532 |
| 9568795998 | 859076966 | +v Street 181 | 2 | −29.724 | −25.014 |
| 9568795999 | 1028088160 | −u left | 1 | 23.606 | 20.581 |
| 9568796000 | 1028088162 | −u through | 2 | 24.748 | 21.152 |

Registration checks the 17 one-way road sections, including the ten box arms, the seven unique signal nodes on their approach ways and the shared crossing points on four marked footways. The coordinate tolerance is 5 mm on the centimetre map. A missing or displaced control disables the whole cycle at this site. A revised extract may need the registration and bar positions rechecking together.

## Driving behaviour

The driver looks up the current lane or the lane reached by its selected connector and checks the approach heading. This keeps the four separate free turns clear. The distance to the line includes the nearest front corner of the vehicle. Once that corner passes the bar the signal has no further hold on the vehicle.

The nominal stopping margin is 0.90 m. The approach speed follows a 2.5 m/s² braking curve. On amber a moving driver continues if a stop would need more than the existing 5.5 m/s² junction limit after allowing 0.15 s to react. A driver already braking for the signal keeps braking. A car first placed on an amber or red approach starts at a speed from which it can stop. The signal can only reduce the acceleration allowed by other traffic and junction checks. Green releases that restriction. A queue, conflicting turn or blocked exit can still hold the car. Manual controls go straight through the existing driving physics.

## Portable checks

`bash tests/check-medinacycle.sh` checks phase edges, repeated cycles, resets, damaged control data, a small map, all seven approaches, four slips, amber decisions, a following queue and manual driving with and without traffic. It measures the front corners from published poses against the original map nodes. The disabled run moves one signal by 1 m in memory.

The traffic scenarios no longer wait for a car to happen to arrive. The test includes `Motion.cpp` and is built with `-fno-access-control`, as the release probe is. It places the car it follows on the approach lane through the same steps as `trySpawn`: style, speed scale, headway, turn and fitted spawn speed come from the run's own random stream, and other cars within the 16 m spawn spacing make way. The Street 181 car goes onto both the active and the disabled run from the identical reset, and gets the same ID in each. Each boulevard through lane gets one car 45 m back at 30 s, and the queue head is still read at 42 s. The two amber arrivals are placed one tick before their selection second at the old points. All published-pose measurements, thresholds and seeds are unchanged. With traffic, the gateway drive also counts red time spent directly behind any car queued at the eastbound bar, using the Street 181 following rule (within 1 m laterally, 0.5 to 5 m bumper space). Until 13 December 2026 only the first queued car found was considered, which on the two-lane approach could be in the other lane.

Random arrivals shift with every traffic change, so the hold and release events are also composed. `gatewayQueue` starts the Cruiser at the original approach point at 30 s, with default traffic, and places one car 12 m short of the bar in its lane. It must stand for more than 3 s at the bar or behind that queue, cross only on green heading east, and reach u > 40 m by 70 s. The Street 181 follow runs twice. The real seed 7 drive keeps its hold checks from 15 to 29 s, then must cross on green and pass v = 4 m before the crossing red at 48 s. A second run places the leader 15 m short of the bar with no other traffic and keeps the original 39 s limit. The real 165 s gateway drive stays uninjected: any crossing must be on green heading east, and a red hold there must be released. Running `gatewayQueue` or the placed follow on the disabled site fails on the red crossing check.

On Hostman Linux the seven red approaches stopped 1.24 to 1.29 m short. Peak deceleration ranged from 1.93 to 2.50 m/s². A separately tracked traffic car crossed at 2.23 s with the site disabled and 29.93 s with it active. Two amber regressions cover a late arrival and a fast turning car. They stopped 0.90 and 0.87 m short and cleared on green. The Cruiser held 2.00 m behind a real Street 181 queue leader.

With default traffic, G held for 7.30 s and crossed the eastbound bar at 150.76 s. It travelled 1,726.4 m in 165 s. On 13 December 2026, after later turn and graph changes, it held 3.76 s behind a queued car, crossed at 153.81 s and travelled 1,643.8 m. The standard `bash tests/check-drivestarts.sh 240` run covered 1,615.9 m from V and 2,428.4 m from G with zero hits or off-road ticks. On Hostman Linux at 06ad519 and at 351736d, the composed gateway queue held 11.6 s behind the placed car and crossed at 53.8 s. The placed follow cleared at 37.99 s. The real follow passed v = 4 m at 38.10 s at 06ad519 and 39.71 s at 351736d, where its leader brakes for a turning car in the box at 33.5 s. The real gateway drive at 06ad519 reached the bar 2.78 s before green and crossed at 154.38 s. At 351736d it stalls for about 60 s longer in a queue near world (−842, −464) and does not reach the site within 165 s. That queue is outside this junction and is recorded as a separate traffic issue. These checks exercise the portable simulation. The App and visible signal heads are separate integration work.
