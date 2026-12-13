# Pearl Boulevard east median

Drive 23 (World Driving Tours) Q_8658 to Q_9149 runs east along Pearl Boulevard through the Street 100 roundabout. The median on the driver's left carries dressed double standards roughly every 46 m. Between them stand rows of full grey-brown date palms, usually in threes. `src/EastDates.hpp` replaces the generic median planting on this stretch with that surveyed rhythm. The roundabout interior (s 2200 to 2265), the far side of the opposite carriageway and both roadsides remain unchanged.

## Frame

Station s follows the eastbound chain from scripts/axis26.txt. It starts on 151530856 at s 1644.28, continues on 1028088163 from s 2162.6 and on exit 151530016 from s 2259.4. Offset d is negative on the driver's left. The opposite carriageways are 151530020 west of the circle and 151530018 east of it. Registration checks the ids, node counts, end nodes to 5 cm, road, oneway, highway, lanes, lane width and surface tags. If any check fails, the pass places nothing. The map points of the first five eastLeft26 clusters match their surveyed east and south values to within 0.12 m.

## Survey to placements

- **Dates (47).** I used every eastLeft26 crown cluster between s 1810 and 2190 and between 2270 and 2650, except those at the lamp stations. That gives 21 palms west of the circle and 26 east of it. The crowns are lamp and palm clusters above the median, not trunk bases. Their offsets also drift 1 to 3 m right. For each palm I therefore used only the side of its group's mean on which the crown lies, where a group is the palms between two standards. Each trunk is then placed on one of two lines: -7.2 ± 0.85 m west of the circle and -7.3 ± 0.80 m east of it. Each crown tip is the cluster's p98 height above world zero, held to 9 to 12 m. Large merged clusters can bias p98, and the limit catches those. Kit date stock 4 is used for tips of 10.5 m and above, and stock 1 for the rest. The stem and crown are scaled vertically to reach the tip, and the width is 0.9 to 1.1. The trunk is a `PalmTrunk` solid of radius 0.33 × width. The LOD bands are the generic palm bands: 0–52, 46–175 and 165–680 m.
- **Standards (21).** The stations are 1684 to 2627 from the brief. Each standard is the Abraj dressed double swan-neck (`Kit::ab[7]`: banner and Qatar flag) at a uniform scale of 1.25. That gives an 11.6 m top against the measured p98 of 11.8 to 12.0 m. The arms cross the road, and LOD bands are 0–95 and 89–560 m. Most standards stand at the middle of the physical gap (eastMedMid26, re-measured on the map). At 1684, 1730 and 1776, westbound slip 1028088160 runs inside the median. Those three stand mid-way across the 3 m divider between the eastbound kerb and the slip. The 2188 and 2275 standards stand on the flared splitters at the roundabout mouths. Each of these two also carries a kit single swan-neck (lamp kind 3) as its third head along the road. Its shaft is 1.5 % narrower than the double's and stays inside it. Each standard has a `Lamp` solid of radius 0.275 m.
- **Seats.** The eastlawn Terrain pass grades the median lawn, aggregate and splitter to +0.17 m (wave26j-eastlawn). Plinths sit at +0.13 m, so the plinth bottom is 0.10 m below that grade. Date stems sit at +0.08 m and extend 0.25 × sy below it. They stay grounded on the present Terrain (-0.105 m void) and on the new grade. Until eastlawn lands, the standards' plinths show 0.17 m above the present void.

## Integration

The pass runs last in `landscape::pack::populate`, after `boulevard_median::place` and before packing. It removes generic kit instances whose foot lies in the measured median: palms, broadleaves, lamps, hedge pieces, shrubs, beds and tufts. The median is the part of the stretch left of both carriageway kerbs. The pass also removes the matching Motion solids and updates the layer counters. Skyline chunks and every mesh stay as built, and no mesh is added. Instances outside the median keep their order and contents. Landscape.cpp changed in only two places: the include and the one-line hook.

## Linux measurements (`bash tests/check-eastdates.sh`)

| Measurement | Result |
| --- | ---: |
| Dates placed / surveyed | 47 / 47 |
| Standards placed (triples) | 21 (2) |
| Generic removed: instances (palms, trees, lamps, low pieces); solids | 436 (46, 9, 23, 155); 78 |
| Instances added | 187 |
| Landscape instances (cap < 64,700) | 64,695 → 64,446 |
| Landscape mesh bytes (cap < 35 MiB) | 36,583,668 unchanged |
| Crown tips | 9.00 to 12.00 m |
| Trunk to nearest carriageway edge | ≥ 2.95 m |
| Pole to nearest carriageway edge | ≥ 1.48 m (slip divider) |
| Date LOD0 vertices below 4.5 m to any lane edge | ≥ 1.04 m |
| Any new foot to a sign obstacle (signs::planSigns) | ≥ 12.09 m |
| Any new foot to another Landscape solid | ≥ 8.84 m |
| Stem foot vs present Terrain | ≤ -0.046 m (buried) |

The control map changes only the surface tag of 151530018, which this registration alone reads in Landscape. On that map the pass places nothing. Every instance and solid outside the measured median is identical between the two maps. The only Landscape instances inside the median on the shipped map are the new rows. Signals and signs belong to Signs and StreetLife and are not touched.

## Caveats

- eastlawn reports the lawn centre at -8.0 to -9.3 m east of the circle. The brief's -7.3 m line places the eastern dates 0.7 to 2 m right of that centre, still on lawn and at least 2.95 m from the kerb. Adjust the d column in `kPalms` if the lead prefers the lawn centre.
- eastlawn has a clear cross path centred at s 2320, the station of a standard. That fits the 1.5 m service spurs eastlawn describes. Move the standard ±1.5 m if the path should stay clear.
- The two triples reuse existing templates. A purpose-built three-head crown would need one new mesh, about 50 KB inside the remaining ~114 KB.
- There are 253 instances of headroom left. Groups with only two surveyed dates (1880, 2017, 2129 and similar) could take a third palm at 3 instances each. That would add unsurveyed stations, so I did not add them.
