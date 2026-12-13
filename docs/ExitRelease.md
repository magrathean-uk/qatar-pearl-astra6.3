# Pearl Boulevard exit

Start 9 on seed 3201 covered 5,886.5 m in 1,200 s, up from 571.3 m.
The longest stop fell from 1,157.2 to 0.2 s. The other 19 endurance
rows matched the original summary in every field.

Start 9 in `assets/spawns.txt` is Pearl Boulevard. The desktop app uses
the default Motion seed, 12345, including on reset. Seed 3201 is an
alternate traffic stream. The world replays use Hostman Linux, C++20
at `-O3`, density 1 and the normal 120 Hz controls.

## Why the queue stayed put

On `0857b60` the pilot stopped at 42.8 s behind a pair of cars from
neighbouring lanes of the same approach. Snapshots at 8, 20, 40, 60 and
80 seconds of waiting showed the same reciprocal wait. The pilot was
behind the cycle, so changing its own priority would not help.

In a separate instrumented copy I traced the decisions before the stop.
Car 69 was taking a tight exit and car 14 was closing from behind on
the adjacent lane. The two connectors have different destinations and
their centrelines do not cross. The turning body's corner reaches into
the through lane before the lane search recognises the other driver.

At 27.675 s the faster car was doing 13.99 m/s. Its neighbour was
0.28 m short of the turn at 5.27 m/s. The forecast in which both
drivers brake looked clear. The forecasts for continued motion and
for the neighbour following its turn both showed a conflict. The
ordinary pair check first braked at 27.758 s. By 29.26 s the two
cars were stationary with just 0.135 m between their bodies. Neither
forward sweep was clear. Each driver's first 0.25 m withdrawal sample
also failed the existing 0.30 m planning margin.

## Decision

In `brakeForPair`, the faster driver checks for a conflict between
two different lanes of the same approach when exactly one of the
chosen turns is tight. The slower driver must still be moving.

* When the slower driver takes the tight turn, the driver closing from
  behind anticipates it if it can start before the next decision.
  Both the turn and continued-motion forecasts must predict overlap.
  Once the neighbour enters its turn, this check can only renew a wait
  for that driver. Checking only before entry left the queue stuck.
  Starting new waits halfway through the neighbour's turn changed the
  start 3 replay by 144 m. Renewing the existing wait avoided both.
* When the faster driver takes the tight turn, its nose must have
  reached the turn and the slower driver must already be turning
  alongside it. The faster driver yields if the existing turn forecast
  predicts overlap. This is the other order of arrival in
  [NoseClear](NoseClear.md), start 6 on 2022. The two traffic cars
  originally stopped with only 0.100 m between them, both unable
  to withdraw.

The check runs only with an active pilot sweep. The normal pair brake,
withdrawal checks, collision margins, route selection and traffic
population rules are unchanged. Manual control needs no new state.

In the revised world trace car 14 applied the pair brake at 27.675 s
and renewed its wait at 27.758 s, when car 69 was 0.14 m into its
turn. At 36.48 s car 69 could use the normal checked 1.50 m
withdrawal. Car 14 cleared the fork before the pilot reached the queue.

## Replays

`bash tools/measure/endurance.sh 1200 "12345 3201" "1" 8` covered
123,890.4 m across the ten starts per seed, up from 118,575.2 m.
All 20 drives had zero hits, fixture contacts and time off road. None
exceeded 30 s continuously below 0.3 m/s during the measured window.

`bash tests/check-exitrelease.sh` uses the existing fleet observer with
all pairs, intermediate poses, step sizes, braking and moving-car
counts enabled. The 75 s checkpoint catches a late release. On stock
only 9 / 3201 failed, with 571.3 m at both 75 and 120 s. It now covers
890.3 m and 1,239.6 m respectively. Both controls retained their stock
distances and gaps over the 120 s check.

`bash tests/check-exitrelease.sh --long` produced the following 1,200 s
results with 11,170 barrier faces and 17,466 fixtures. There were no
hits, fixture contacts or overlapping pair samples. Peak traffic braking
was 9.50 m/s² in each drive.

| Start | Seed | Distance (m) | Longest stop (s) | Player gap (m) | Fleet gap (m) | Largest step (m) |
|---:|---:|---:|---:|---:|---:|---:|
| 9 | 3201 | 5,886.5 | 0.16 | 0.497 | 0.294 | 0.194 |
| 9 | 12345 | 5,804.3 | 0.60 | 1.073 | 0.283 | 0.191 |
| 7 | 3201 | 6,707.7 | 29.77 | 0.363 | 0.114 | 0.232 |

The extended check also repeats the 900 s NoseClear drive from start 6
on 2022 with the same motion checks. Distance rose from 3,026.1 m to
6,263.8 m and the longest stop fell from 536.42 s to 7.47 s. The
minimum player and fleet gaps were 0.217 m and 0.145 m. No pairs
overlapped, the largest step was 0.227 m and peak braking was
9.50 m/s². All six original `check-noseclear.sh` drives passed.

## Separate observations

Start 7 on 3201 was still stopped at the 1,200 s cut. Extending the
stock and revised drives to 1,260 s gave identical wait snapshots and
89.8 s stopped at the end. The pilot waited for 1091, then the chain
ran through 1075, 1055 and 1129 to 1123, held at a metered loop
(`why=7`). The new tight-exit check made no additional braking
decisions on this drive. The loop remains unresolved.

`check-meet.sh` fails identically on stock and this change. Start 1
passes the bend but misses the required encounter within 10 m in
the test area. Its 300 s replay covered 2,156.9 m without hits. The
other two encounters passed. The test and its clearance criteria are
unchanged.
