# Clearing overlapping traffic turns

On the eastern map the stock engine overlapped two traffic cars in 13 of 30 drives. All 30 revised drives finished with positive separation between traffic rectangles, zero player hits, zero fixture contacts and no player stop over 30 seconds. The player covered 131,391.4 m, up 207.7 m. The longest stop remained 16.56 s.

## Where the vehicles met

I reproduced the [remaining queue recovery incidents](QueueRecovery.md#traffic-clearance) on Linux at `519c4d7`. On key 8, seed 12345, cars 234 and 244 overlapped at 219.025 s near (1569, 904). In the first 225 seconds alone their footprints intersected for 718 ticks. The minimum separating-axis gap was −1.968 m. Neither the player hit counter nor a scan limited to traffic near the player caught it.

A driver can learn its next turn after crossing the last safe braking point. At Viva Bahriya, cars 73 and 74 were side by side on different lanes. Each lane had about 0.5 m between the end of one turn and the beginning of the next. Both cars picked the same exit at over 6 m/s. By the time both drivers saw a leader, even full braking would leave their corners in the same space. Another case involved two stationary cars. One was still rotating towards its lane heading.

Changing arrival times can change subsequent route draws. To check the original encounters directly, I also used a temporary diagnostic build that drove with the stock functions up to the indicated time, then switched to the revised functions on the same live fleet. It retained the positions, speeds, routes and random state. The switch is absent from the engine and from both full matrices.

| Key | Seed | Pair | Switch at (s) | First stock overlap (s) | Stock gap (m) | Revised gap (m) |
|---:|---:|:---|---:|---:|---:|---:|
| 8 | 12345 | 234 / 244 | 218 | 219.025 | −1.968 | 1.201 |
| 5 | 12345 | 73 / 74 | 65 | 65.558 | −0.843 | 0.232 |
| 5 | 3201 | 34 / 43 | 41 | 41.350 | −1.089 | 0.732 |
| 8 | 3201 | 402 / 403 | 350 | 352.275 | −0.154 | 0.665 |

At 218.042 s car 244 stayed on the through road. At 65.200 s car 73 continued around the roundabout. Both choices happened before entering the unsafe turn. On this map the two conflicting exit connectors are 9990 and 9991. The earlier survey numbered them 9944 and 9945.

## Decisions in Motion.cpp

* Predict full, oriented traffic footprints on the chosen lane, connector and exit. Follow the same heading lag and lateral motion as the traffic model. Sample at most 25 ms apart, with shorter intervals at higher speeds. Include the last 0.3 s of heading adjustment. Compare heights within 1.3 m.
* On a link shorter than the braking distance, check the selected turn against a neighbour continuing through. If the stopping car would obstruct it, take the gentlest clear alternative into the connected road network. Keep the original draw and retain the original turn if there is no suitable alternative. The forecast never draws a random number.
* At each driving decision, compare continuing under current commands with braking at the next decision. Brake the deciding driver only when both forecasts conflict. Record the actual blocking car for the existing queue recovery logic. A blanket stop for either forecast created new locks.
* Before accepting each forward or reverse step, check both bodies over the same time interval. An axis must separate the endpoint projections on the same side. Allow for the curved travel of rotating corners beyond their chords, bounded by the corner radius times the squared heading change divided by eight. Subdivide turns larger than 0.08 rad and retain a 1 mm numerical margin. This covers linear interpolation of centres and shortest-arc yaw between physics poses. A rejected step leaves the route, pose and random state intact. The car stops and waits for clearance. This last check also applies at zero longitudinal speed.
* Keep both endpoints and intervening cells in an eight-metre spatial index. Each axis uses a 64-bit mask for the existing maximum of 60 vehicles. Check candidates in fleet order. Reject distant bodies once per sampled leader corridor and preserve the first matching leader at equal distances. Testing the corridor change alone reproduced the stock journey and overlap totals.
* On public one-way loops split by driveways, use the existing 17 m per car allowance when merging into a link without room for a whole car before the next stop line. Let the circulating driver clear the merge. In a stopped cycle of three or more drivers, check the far side of the Cruiser's predicted turn before planning a withdrawal. Let the traffic car finish braking before it reverses.

The public API, player control inputs, route selection for the player, map, fixtures, traffic density, spawn and removal rules and collision telemetry are unchanged.

## Full matrix

Both builds used the same 6,712-way eastern map, 17,428 world fixtures, normal density, ten shipped starts, hands-free controls and 120 Hz steps. Each run checked the public rectangles independently on all four separating axes. A sample counts one overlapping traffic pair on one tick. A stop means continuous player speed below 0.3 m/s.

| Seed | Seconds per start | Drives with overlap | Overlapping pair samples | Player metres | Longest stop (s) |
|---:|---:|---:|---:|---:|---:|
| 12345 | 1,200 | 7 → 0 | 8,313 → 0 | 58,454.7 → 58,625.4 | 16.56 → 16.56 |
| 451 | 600 | 2 → 0 | 18 → 0 | 36,106.8 → 36,245.7 | 13.68 → 13.68 |
| 3201 | 600 | 4 → 0 | 2,387 → 0 | 36,622.2 → 36,520.3 | 8.00 → 8.00 |

The table shows stock and revised metres followed by the revised longest stop in seconds.

| Key | 12345 | 451 | 3201 |
|---:|---:|---:|---:|
| 0 | 3,494.3 → 3,435.7 (7.30) | 2,184.5 → 2,210.1 (9.23) | 2,245.3 → 2,245.3 (0.22) |
| 1 | 7,307.3 → 7,339.2 (5.02) | 4,195.1 → 4,328.7 (0.21) | 4,330.5 → 4,319.7 (0.16) |
| 2 | 7,203.9 → 7,287.6 (0.16) | 4,799.5 → 4,799.5 (1.94) | 4,820.8 → 4,778.7 (0.16) |
| 3 | 6,087.2 → 5,995.1 (11.25) | 4,294.9 → 4,114.7 (0.57) | 4,376.1 → 4,376.1 (2.14) |
| 4 | 6,276.7 → 6,312.2 (16.56) | 3,246.7 → 3,246.7 (13.68) | 3,250.7 → 3,250.7 (6.47) |
| 5 | 4,302.9 → 4,546.4 (4.28) | 2,757.1 → 2,751.2 (0.16) | 2,739.4 → 2,702.6 (4.25) |
| 6 | 6,990.4 → 6,913.9 (5.88) | 4,392.5 → 4,392.5 (5.79) | 4,528.8 → 4,528.8 (2.11) |
| 7 | 6,746.2 → 6,746.2 (9.40) | 4,327.7 → 4,498.3 (2.28) | 4,480.4 → 4,480.4 (8.00) |
| 8 | 4,151.9 → 4,155.2 (6.31) | 2,431.3 → 2,426.5 (0.16) | 2,428.6 → 2,416.4 (1.88) |
| 9 | 5,893.9 → 5,893.9 (0.16) | 3,477.5 → 3,477.5 (0.16) | 3,421.6 → 3,421.6 (2.03) |

Ten individual drives lost distance. The largest loss was 180.2 m on key 3 with seed 451. Seed 3201 lost 101.9 m across its ten starts. The time outside the road-centre test rose from 10.1 to 10.2 s across 24,000 simulated seconds.

Across 2,880,000 steps the smallest measured traffic gap was 0.00107 m, when a stationary nose was still turning on key 0. The smallest player gap was 0.14846 m. Mean live traffic went from 46.16 to 46.14 cars. The mean moving above 0.3 m/s went from 37.85 to 37.41. Maximum movement per tick went from 0.236 to 0.237 m. Peak traffic deceleration went from 19.76 to 9.50 m/s². The results cover these journeys. An unexpected conflict between decisions can still require a protective stop.

For the CPU comparison I timed autopilot and physics only, with the map and normal traffic, excluding initialisation, world fixtures and the independent audit. Each of the ten default starts ran for 300 s twice per build with the order reversed on the second pass. Mean process CPU time on Linux Hostman at `-O3` went from 117.22 to 104.44 µs per step, down 10.9%. This measures portable simulation work only.

All ten 1,200 s traffic-free traces matched stock byte for byte. The portable tour, manual takeover and junction checks passed. The Isola test output also matched stock, including the 2,224 m causeway drive with no hits or road departures. Its separate 200° autopilot probe remained stationary for 90 s on both builds. The native app was outside this check.

## Reproduction

```sh
bash tests/check-pairclear.sh
bash tests/check-queue-recovery.sh --fleet 8 12345 225
HOSTMAN_JOBS=16 bash tests/check-pairclear.sh --matrix
bash tests/check-queue-recovery.sh --long
```

The default check runs five short drives. It also samples interpolated midpoints for close pairs and checks distance, moving traffic, braking and displacement by stable vehicle ID. All five reproduced overlaps against stock. The optional matrix builds once with the world's fixture providers. The original default queue recovery checks, long checks and single-drive fleet diagnostic remain available.

### After the Gewan junction survey

The through driver on key 0 was accompanied by a van that now uses the earlier exit at the fork. The original 30 second regression required another car to pass within 12 metres. With the new layout the first 287.8 m still exercises the two turning cars and their 30 mm minimum gap, but there is no such encounter with the driver. Probes through 35, 40, 45, 55, 60 and 65 seconds confirmed it. The 90 second run includes the roundabout. It covered 952.8 m, checked a vehicle 1.995 m away at the closest approach, also retained the original 30 mm pair, and recorded no overlaps. The test now drives the extra minute, requires 840 m instead of 250 m and keeps all five original movement, distance and overlap checks active from the first tick.

## One lane graph per roundabout

With the duplicate rings removed the first 90 seconds of the same drive still contained the 30 mm gap between two AI cars. The next car came within 12 m of the driver between seconds 90 and 100. The 125 second test retains the 840 m minimum at second 90 and adds a 950 m minimum at second 125. Both the original and the extra stretch have the same contact, moving traffic, braking and overlap checks.
