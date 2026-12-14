# Pearl Boulevard east median

Drive 23 (World Driving Tours) Q_8658 to Q_9149 runs east along Pearl Boulevard through the Street 100 roundabout. The median on the driver's left carries dressed double standards roughly every 46 m. Between them stand rows of full grey-brown date palms, usually in threes. `src/EastDates.hpp` replaces the generic median planting on this stretch with that surveyed rhythm. The roundabout interior (s 2200 to 2265), the far side of the opposite carriageway and both roadsides remain unchanged.

## Frame

Station s follows the eastbound chain from scripts/axis26.txt. It starts on 151530856 at s 1644.28, continues on 1028088163 from s 2162.6 and on exit 151530016 from s 2259.4. Offset d is negative on the driver's left. The opposite carriageways are 151530020 west of the circle and 151530018 east of it. Registration checks the ids, node counts, end nodes to 5 cm, road, oneway, highway, lanes, lane width and surface tags. If any check fails, the pass places nothing. The map points of the first five eastLeft26 clusters match their surveyed east and south values to within 0.12 m.

## Survey to placements

- **Dates (47).** I used every eastLeft26 crown cluster between s 1810 and 2190 and between 2270 and 2650, except those at the lamp stations. That gives 21 palms west of the circle and 26 east of it. The crowns are lamp and palm clusters above the median, not trunk bases. Their offsets also drift 1 to 3 m right. For each palm I therefore used only the side of its group's mean on which the crown lies, where a group is the palms between two standards. Each trunk is then placed on one of two lines: -7.2 ± 0.85 m west of the circle and -7.3 ± 0.80 m east of it. Each crown tip is the cluster's p98 height above world zero, held to 9 to 12 m. Large merged clusters can bias p98, and the limit catches those. Kit date stock 4 is used for tips of 10.5 m and above, and stock 1 for the rest. The stem and crown are scaled vertically to reach the tip, and the width is 0.9 to 1.1. The trunk is a `PalmTrunk` solid of radius 0.33 × width. The LOD bands are the generic palm bands: 0–52, 46–175 and 165–680 m.
- **Standards (21).** The stations are 1684 to 2627 from the brief. Each standard is the undressed kit double swan-neck (`Kit::lamp[4]`, the base of the Abraj banner lamp `Kit::ab[7]`) at a uniform scale of 1.25, plus the surveyed dressing described below. That gives an 11.6 m top against the measured p98 of 11.8 to 12.0 m. The arms cross the road, and LOD bands are 0–95 and 89–560 m. Most standards stand at the middle of the physical gap (eastMedMid26, re-measured on the map). At 1684, 1730 and 1776, westbound slip 1028088160 runs inside the median. Those three stand mid-way across the 3 m divider between the eastbound kerb and the slip. The 2188 and 2275 standards stand on the flared splitters at the roundabout mouths. Each of these two also carries a kit single swan-neck (lamp kind 3) as its third head along the road. Its shaft is 1.5 % narrower than the double's and stays inside it. Each standard has a `Lamp` solid of radius 0.275 m.
- **Seats.** The eastlawn Terrain pass grades the median lawn, aggregate and splitter to +0.17 m (wave26j-eastlawn). Plinths sit at +0.13 m, so the plinth bottom is 0.10 m below that grade. Date stems sit at +0.08 m and extend 0.25 × sy below it. They stay grounded on the present Terrain (-0.105 m void) and on the new grade. Until eastlawn lands, the standards' plinths show 0.17 m above the present void.

## Integration

The pass runs last in `landscape::pack::populate`, after `boulevard_median::place` and before packing. It removes generic kit instances whose foot lies in the measured median: palms, broadleaves, lamps, hedge pieces, shrubs, beds and tufts. The median is the part of the stretch left of both carriageway kerbs. The pass also removes the matching Motion solids and updates the layer counters. Skyline chunks and every existing mesh stay as built; the only added meshes are the two dressing LODs. Instances outside the median keep their order and contents. Landscape.cpp changed in only two places: the include and the one-line hook.

