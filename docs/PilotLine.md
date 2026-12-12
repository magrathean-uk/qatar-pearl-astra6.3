# Hands-free steering on narrow right turns

The Land Cruiser followed the correct roads but cut six inside corners. On the
quiet Qanat drive the first two appeared after 273 and 359 seconds. Two more
followed at the Gewan service loop. The Medina drive repeated a pair of turns
about every 90 seconds. The centre briefly left the mapped road strips even
though the [junction fillets were paved](RouteClearance.md).

## Steering

The driver pursues the first route sample far enough ahead of the rear axle.
Samples are 1.5 m apart, so that target can be almost another 1.5 m into the
turn. At the first Abraj corner the body centre was already about 0.4 m inside
the planned curve as the driver entered it.

* Mark narrow right turns over 1.3 radians where both lane centres are less
  than 1.8 m from the right edge. Use the fitted connector's clearance. It
  must clear solid obstacles and either come within 0.5 m of the road edge or
  turn through at least 90 degrees.
* Where the curve has less than 0.5 m clearance, shorten the target distance
  by 1.45 m, the distance from the rear axle to the body centre. On turns
  through at least 90 degrees with more room, use half a sample (0.75 m).
  The smaller adjustment limits the change in arrival time on repeated laps.
* Keep the existing 4.5 m minimum on connectors already classed as too tight
  for the steering lock. At walking pace in traffic, a later turn there sent
  the nose wide on the far side of the Gewan loop.
* Apply the same target rule to the driver's forecast of the body sweep.
  The driver still steers, brakes and accelerates through the normal controls.

Lane points, route selection, traffic rules, traffic pair forecasts, collision
checks, vehicle dimensions, speed limits and road boundaries are unchanged.

## Linux results, 12 December 2026

All 40 drives ran at 120 Hz with 17,411 world fixtures. The baseline is the
full 40-row section of `islands14flow.log` at `af36915`. Each row below covers
all ten starts. Distances and times sum the reported journey values.

| Traffic | Seed | Seconds per start | Centre off road, s before → after | Distance, m before → after | Longest stop, s before → after |
|---|---:|---:|---:|---:|---:|
| None | 12345 | 1,200 | 7.017 → 0 | 65,370.5 → 65,334.7 | 0.2 → 0.2 |
| Normal | 12345 | 1,200 | 5.800 → 0 | 58,625.4 → 58,682.4 | 16.6 → 14.3 |
| Normal | 451 | 600 | 2.225 → 0 | 36,245.7 → 36,539.2 | 13.7 → 9.2 |
| Normal | 3201 | 600 | 2.175 → 0 | 36,520.3 → 36,455.3 | 8.0 → 9.3 |

No impacts or fixture contacts occurred. The 30 normal-traffic drives gained
285.5 m overall. Individual changes ranged from −78.7 m on key 1, seed 3201,
to +301.0 m on key 4, seed 451. The quiet drives lost 35.8 m overall.
The separate 1,200-second quiet clearance check found no body corner off paving.

The independent traffic matrix found no overlapping pair samples over
2,880,000 ticks. The smallest reported player gap was 0.148 m and the smallest
traffic gap was 0.001 m. The five focused traffic checks averaged 29.0 to
50.2 moving cars per drive against the existing floor of 20.

The one-second traces still pass all six locations in the original direction.
The two Abraj turns appear four times each, the two Gewan turns eight times
each and the Medina turns 34 and 33 times. These counts group samples within
3 m and about 31 degrees of the original heading, allowing five seconds
between samples of the same visit. Road status is checked at every physics tick.

## Reproduction

`bash tests/check-apline.sh` drives five mapped approaches covering all six
turns at 120 Hz, with traffic off and at normal density. It checks the centre
after every step, requires the expected traffic state, and checks headings
and locations in order through each turn and its exit. The Gewan approach
starts before the long bend so the normal route memory selects the service
road. The test uses the public Motion API. Compiled against the original
`af36915` driver, it reproduced all six departures on quiet roads. Both
densities reached every gate with zero off-road ticks on the revised driver.

For the full comparison use `bash tools/measure/endurance.sh 1200 '12345' '0 1' 20`,
then run the printed output directory's `drive KEY 600 1 SEED` for all ten keys
and seeds 451 and 3201. Run `HOSTMAN_JOBS=20 bash tests/check-pairclear.sh --matrix`
for the independent body separation check.
