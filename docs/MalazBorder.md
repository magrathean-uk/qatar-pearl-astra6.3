# Marsa Malaz causeway edges

The straight embankment on way 256498989 runs from station −145.69 m to 0 in the [bridge survey](MalazBridge.md). The joined road chain runs the other way and continues at both ends. Roads splits the two footways at the actual mapped nodes, retaining the original mitres and service cover levels. This supersedes the iron railing description for this way in Roads.md.

Film 01 frames 2127 and 2146 show open water above a low broken green line on both sides. Frames 2158 and 2164 show the pale walk, bare lower twigs and small patches of pink, red and magenta among the leaves. In 2177 the stone rails turn across the shore beside the [lodge](MalazLodge.md). Only the lodge layer builds those rails. The comparison image was the rc16bmac lodgeReal17 view at 2158.

## Section

These are model dimensions fitted to the views. Only the alignment and lamp positions come from the survey. The submerged depth and coursing are inferred.

| Element | Distance from centre | Level above street |
| --- | ---: | ---: |
| Carriageway edge | 3.10 m | 0 |
| Back of kerb | 3.34 m | 0.124 m |
| Sand-coloured concrete walk | 3.34 to 6.94 m | 0.124 to 0.178 m |
| Stone flower bed | 6.94 to 7.80 m | 0.448 m coping, 0.352 m soil |
| Outer retaining face | 7.80 m | 0.448 to −2.10 m |

The walk rises 1.5% outwards. At a lamp offset of 6.50 m its surface is 0.171 m above the road. The outermost surveyed lamp centre on the straight has 31 cm to the stone. RoadFootprint includes the wider walk. This layer adds no signs or lamps.

The stone edge rises 27 cm above the walk, clearing the vehicle step threshold by 2 cm even on that higher ground. Both long faces and both ends use their rendered top edges for contact. The planting has no collision faces. Six staggered courses with darker bedding joints run down to 60 cm below sea level. The Stone shader supplies the vertical joints. Kerbs, walk and masonry remain through the far asphalt handover.

## Planting and checks

Six shared variants cover 18 sections per side. Their flanks extend 1 cm into the soil. The end sections dry towards ochre. The [clipped leaf tile](Hedge.md) stays on the solid bodies to 650 m. The hedge quadrant of the branch atlas and small solid flower triangles drop out at 95 m. All instances use translation only, with the road bearing baked once into the templates.

The focused Linux checks are `bash tests/check-roadfaces.sh` and `bash tests/check-roads.sh`. The first probes both exported faces every 25 cm, validates the returns and joints, and uses the player's body contact routine to test clearance and the step threshold. The second samples indexed geometry from above and from the water, including both sides of each plant at soil level. It checks the clear walk, colour, leaf UVs, distance bands, geometry budget and byte accounting. The portable debug views use flat vertex colours and opaque sprig cards. They cannot show the final leaf cutouts, material shading, water or hotel.
