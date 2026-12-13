# A stopped follower at a merge

Start 2, seed 2004, stopped at 2,644.9 m after 176 s with the full fleet,
fixtures and barriers. At 390 s the Cruiser had been stationary for 213.9 s.

The Cruiser and car 301 were on the same through approach. Car 388 was
0.64 m short of a 109° left turn into their exit. The through movement has
priority. The arrival estimate gives even a stopped driver 1.5 m/s, so
301 appeared to be only 5.45 s from its turn, inside the 6.5 s gap.
In fact it was 7.06 m behind the Cruiser, which was waiting for 388.
The leader search stopped at the Cruiser and missed the final wait.

I measured the bodies separately in the stopped scene. The Cruiser's
predicted sweep first intersected 388 after 2.50 m and reached 0.731 m
of overlap. Sampling the other movement every 0.0625 m, the 5.20 × 2.00 m
turning car cleared the stationary Cruiser by 1.001 m and its 4.90 × 1.85 m
follower by 8.039 m. The turning car could safely clear the junction first.

In `mustYield`, a stationary follower on the same lane behind the pilot
can no longer claim that gap while the pilot is stopped for the deciding
driver. Both waits must be close enough for the normal standstill gap.
The driver checks the selected turn at 0.125 m intervals against both
bodies, with 0.45 m extra around the turning car for the Cruiser and
0.40 m for its follower. Each decision checks again as the car pulls away.
This changes only the priority estimate. Occupancy, exit space, following,
braking, pair checks and the [earlier queue recoveries](NoseClear.md) remain
in effect.

## Linux replay

`bash tests/check-queuetriangle.sh` reuses the full-fleet rectangle monitor
for 220 s. The original code failed with a 43.91 s stop at that point.
Add `--long` for 900 s. Run `bash tests/check-noseclear.sh` for the six
earlier 900 s cases. These use the shipped starts, density 1 and 120 Hz
steps with the world fixtures enabled.

On the revised drive the Cruiser reached 2,880.4 m at 220 s and
3,847.1 m at 390 s. An independent replay selected the nearest stopped
crossing car and aligned follower at 183.092 s and tracked them by stable
ID. Car 388 moved its first metre by 185.033 s, the Cruiser by 191.258 s
and car 301 by 195.642 s. In the 25 s from selection the minimum gaps
were 1.102 m between 388 and the Cruiser, 2.105 m between the Cruiser and
301 and 8.190 m between 388 and 301. None of the three footprints
intersected a road barrier in that interval.

At 208.092 s the follower had reached the Cruiser's former position and
was in a separate three-car wait with 400 and 127. The existing traffic
recovery cleared it. At 219.375 s car 301 had moved 18 m from its initial
position and was travelling at 10.42 m/s, still within the live fleet.

The following independent measurements include interpolated midpoints
between ticks. Gaps are minimum separating-axis distances in metres for
full-size rectangles on the same deck. A stop is continuous speed below
0.3 m/s. The Cruiser crept briefly during the release, so its longest
continuous stop at this junction (9.33 s) is shorter than the time to move
a metre. The longest stop on the drive came later, near 277 s.

| Start | Seed | Metres in 900 s | Longest stop (s) | Cruiser gap | Traffic gap |
|---:|---:|---:|---:|---:|---:|
| 2 | 2004 | 5,924.9 | 11.07 | 0.584 | 0.153 |
| 8 | 64 | 3,283.1 | 4.25 | 0.478 | 0.324 |
| 4 | 2011 | 5,812.0 | 2.06 | 0.241 | 0.255 |
| 4 | 2026 | 5,715.4 | 9.94 | 0.194 | 0.331 |
| 6 | 1993 | 6,233.9 | 3.43 | 0.389 | 0.039 |
| 6 | 2022 | 6,278.4 | 2.06 | 0.423 | 0.146 |
| 6 | 64 | 6,013.4 | 14.88 | 0.289 | 0.092 |

All seven finished moving. Across 756,000 steps there were no recorded
hits, fixture contacts, road departures or overlapping vehicle pairs.
The largest traffic displacement was 0.2335 m per tick and peak braking
was 9.50 m/s². The six previous drives matched the original monitor's
published distances, stops and gaps at tick boundaries. These results
cover the seven Linux replays with 17,341 fixtures and 9,484 barrier faces.
