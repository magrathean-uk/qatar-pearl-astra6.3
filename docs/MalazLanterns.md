# Marsa Malaz causeway lanterns

The [bridge survey](MalazBridge.md) supplies the station of each lantern in film 01. Frames Q_2102 and Q_2122 show the proportions most clearly. The near left lamp in Q_2122 spans about 600 pixels from pavement to tip. Its head takes about 74 pixels including the socket and about 34 pixels across the widest part. At 7.95 m that gives a head about 0.98 m high and 0.45 m wide. The model uses a single tapered shaft, a low round foot, a turned socket, eight black ribs around a warm opal globe, a brighter upper shoulder and a stepped hood with a short spindle. All 17 use the same height above the paving. The left observations range from 7.42 to 8.11 m and the last two tops are hidden. There is no inferred ninth right lamp.

## Seats in metres

The origin is the east end of way 256498989 at (−158.87, −660.92). The axis is the unit vector along (142.23, −31.58), with positive d to the arriving driver's right. Each row retains the measured t. The only horizontal adjustment is across that axis. The fitted columns below and the common y of 0.14485 specify the contacts and both mesh origins.

| Lamp | t | Measured d | Fitted d | Change in d |
| --- | ---: | ---: | ---: | ---: |
| 1 L | −5.26 | −6.63 | −4.730 | +1.900 |
| 1 R | −6.60 | +6.35 | +4.730 | −1.620 |
| 2 L | −31.24 | −6.21 | −4.730 | +1.480 |
| 2 R | −29.25 | +6.61 | +4.730 | −1.880 |
| 3 L | −53.81 | −6.36 | −4.730 | +1.630 |
| 3 R | −53.23 | +6.49 | +4.730 | −1.760 |
| 4 L | −79.25 | −6.53 | −4.730 | +1.800 |
| 4 R | −79.49 | +6.43 | +4.730 | −1.700 |
| 5 L | −107.27 | −6.48 | −4.730 | +1.750 |
| 5 R | −106.35 | +6.51 | +4.730 | −1.780 |
| 6 L | −128.72 | −6.41 | −4.730 | +1.680 |
| 6 R | −128.19 | +6.41 | +4.730 | −1.680 |
| 7 L | −153.43 | −6.46 | −4.392 | +2.068 |
| 7 R | −153.62 | +6.39 | +5.086 | −1.304 |
| 8 L | −177.99 | −6.73 | −3.542 | +3.188 |
| 8 R | −177.13 | +6.29 | +5.900 | −0.390 |
| 9 L | −197.90 | −6.78 | −4.320 | +2.460 |

On the straight the kerb occupies 3.10 to 3.34 m from the road centre. The pavement ends at 5.34 m. The existing fence axis is 5.14 m and its plinth reaches in to 4.98 m. The foot radius is 0.17 m, leaving 0.08 m to the plinth and 1.22 m of clear walk from the back of the kerb. The pavement rises 1.5% from 0.124 m there. A 14 mm buried lip accommodates this crossfall. The first six pairs rely on the road deck over open sea.

The kerb moves with way 256498997. At pair 7 the outer paver edges measured on the road triangles are −5.003 and +5.696 m, and at pair 8 they are −4.152 and +6.511 m. The last lamp follows the outside of the one-way return 256499004. At its station the kerb face is at −2.638 m and the outer edge at −4.955 m. Its offset allows for the angle of the return.

## Integration

`buildLandscape` recognises the three surveyed road sections by ID, plan and width. The private variant goes through `Ctx::tryLamp` before the generic roadside and planting passes. Only those fixed seats bypass the land test. The normal parking, crossing, road, building, path and spacing masks still apply. A supplied parked car can veto a seat. Each lamp contributes one `LandscapeSolidKind::Lamp` of radius 0.17 m. The existing fixture adapter uses its standard 4.5 m collision height for lamp posts.

The survey replaces five generic placements within −202 ≤ t ≤ 0 and |d| < 8. The thinning calculation still counts the displaced generic candidates so the extra instances do not remove decoration in other districts. The two shared meshes use 912 and 176 triangles, 70,368 bytes combined. The existing tall lamp distance bands are 0–95 m and 88–560 m. The net change is 24 instances. There are no changes to Roads, rendering materials or public interfaces.

## Focused Linux check

Run `bash tests/check-malazlanterns.sh` with the staged portable sources and `assets/pearl.map`. It prints all world coordinates, checks both meshes, repeats the placement, compares outside positions with the survey disabled and exercises the parked car mask. It probes the centre and 16 rim points of every foot on emitted paving and measures the gap to road barriers. It also checks all 17 contacts after Motion filters the fixture plan, drives key 7 to the end of the span with traffic, then drives into the third right lamp with traffic disabled.

The current road mesh gives 1.218 m minimum clear walk and 0.080 m minimum wall clearance. The nearest other landscape solid, sign obstacle and parked vehicle body clear the feet by 5.256, 5.121 and 60.165 m respectively. The key 7 run sampled at 60 Hz gives minimum body gaps of 2.019 m for the player and 2.009 m for traffic. These are measurements for this map and default traffic seed. Recheck the seats when changing the kerb or outer verge.