## Dressing (wave26t-eastbaskets)

The footage (leftC26a/b crops; Q_8676, Q_8772, Q_8856, Q_8904, Q_9036) shows no banners on these poles. Every standard filmed carries the same dressing below the lamps. Two balls of hot pink bougainvillea and petunia, with a few white and rose-red heads, hang about 3 m up on short chains. The chains hang from scrolled arms either side of the pole, across the road in the plane of the necks. Above the balls, two small flags fan outwards on angled staffs, about 3.8 to 4.8 m up. Extra small iron curls sit under the neck arcs. The old orange sports banner and the hanging Qatar flag of `Kit::ab[7]` are gone from this stretch. `ab[7]` itself is unchanged for the Abraj and Gewan poles.

`src/EastBaskets.hpp` builds that dressing as one mesh per LOD in the pole's local frame. The pass adds the two meshes only when the frame registers, so the control map is unchanged. Each standard gets four instances (or six on the triples): the pole near and far (0–95 m, 89–560 m) and the dressing near and far (0–95 m, 89–420 m). All of them share the same origin, yaw and scale. Every other standard is turned half round, so the Qatar flag and the red, white and black flag swap sides along the row. The dressing also carries a small per-pole shift of pink. Each flower ball is a lumpy core with five-lobed petal clusters on it: 50 per ball near and 14 larger ones far. Below the equator the clusters trail a little lower. They use solid Leaves with v = 0.02, so the breeze leaves them still. Sizes at 1.25: balls about 0.8 m across and 1.0 m tall, bottoms at 2.5 m, the inner edge 0.2 m clear of the shaft. The flags are 0.71 × 0.53 m.

| Dressing | Result |
| --- | ---: |
| LOD0 | 1,243 vertices, 1,377 triangles, 76,188 B |
| LOD1 | 335 vertices, 343 triangles, 20,196 B |
| Added mesh bytes (cap &lt; 110,000) | 96,384 |
| Added instances over the banner pass (cap &lt; 155) | 42 (64,446 → 64,488) |
| Landscape mesh bytes (cap &lt; 36,700,160) | 36,583,668 → 36,680,052 |
| Hot pink and rose share of flower vertices, near and far | ≥ 0.80 |

## Linux measurements (`bash tests/check-eastdates.sh`)

| Measurement | Result |
| --- | ---: |
| Dates placed / surveyed | 47 / 47 |
| Standards placed (triples) | 21 (2) |
| Generic removed: instances (palms, trees, lamps, low pieces); solids | 436 (46, 9, 23, 155); 78 |
| Instances added | 229 |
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
- The two triples reuse existing templates and carry the shared dressing. A purpose-built three-head crown no longer fits the remaining 20 KB of mesh headroom.
- The undressed kit pole keeps its two thin bare bracket arms at 5.75 and 8.6 m on one side. They are shared kit geometry, so they stay.
- Mesh headroom under 35 MiB is now 20,108 bytes.
- tests/check-clockgarden.sh fails "clock and eight near jets" on the unmodified branch head as well. That failure is not from this layer.
- There are 211 instances of headroom left. Groups with only two surveyed dates (1880, 2017, 2129 and similar) could take a third palm at 3 instances each. That would add unsurveyed stations, so I did not add them.

## Addendum: the Street 181 standard (13 December 2026)

