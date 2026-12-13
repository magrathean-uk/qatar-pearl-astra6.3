# Clearing stopped traffic at junctions

Six 900 s drives from the extra stress set stopped for more than 30 s on the
one-carriageway graph. The fixes are private traffic decisions in Motion.cpp.
They leave the map, parking, pilot, traffic density, random draws per turn,
spawn and removal rules, grade checks and collision response unchanged.

## What held the queues

* **Opposing traffic, key 8.** The oncoming driver had stopped for a projected
  Cruiser position. Below 1 m/s that projection disappeared, so the driver
  accelerated into the 0.25 m contact cushion. Each frame renewed the stop
  without recording a leader. A stopped driver in a mutual wait now remembers
  the Cruiser while the opposing body still obstructs its predicted sweep.
  The existing pass and reverse checks can then release the pair. In this
  encounter the driver backed through its incoming turn.
* **Occupied spur, key 4.** The 22.10 m driveway had nominal standing room
  for two vehicles. The first had reached its final stop 17.70 m along the
  lane, inside the 11 m exit check beyond the 6.78 m trim. It had no onward
  route, so the wait could never form a cycle. A queue waiting on a stopped
  terminal occupant can use the existing alternative-turn check before
  entering the junction. Both blocked drivers found a clear through turn.
* **Opposing queue, key 6, seed 1993.** A turning car stopped 0.096 m from
  a stationary approach waiting for space in its exit. The retreat could
  not start. When that approach is already waiting for the turning driver,
  the latter also uses the existing turn-selection braking forecast. This
  leaves room to withdraw without changing the reverse clearance.
* **Crossing turns, key 6.** Half-metre samples missed the passing driver's
  rear corner on seed 2022. The same spacing underestimated how far a queue
  should withdraw on seed 64. When both drivers are on connectors at the
  same junction, the pass decision and queue withdrawal sample at 0.125 m.
  On seed 2022 the driver with the clear sweep went first.
  On seed 64 one driver reversed onto the approach. The other driver's
  permission to pass then expired every other decision because the waiting
  car was neither alongside nor head-on. During recovery the turn can keep
  that permission while the approach to the same junction remains stopped
  for it and the 0.4 m sweep still clears.

## Reproduction

Run `bash tests/check-noseclear.sh` on Linux. It builds the existing
`QueueRecoveryTest.cpp` fleet monitor once with world fixtures, then drives
the six cases with up to six jobs. Each uses a shipped start, density 1 and
108,000 consecutive 120 Hz steps. The monitor checks every traffic pair
and nearby Cruiser clearances using oriented rectangles. It applies the
existing limit of 30 s continuously below 0.3 m/s, and checks for hits and
fixture contacts. An independent run using `tools/measure/drive.cpp` also
checked road departures and tracked traffic motion by stable ID.

## Linux results

The baseline is the supplied 900 s stress run at density 1. The revised
runs used 17,341 fixtures and 9,472 barrier faces. The two gap columns are
minimum separating-axis gaps after the change, in metres.

| Key | Seed | Metres before → after | Longest stop before → after (s) | Cruiser gap | Traffic gap |
|---:|---:|---:|---:|---:|---:|
| 8 | 64 | 419.8 → 3,283.1 | 849.9 → 4.25 | 0.478 | 0.324 |
| 4 | 2011 | 2,319.7 → 5,812.0 | 537.9 → 2.06 | 0.241 | 0.255 |
| 4 | 2026 | 2,926.2 → 5,715.4 | 457.8 → 9.94 | 0.194 | 0.331 |
| 6 | 1993 | 4,323.6 → 6,233.9 | 323.2 → 3.43 | 0.390 | 0.039 |
| 6 | 2022 | 6,189.0 → 6,278.4 | 34.0 → 2.06 | 0.424 | 0.146 |
| 6 | 64 | 5,785.9 → 6,013.4 | 71.0 → 14.88 | 0.289 | 0.092 |

All six finished moving. Over 648,000 steps there were no overlapping
traffic samples, driver hits, fixture contacts or time off road. The largest
traffic step was 0.2335 m and peak braking was 9.50 m/s².

Arrival times can affect later route choices. On the separate 1,200 s
control from key 7 with seed 12345, the longest stop rose from 6.59 s to
19.39 s and distance rose from 6,777.6 m to 6,793.3 m. These results
cover the focused drives on Linux. They do not establish fleet-wide
behaviour for other seeds or platforms.
