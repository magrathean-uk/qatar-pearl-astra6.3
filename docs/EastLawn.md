# Pearl Boulevard median gardens

Drive 23, eastbound through the eastern circle. This layer adds the cut lawn, pale loose stone, warm paved links and green ironwork to Terrain. It adds no planting, lamp, hedge, collision barrier or road surface. The shared interfaces, map and treatments for other roads are unchanged.

## Set-out for the other layers

Use metres along the mapped eastbound centreline. Station 1644.28 starts way 151530856. Change to 1028088163 at 2162.6 and start the outgoing 151530016 at 2259.4. Way 1293795419 continues from its end node at 2688.50 (the summed length of 151530016), reaching the junction node x 1167.14, z 15.56 at 2746.2. The driver's left is **negative** signed offset. The road edges come from RoadFootprint, including the taper along 1028088160 and the returns at 151530026. The opposite ways are 151530020 and 151530018. Use the midpoint of the asphalt edges for the date trunks. It is typically at d = −7.4 to −8.1 m west and about −8.0 m east, widening towards −9.3 m by 2630. Crown measurements in eastLeft26.csv can be several metres closer to the camera than the strip centre.

| From s (m) | To s (m) | Floor and access |
| ---: | ---: | --- |
| 1777.0 | 1822.76 | Paved taper supporting the first posts and lamp |
| 1822.76 | 2140.96 | Turf and winding crushed stone, with 1.52 m paved spurs to the lamp bases |
| 2140.96 | 2188.7 | Plain turf, with a 1.8 m crossing centred at 2177.7 |
| 2188.7 | 2273.3 | Existing roundabout and road geometry left clear |
| 2273.3 | 2321.1 | Plain turf, with full links at 2284.2 and 2320 |
| 2321.1 | 2669.74 | Turf, lamp spurs and winding crushed stone. The 2627.36 bay finishes its bend past the old survey end at 2651 |
| 2669.74 | 2673.26 | Paved pad for the paired standards at 2670..2673 |
| 2673.26 | 2713.74 | Turf and winding crushed stone, bowing +1.8 m from the middle |
| 2713.74 | 2716.26 | Paved pad for the paired standards at 2714..2716 |
| 2716.26 | 2744.0 | Plain mown splitter, held a further 0.22 m off the near kerb from 2716.5, rounded over its last half width to a 0.6 m nose 2.2 m short of the junction node |

Turf, stone and paving share **y = +0.170 m**. Sink trunk and pedestal feet slightly below that. The modelled asphalt is at 0, the kerb back at +0.124 and the outer edge of the 1.50 m walk at +0.1465. Where neither walk reaches the middle, the original land is at −0.105. The new edge returns extend to −0.130. TerrainField returns Ground::Grass on the turf and Ground::Paved on both kinds of access surface.

The strip between 151530016/1293795419 and the opposing 151530018 is about 4.7 m of turf at 2740 and 5.6 m of open ground at the nose. Beyond 2744 the roads' own paving is left as the nose apron.

Leave 0.50 m beside the near asphalt edge and 0.54 m beside the opposite edge, increasing the latter to 0.64 m on the long east bend. The west rail axis runs 0.31 m inside the far lawn edge, nominally 0.85 m from the opposing asphalt. Reserve the outer 0.60 m of the west garden for the ironwork. The posts start at 1777.45 and end at 2186.6, with a clear opening between posts at 2176.35 and 2179.05. The tallest finial is 1.598 m above the floor. There is no rail on the outgoing east leg.

## Evidence and approximations

The registration uses axis26.txt and eastMedMid26.txt, with EastSurvey26 and EastPlan26 for the pattern of paths. The measured stations are approximate. The path is fitted between the repeated planting groups, with a nominal width of 0.98 m and varying bends. Post spacing and heights are estimates. The individual stones come from the texture. The grass uses the existing Grass albedo, normal, irrigation and mowing treatment with a varying tint. Sand supplies the pale aggregate grain.

- In Q_8714 and Q_8724, the first iron bays stand on pink paving beyond the 1776 lamp. Q_8727 and Q_8730 put the first grass past the 1822 lamp.
- Q_8734, Q_8748, Q_8772 and Q_8820 show the narrow green front lip, pale ribbon weaving around the beds, and ironwork on the far side. Q_8717 and Q_8856 resolve the post shoes, ball tops, pierced spears and two rows of crossed braces.
- Q_9150, Q_9162, Q_9178 and Q_9184 show the stone ribbon and paired standards running on beyond the old end. Q_9194 and Q_9208 show the plain mown splitter and its nose before the fountain. fasht32.jpg gives the plan of the splitter.
- Q_8856, Q_8880 and Q_8904 show the clear lawn before the circle, a transverse paved link and the last standard. Q_8988, Q_9000 and Q_9012 give the outgoing nose and crossing. Q_9036 and Q_9084 show the pale path again.

The ten requested matched rc23mac controls show the hardstand being replaced. The focused Linux test uses their fitted poses from circleShots26.txt to check the projection of the emitted floor and posts. This checks placement before vegetation occlusion. Native shading and the final composite belong to the lead's bake.

## Integration and checks

EastLawn.hpp is private. Terrain builds the surface once for the scene and independently for the immutable TerrainField. The seven control ways must have the expected road tags and ordered centimetre coordinates. The tail beyond 2651 also needs 1293795419 with its road and turn:lanes tags, its ordered centimetre fingerprint and its first node on the last node of 151530016. A missing or changed tail drops only the tail; the original garden is unchanged. Axis::at only follows 1293795419 after Axis::extend, so EastWalk's use of Axis is unaffected. The geometry check ignores the island polygon that shares ID 151530026 with the ring road. RoadFootprint supplies the edges at each section. A blocked section or conflicting path or building detected in the strip disables the surveyed layout. Recheck the controls and the camera fits before re-registering a changed map.

The floor has eleven indexed chunks with shared coordinates at the seams. The same geometry runs to 9000 m. There are two rail runs with 170 posts and 168 bays. The model changes at 76 m from 744 to 68 triangles per bay and post, with the same bounds centres and transforms, and ends at 640 m.

Run `bash tests/check-eastlawn.sh` in the Linux stage containing the terrain, roads and map sources, their includes, this test and assets/pearl.map. It checks the map triggers, surface area and grade, winding and paired seam edges, both road mesh bands, station cuts, TerrainField agreement, fence support, distance transitions, the ten camera projections and the two byte limits.

On the supplied map the layer uses 322,248 vertex and index bytes, or 363,528 bytes including 688 instances. With the tail, Terrain rises from 55,999,488 to 56,104,824 bytes (+105,336, of which 28,848 is floor and the rest the EastBeds lip along the new stone). Projected triangle separation from the asphalt and markings is at least 0.1702 m in detail (the junction approach marking at 2723) and 0.1835 m at distance. The highest overlapping road paving is +0.1465 m. The test measures about 6,207 m² of turf, 675 m² of pale stone and 441 m² of paving.

The tail check walks 2600..2740 every 0.25 m for unbroken cover and smooth edges across 2651 and the way change, the two stone bends, both pads, stone-free turf from 2717, the nose and no spill past 2744.25. Five negative maps through TerrainField: missing, moved, retagged or reversed 1293795419 drop only the tail, and a moved 151530018 drops the whole garden.
