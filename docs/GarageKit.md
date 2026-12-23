# The Pearl car parks

The 14 single-outline buildings tagged `amenity=parking` and `parking=multi-storey` now have a continuous ground floor and openings at surveyed service drives. The private kit runs in `buildDistricts` after the original shared-edge inventory. The map, other building kits and parked poses are unchanged.

## Driving level

Each surveyed polygon carries a permanent concrete floor at **−0.035 m**, a down-facing soffit at 3.24 m and a skirt to −0.25 m. The lowest ceiling lights and canopy lamps leave at least 2.98 m above road datum. Repeated beams stop inside the outline. There are no interior columns. A dark concrete finish, low amber stripe, open vents and recessed stonework give the parked cars a shaded interior.

The builder intersects each wall with the width of the service road projected along its approach. It merges overlapping openings, flares the jambs and bridges short gaps to the asphalt outside the floor. The split survey vertex on 251387783 gets a single blue P plate. Upper bays repeat as a stack of two or four tiers. Close views add folded blades and recessed reveals. The permanent walls leave the same passages open at distance.

- At 1053408772 the northern edge follows aisle 1054586899. A narrow soffit and floor extension take the screen out to the kerb. Both ends are open.
- At 155286893 the western grille follows aisle 155286887 into the through passage. The return flares away from driveway 1053404363. The existing Neewat Al Hawli frontage keeps its backed Venetian lights under the vents.
- At 917712254 the end of 1307642130 is 3.28 m short of the building. Its visual apron reaches the opening. That is further than the carriageway cuts the mapped wall in Motion. [GarageDoors.hpp](../src/GarageDoors.hpp) decides which stubs open a wall. The kit draws from it and Motion cuts the same doorway, so all four drives that end short of a garage lead in.

## Roof survey

The parapet follows the mapped top of wall. A deck 0.62 m below it carries either low folded service roofs, parking lines or a pool. The local roof stills and `roofBlue18.txt` give approximate envelopes. Angles run from positive X towards positive Z. The Hilton fit uses the second measured region. The kit checks the whole footprint of the tiled surround against the roof boundary and neighbouring tall buildings before placing it.

| Podium | Centre X, Z in m | Length × width in m | Angle |
| --- | --- | --- | --- |
| 155286893 | −666.31, 737.95 | 25.4 × 7.9 | 169.5° |
| 1044780487 | −985.75, −503.17 | 29.3 × 19.3 | 178.4° |
| 1053366483 | −1132.20, 19.37 | 20.3 × 8.7 | 98.4° |
| 1053406563 | −1071.70, −173.59 | 21.0 × 8.4 | 116.7° |
| 1053408772 | −538.75, 586.73 | 24.6 × 7.3 | 86.8° |

## Portable checks

Run `bash tests/check-garagekit.sh` on Linux with `assets/pearl.map`. It links Map, Districts, Motion and Vehicles. The last two supply real parked poses and wheel centres. The test builds each garage with the road network, transforms the triangles independently, checks slab area and casts through the openings. It also checks the five fitted pool meshes in the complete district build.

The 25 supplied cab approaches and four through-aisle segments each have five tracks at six heights from 0.26 to 2.85 m. Outer tracks lie 0.46 m inside the surveyed carriageway edge. The rays follow the bend on 155286887. All 870 clear the garage geometry. The car then follows each of the 25 approaches through Motion until its bumper is 1 m inside the wall. All 8,972 tyre contacts on 2,243 cars meet the floor within 1 mm, with clear headroom and no obstruction across the bumper outlines.

## Integration observations

The original 0.6 m perimeter survey against Districts and Landmarks found 227 open samples out of 6,746 at all three heights. Every garage has an opening. Previously just one had any, with 22 samples.

A separate full Districts pass hit adjacent Porto Arabia towers on 102 of the 870 traces. Tower 31 (1053404362), Tower 6 (496237255) and Tower 1 (14065630) cross drives 1053404364, 489870256 and 1053930056 respectively. Tower 31 also crosses two off-centre tracks on the long segment of 155286887. Both aisle centre lines are clear. Omitting only these three tower IDs in a temporary control cleared all 870.

With Terrain, Roads, Landmarks and Districts combined, 58 of 16,612 tyre contacts differ from the highest local surface by more than 20 mm, down from 9,014. Of those 58, 42 lie outside the car parks. Nine overlap Tower 31's stone base and seven overlap the rim of Hilton pool 1265637403. Terrain currently draws that level-2 pool at ground level. A control excluding the tower and that water polygon kept the same parked poses and left zero discrepancies inside the garages.

The unchanged Districts and StreetSetbacks tests passed. The isolated Neewat frontage retained 68 backed bays and 1.828 m minimum clearance. With the 14 garage ways omitted, a binary comparison of both builds matched every vertex, index and placement across 2,036 meshes and 131,041 instances.

| Districts metric | Before | After | Budget |
| --- | ---: | ---: | ---: |
| Mesh bytes | 106,692,432 | 106,381,788 | 110,000,000 |
| Instances | 134,904 | 134,314 | 140,000 |
| Peak triangles across 80 views | 694,690 | 689,209 | 700,000 |
| Peak batches | 771 | 778 | 2,000 |
