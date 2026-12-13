# Leaving a roundabout from an inside lane

At the eastern Viva Bahriya roundabout the Cruiser was circulating on
the outside. A car one lane in chose a right exit while it was
alongside the Cruiser. The exit and the outer ring connector
lead to different lanes and their centrelines never cross. The front
corner of the turning car still swept into the Cruiser.

## First unsafe decision

The Linux G drive at density 1 and seed 12345 gave the following sequence
at 120 Hz. Path numbers identify the recorded map only.

| Time (s) | Observation |
| ---: | --- |
| 1079.0167 | The car was on 6547. The Cruiser was already circulating on 6552. |
| 1079.0250 | The car entered the 3.08 m link 449 and chose exit 6554. Only 0.27 m remained to the turn. |
| 1079.0333 | The car was braking for the Cruiser at 9.5 m/s². From 7.74 m/s even immediate braking needed 3.15 m. |
| 1079.1583 | The Cruiser also called for full braking as the turning body entered its corridor. |
| 1079.5000 | The traffic car reached the Cruiser's 0.25 m proximity stop. |
| 1079.6000 | The first of five impacts occurred. Both drivers then waited on each other. |

The error was accepting the exit. The driver had no room to yield once
it started turning. The existing short-link checks considered traffic
and an oncoming Cruiser, so they missed the parallel movement.

## Rule and integration

Include `InsideTurn.inl` next to `TurnClash.inl` inside `Motion::Impl`.
In the `blocked` lambda in `chooseClearTurn`, add
`|| insideTurnClash(test)` to the two existing Cruiser checks. The
caller's stopping-distance and route-choice conditions still apply.

Only consider an exit from a ring when the moving autopilot is alongside
and continuing round the same junction from an outer lane of the same
approach. Advance the traffic car using `predictStop`, including its
remaining decision interval, full braking and heading lag. Use
`turnclash::clash` to compare it with the simultaneous Cruiser poses
between full braking and holding speed. Keep the 0.25 m proximity
allowance on the Cruiser and the usual deck separation.

An overlap makes that candidate unavailable to the existing choice of
a clear through route. Here the car continues on 6551 into 452 while
the Cruiser reaches 453. The same route and traffic checks still apply
to the alternative. With none available the driver keeps the original
choice. The rule uses the existing pilot sweep, allocates no storage
on the heap and changes no controls, contact handling or random draws.

## Regression

Run `bash tests/check-insideturn.sh` on Linux after applying the hook.
The test restores the moving pair and two following cars on the real
map three ticks before the exit draw. It runs normal controls, dynamics
and collisions for four seconds. It checks the chosen routes, draw count,
progress, braking and body separation at ticks and midpoints. Controls
cover a slow driver, continued circulation, an obstructed alternative,
different decks, manual driving and a Cruiser already past the exit.

| Initial Cruiser speed change (m/s) | Base hits | With hook | Minimum gap (m) | Cruiser travel (m) |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 5 | 0 | 1.5653 | 33.07 |
| −0.5 | 8 | 0 | 1.5602 | 32.55 |
| +0.5 | 5 | 0 | 1.5665 | 33.51 |

The full Linux fixture drive at 1,180 s matched the base track through
1,079 s. The base stopped at 8,888.9 m. With the hook it reached
9,756.7 m, with no hits, fixture contacts or time off road.

A separate instrumented Linux run at `-O2` without world fixtures
reached the forecast once in 1,860 s. It took 17 prediction steps and
49 footprint comparisons before finding 0.2481 m separation at 0.425 s.
The pair stayed at least 1.5653 m apart over the next 13 s, including
the car's eventual exit on 6564.

Full fixture runs with the hook at `-O3`, density 1, one job, start G
and 1,860 s each had zero impacts, fixture contacts and time off road.

| Seed | Distance (m) | Longest stop (s) | Final speed (km/h) |
| ---: | ---: | ---: | ---: |
| 12345 | 15,137.9 | 8.3 | 29.1 |
| 7 | 14,907.9 | 8.3 | 37.4 |
| 3201 | 15,438.3 | 12.1 | 45.0 |
