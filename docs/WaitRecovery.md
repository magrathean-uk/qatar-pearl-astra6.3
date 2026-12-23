# Recovering stopped tourist traffic

I reproduced all six holds on the Street 110 checkout (`fa2b2cd`), with
17,273 fixtures and 10,819 barrier faces. A car could be clear of the
driven path and still block the broad lane search. In other cases the
bodies really did block each other. Both need a check of the chosen
movement before a driver takes the gap.

## When a queue can move

After ten seconds of stopped pilot time, follow the current wait edges
by stable vehicle ID. Every traffic car on the chain must have been
waiting at less than 0.1 m/s for at least 1.5 seconds of physics time.
The older idle counter runs at 0.55 to 0.86 of real time, depending on the
decision interval. The recoveries that start on it were tuned that way:
with real seconds, 100 drives of 300 s came out no better and four
recorded replays stopped working (`check-backingpeer`,
`check-arrivalqueue`, `check-opposingturns` and `check-meet`). `Car::stood` is the same wait in
physics time, for comparing two cars. A missing, moving or reversing vehicle breaks the chain.
If the chain repeats upstream, only the repeated part may use the new
cycle decisions. If it returns to the pilot, the pilot is in the cycle.

* A stationary driver can leave a gap for one named passer for four
  seconds, including after a withdrawal. This works even when the passer
  is alongside another car. Each evaluation checks that the yielding
  vehicle is stationary, checks the current sweep with 0.40 m extra
  space, and retains predicted obstacles, junction rules and braking.
  Traffic samples its route every 0.125 m. The pilot uses the normal
  steering prediction, starting at the actual pose.
* A follower converging on the same exit can join the checked withdrawal
  if it is aligned, behind and waiting for the vehicle in front. The
  existing plan checks the line together, then each driver checks each
  reverse step at 1 m/s. A stopped pair can also use the existing open
  branch search while still on the approach. A valid choice needs room
  through the exit and must pass the ordinary give-way checks.
* [QueueTriangle](QueueTriangle.md) still handles its original close
  follower at two seconds. A stop line can hold the follower farther
  back even though its nominal arrival wins priority. After ten seconds
  the same three wait edges can release the turn if the sweeps also
  clear other stationary traffic within 16 m. The pilot margin stays
  0.45 m. This changes only the arrival comparison.

One conflict needs earlier action. On adjacent lanes of one approach,
if the other driver is already braking at the pair limit for us at a
standstill gap, waiting for both pair forecasts can leave no space to
withdraw. Check the existing braking forecast while both are approaching,
or the existing turn forecast once the neighbour is turning. This applies
only in pilot mode. The acceleration limits and collision margins are
unchanged.

## What moved

* **2 / 1993**. At 21.808 s in stock traffic a protective stop took a
  car from 2.487 m/s to zero in one tick. The revised pair decision at
  20.633 s avoided it and changed the later arrivals. With that earlier
  decision disabled in a diagnostic build, the original merge still
  recovered. The converging followers backed together after 10.02 s
  of pilot hold. The longest stop was 11.94 s.
* **2 / 2022**. A withdrawing driver reclaimed the gap before the other
  car cleared it. Later the pilot was already passing one car when a
  second stationary neighbour caught the lane search. Separate, checked
  handovers let the first driver and then the pilot through.
* **2 / 2004**. A turn across the next lane stopped with only 0.028 m
  separation, inside the per-step reverse cushion. The turn forecast at
  154.01 s preserved the space to manoeuvre.
* **2 / 2011**. A withdrawal opened the first turn. The next short
  approach left 0.36 m before commitment. A stopped pair could select
  the open through branch instead of turning back across the queue.
* **2 / 5762**. The conflicting follower was held behind the pilot at a
  3 m estimated gap. The first candidate turn crossed a third car.
  The later through movement cleared the stopped vehicles.
* **3 / 2004**. The pilot was behind an upstream cycle. Two opposing
  neighbours caught the same passing driver. Clearing each stationary
  body in turn let the queue drain. An experiment that advanced the
  upstream queue into a blocked exit caused another hold and was removed.

## Linux replays

The original observation windows ended with the pilot still waiting
in each case. The last four columns are from the revised 900 s
drives. Gaps are minimum separating-axis distances in metres.

| Start | Seed | Stock window (s) | Stock stop (s) | Travel (m) | Stop (s) | Pilot gap | Fleet gap |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 2 | 1993 | 172 | 44.03 | 5935.1 | 2.09 | 0.728 | 0.185 |
| 2 | 2022 | 97 | 43.32 | 5912.3 | 16.02 | 0.352 | 0.388 |
| 2 | 2004 | 206 | 44.07 | 5847.9 | 24.82 | 0.811 | 0.151 |
| 2 | 2011 | 224 | 44.73 | 5783.6 | 24.63 | 0.969 | 0.001 |
| 2 | 5762 | 267 | 44.47 | 5802.2 | 17.35 | 0.571 | 0.038 |
| 3 | 2004 | 455 | 45.47 | 5086.6 | 25.99 | 0.633 | 0.040 |

The original `QueueRecoveryTest.cpp --fleet` observer reported no hits,
fixture contacts or overlapping traffic samples on these six runs.
The extended check also found positive separation at the sampled
traffic midpoints. Maximum movement was 0.230 m per tick and peak
traffic braking was 9.50 m/s². The six previous NoseClear drives passed
at 900 s each, with a longest stop of 14.88 s and no hits, fixture
contacts or overlapping samples.

The smallest fleet gap on 2 / 2011 was already present in stock.
Recovery changes later traffic arrival times. These measurements cover
the listed journeys and do not guarantee a free path on every seed.

Run `bash tests/check-waitrecovery.sh` for the incident windows or append
`--long` for the full 900 seconds with a progress check at each earlier
split. Both use the existing fleet observer with the extra midpoint,
movement and braking checks enabled. Run `bash tests/check-noseclear.sh`
for the six earlier queues. No public API changes are required.