`src/SevillaLamp.hpp` places one more dressed standard at s 1635.0, d -4.70 (149.150, 0.1396, -130.310), outside this measured median. It registers only on this frame, so the control map drops it as well. `tests/EastDatesTest.cpp` accounts for exactly that addition and nothing broader: its four instances at the surveyed seat, contiguous and in place order (kit double pole near 0 to 95 m and far 89 to 560 m, the same meshes as the 1684 standard; then the shared dressing near and far on this pass's two meshes), at the 1.25 scale with one yaw; its one Lamp solid of radius `sevillalamp::kSolidR`; none of either on the control. Every other instance outside the median is still compared byte for byte and in order, the solid count outside the median is unchanged, and the instance ledger is the rows plus those four. All existing limits stand. Run 13 December 2026: Landscape 64,648 to 64,445 instances (cap < 64,700), 36,680,052 bytes.

## Last reach to the fountain roundabout (14 December 2026)

The rows now continue past s 2648.4 to the splitter nose at the fountain roundabout. Exit leg 151530016 ends at s 2688.36. The eastbound carriageway then continues on way 1293795419 (6 nodes, s 2688.36 to 2771.05). Stations come from the measured survey treeSites33 and treeBed33 (isolaBend32 photogrammetry, frames Q_9162, Q_9178, Q_9184 and Q_9208). That survey overlaps axis26 by +2.4 m, so its raw stations are reduced by 2.4 m.

- **Dates (4).** s 2659.3 (tip 9.55 m, stock 1), 2682.45 (11.26 m, stock 4), 2693.9 (10.15 m, stock 1) and 2705.6 (10.06 m, stock 1). All stand at d -7.40 m over the lawn, 4.00 m from the eastbound kerb. Everything else is as above: seat, scale to tip, width, yaw fit, PalmTrunk contact and LOD bands.
- **Standards (3), all doubles.** s 2671.45 at d -7.40 on the wide lawn and s 2716.92 at d -7.45, mid-gap where the median narrows (4.05 m and 4.12 m to the two edges). The third, s 2749.94 at d -6.70, stands on the splitter nose, 3.30 m from both carriageway edges. The frames show two baskets and two flags on each, so none is a triple. The nose standard is 33 m after the one before it. The rhythm check therefore takes 30 to 50 m for that last gap only; every other gap stays 40 to 50 m.
- **Registration.** The tail (`kTail`) must match its id, node count, end nodes to 5 cm, road, oneway, highway, lanes, lane width and surface tags, carry no bridge, tunnel or junction tag, appear exactly once and start on the last node of 151530016. If it does, the median and the station frame extend from kEast1 (2662) to kLast1 (2752). Otherwise only the rows beyond s 2662 are skipped and counted in `stats().unreached`, and the original stretch stays exactly as it was. The first new date at 2659.3 lies inside the original stretch and is always placed.
- **Generic planting.** On the shipped map the reach retires 85 generic kit instances (plants, lamps and low pieces) with their Motion solids. Nothing else is touched.

Linux (`bash tests/check-lastdates.sh`, Hostman):

| Measurement | Result |
| --- | ---: |
| Dates / standards placed | 51 / 24, none vetoed |
| New feet to nearest carriageway edge, turning roads included | dates 4.00 m, standards >= 3.30 m |
| New standards to another Landscape solid | >= 10.43 m |
| New contacts in the reach | 6 (one per stem and pole) |
| Stem foot vs present ground (-0.105) | -0.159 to -0.174 m (buried) |
| Ground under the reach standards | -0.105, nose -0.055; plinth bottom 0.068 m, under the +0.17 lawn |

Negative tests on the frame: a drifted first or last tail node, retagged lanes or oneway, a bridge tag, a dropped node, a duplicate way and a missing way each keep the original frame and drop only the reach. Unrelated tail tags (name:en, maxspeed) keep it. The 151530018 control drops both. A full build on a map whose tail surface is retagged places 48 dates and 21 standards with no vetoes and skips 6 rows. Every instance outside the reach is byte-identical and in the same order as on the shipped map.

Caveats:
- The EastLawn +0.17 lawn for s 2651 to 2745 (lastlawn) was not on this branch when this was measured, so the reach was checked against the present ground. Plinths would show about 0.17 m above the void until that lawn lands. Stems are buried under either grade.
- ParkDatesTest, VivaPalmsTest and SevillaLampTest pin the old row counts (47 dates, 21 standards). Their lead patch raises them to 51 and 24 and changes nothing else.
- tests/check-eastbeds.sh fails with "Incomplete spray" (s 2311) on the unchanged branch head too.
