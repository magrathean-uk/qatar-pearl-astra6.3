# Leaving room for traffic on the St Regis arrival

On Linux at `03f6eae`, four full-world J drives were still short of the
hotel at 205 seconds. The Cruiser had slowed for a crossing car, then
closed the space that car needed to finish crossing.

## Who was waiting

* On Street 110, cars 3 and 46 stopped on lane 2725 just before connector
  6273. Car 43 got 0.6 m into it. The crossing and the through movement
  (6269) have equal priority. Although the crossing continues almost
  straight, its short connector shifts sideways. As the car rotates, a
  corner sweeps much closer to the Cruiser than its original side did.
  Car 43 came inside the 0.25 m proximity cushion and stayed stunned.
* On the climb, car 79 was already 4.7 m into connector 11722, a left
  turn across the higher-priority through movement 11718. It braked for
  the approaching Cruiser. Between 78 and 79 seconds, the Cruiser moved
  into the space needed for the rest of the turn. Under light throttle
  the Cruiser then crept uphill at about 0.043 m/s. The odometer reached
  467.61 m even though the crossing never cleared.

All four drivers reported the player as leader (`-1`, wait ID
`4294967295`) with no junction yield in force. In a diagnostic replay
their selected paths all failed the 0.45 m clearance sweep against the
stopped or creeping Cruiser. Traffic sees the real player and its
forward projections. J drives through the pedals and wheel, so it has
no `Motion::autopilot` wait edge to complete a queue cycle. Neither a
priority override nor a timed release would make the space safe.

## Guidance

The driver keeps the vector from the nearest route point to each
projected traffic position. A vehicle heading into the lane has a
negative dot product between its heading and that vector. J leaves
another half Cruiser length (2.475 m) for the vehicle to cross if its
body enters the lane envelope now or at the 0.4 second projection.
The existing following rule still handles same-direction traffic.
A minimum lateral heading component of 0.25 excludes nearly parallel
oncoming cars.
This reserve feeds the existing speed and braking calculations. It drops
out when the car heads away, while the usual body clearance still applies.
Longer forecasts keep their original braking behaviour.

The shared traffic rules, player physics, steering, route, 40 cm gardener
offset and free-road target speeds are unchanged.

## Regression

`bash tests/check-arrivalqueue.sh` builds the existing 120 Hz arrival test
with the four incident runs. It selects a crossing driver by position
and heading, then follows that ID from the left of the Cruiser until it
drives clear to the right. This catches a replay that misses the original
crossing because an earlier traffic interaction changed its timing.
The test also requires the usual road, obstacle, comfort, approach and
30-second stationary brake checks. The five original controls still run
with `bash tests/check-arrivaldrive.sh`.

| Seed | Crossing car | Old distance at 205 s | New arrival time | Minimum gap to that car during crossing |
| --- | ---: | ---: | ---: | ---: |
| 116351795 | 3 | 58.41 m | 120.60 s | 2.834 m |
| 608723301 | 43 | 58.25 m | 124.53 s | 1.495 m |
| 659870306 | 46 | 58.33 m | 124.89 s | 1.336 m |
| 600161220 | 79 | 467.61 m | 121.75 s | 1.302 m |

Each Linux replay covered 597.69 m, reached 28.52 km/h and held the
bay for a further 30 seconds. Across the complete drives the smallest
gap to any moving traffic was 0.364 m and the smallest gap to a parked
car was 8.821 m. Peak braking was 0.359 g. There were no hits.
