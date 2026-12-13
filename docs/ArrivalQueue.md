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

This crossing correction left the shared traffic rules, player physics,
steering, route, 40 cm gardener offset and free-road target speeds unchanged.

## Regression

`bash tests/check-arrivalqueue.sh` runs the four original crossings at
120 Hz before the upper circle case. It selects a crossing driver by position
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

## A blocked exit at the upper circle

On `6f9d905`, seed 144171462 missed Q5288. At 205 s the Cruiser
had covered 537.04 m, with a minimum traffic gap of 0.422 m. It was
creeping uphill at 0.043 m/s behind car 78. Car 78 was queued behind
89, which was waiting for 84. Car 84 was waiting for 89. Car 81 was
also waiting behind 84 on the circle. Neither driver at the front
reported a junction yield.

Car 89 had stopped 1.23 m before its entry turn on lane 4752. Car 84
was circulating on connector 12903. It could only select the downhill
exit 12898 on reaching link 4257, which has just 0.62 m between turns.
In the meantime 89 started forward. The entry and exit centrelines
miss each other. The exit is tight, but the entry 12899 is gentle enough
to miss the existing tight-entry priority check.

Both vehicles were 5.30 m long. Their minimum body gap fell to 0.028 m
as 84 turned. Once stopped, 84's remaining turn passed within 0.136 m
of 89, inside the 0.15 m passing margin. Driving 89 forward would
overlap 84 by 0.300 m. I measured these two sweeps separately at
0.0625 m intervals with the other vehicle stationary.

`mustYield` in `Motion.cpp` now looks one connector further round the circle
for an entrant below 1.5 m/s whose nose has reached the give-way line.
It reserves a possible tight exit onto the opposing lane of the same
road only when less than one circulating car length remains between
turns. The circulating car must be moving forward at 0.3 m/s or more,
with its nose within two seconds of the turn. Once it reaches the link,
the usual checks for the chosen movement take over. This applies
independently of J. It changes no route, throttle calibration,
collision margin or reverse rule.

The same `bash tests/check-arrivalqueue.sh` now includes this fifth
drive. The test picks out the stopped entrant and the moving car on
the circle by position and speed before the exit choice. It tracks
both IDs until one is driving down the ramp and the other is on the
circle. The Linux replay saw 89 and 84 clear each other by 0.181 m.
The Cruiser reached the bay after 597.66 m in 123.33 s and held the
brake for another 30 s. Minimum gaps were 0.381 m to traffic and
8.823 m to parked cars. Peak braking was 0.333 g with no hits.
