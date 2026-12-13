# Last space in a shared terminal lane

A short feeder with one exit can leave a waiting car across the junction behind it.
On the shipped graph three approaches lead into 2933. Its only turn, 11652, leads
to 2931. Another road, 3484, enters 2931 directly via 11653. From 11652 there
are 12.89 m of standing room. Two full-sized cars need more than that.

On the first Mac G drive, car 1152 entered via 7522 despite a full terminal.
The first look-ahead fixed that queue, but it also changed unrelated arrivals.
On the later wait-gated build, 1168 stopped 1.8 m into 2933 with 1163 in the bay.
Car 1152 then waited at the exit of 855 and the Cruiser stopped behind it.

The two contenders first appeared on 3483 and 2935. Neither spawned in
the feeder. At 860.191 on the traffic clock, 1163 was on 855, 0.446 m
short of 7522 and moving at 5.084 m/s. Car 1168 was at 46.612 m on 2935,
0.707 m before turn 7527. Waiting for 1163 to enter the connector left
1168 too late to take 7527 with the required 0.25 m margin. The two cars
needed 15.10 m between them. In the instrumented replay, 1168 turned
through onto 853 and 1163 reached 2931. The direct turn was a separate
way to lose the same space.

## Decision

`avoidFullSpur` calls `avoidFinalBay` for traffic on lane entry and each driver
update. It takes the existing reference into `cars`. No public interface changes.

* On approach to a fork, look one forced link ahead. The link must have less than
  one car's standing room before its stop line, even before deducting the entry
  trim. The destination must have no exit and enough room when empty.
* The **last turn** must have a conflicting connector from another lane to the
  same destination. Several approaches to the feeder alone do not qualify.
  This leaves the ordinary Qanat arrivals from 1874 and 1818 alone.
* Count cars in the terminal and on each short feeder, including connectors
  already entering them. Use each car's length plus 2.5 m. A direct arrival
  only needs this extra check when a short feeder has a claim.
* A driver can lose the last through turn before reaching the chosen connector.
  On 2935 the last through option starts at 47.32 m and the straight connector
  starts at 53.31 m. For nearby arrivals on the through network, check whether
  the car can still turn away after one decision interval. Allow 0.11 s as in
  `forecastOverlap`, with up to 2.2 m/s² acceleration. Count a car that will
  reach the chosen connector or lose its last alternative in that interval.
  A driver already on the forced feeder counts once, even with a turn chosen
  into the terminal. Counts come from the current fleet and turn choices.
  A change of route releases the space immediately.
* Start checking at the larger of one standing space and comfortable braking
  distance plus half the car length. Summing both distances diverted a compact
  8.43 m before the line, when it could still wait and reassess. If storage
  falls short, choose the straightest gentle through turn still at least
  0.25 m ahead and clear permission to follow the old turn.
  Braking, priority, exit clearance and swept-body checks still apply. A driver
  without an alternative keeps the existing hold.

## Spawn admission

The normal 16 m clearance can still admit a terminal spawn 19.33 m from
a driver past the split, or 16.64 m from a car on 7522. That driver has
no remaining alternative. Spawn protection requires a separate hook in
`trySpawn`. Check `finalBaySpawnFull(r.path, c.hl)` after choosing the
candidate's style and before allocating an ID. Skip it if it would take reserved
space. Check the same storage for a spawn on the feeder itself. The terminal
check finds relevant feeders in the live fleet without a reverse graph search.

Route decisions consume no random draws. A rejected spawn retries through the
existing loop. Passing, removal, manual controls and the pilot are unchanged.
No check can withdraw a turn already in progress.

## Reproduction

Run `bash tests/check-finalbay.sh` on Linux. The mapped fixtures cover the
three feeder approaches, the direct turn, the two ordinary terminals, the
interval between turns, release of a claim and the original occupied-exit hold.
Two-car races include the measured positions, speeds and vehicle sizes.
They run at 120 Hz in both update orders with the player stationary.
Body gaps are measured at ticks and midpoints. Each race requires one car in
the terminal and the other clear on a through lane. The original through-lane
replay also runs with the pilot driving and with a stationary obstruction.
