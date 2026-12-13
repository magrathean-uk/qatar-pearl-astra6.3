# Teatro 4 roadside warning

Drive south on Corso Venezia, past the [Nobili link](NobiliLink.md). The red guard and hydrant come first on the right. Beyond the [two garage mouths](ParkingDoor.md), the hump sign faces the driver between the southern jamb and the yellow entrance arch. The opposite post shows the black back of a disc with two light fastenings. The films do not establish its front artwork, so that side is plain.

## Fit to the pavement

Film 22 frames Q_8488, Q_8494 and Q_8507 show the two standards and the guard. The 29-frame border fit places the warning at Z −620.46 m. Its fitted X of −639.51 m falls in the southbound lane. At this station the road centre is near X −637.80 m. The west kerb ends 3.34 m from that centre, including the 240 mm kerb stone. The 2 m mapped walk runs through X −641.20 m. Setting the foot a further 1.44 m onto the paving from the kerb keeps the entire plaque outside the walking strip.

The measurements below are model placements in metres. Except for the warning station, they are estimates from the photographs, the [frontage](VeneziaFront.md) and the [trees and lamps](NobiliGarden.md). Film 02 frames Q_7024, Q_7038 and Q_7046 show the red posts and slim black bollards at the narrowing. Only the stationary posts are included.

| Feature | X | Z |
| --- | ---: | ---: |
| West bollard | −642.963 | −637.90 |
| Hydrant, with guard 0.43 m towards the road | −643.229 | −636.35 |
| West bollard by the garage | −642.896 | −634.85 |
| East disc | −634.335 | −622.60 |
| West hump warning | −642.580 | −620.46 |
| East bollard | −634.173 | −615.20 |
| West and east red posts | −642.433 and −634.141 | −613.75 |

The warning has a 0.64 m wide rolled outline, a 1.99 m clear stem and a nib at 2.75 m. Its front uses the existing `warn_hump` panel with the outer red pixels extended to the rim. The foot heights follow the generated paving's 1.5% crossfall. The guard runs parallel to the kerb with both feet on the road side of the casting.

## Integration

`planSigns` appends eight placements after the general passes. The private fitter checks the two-way street, both footways and the three adjoining building edges. A missing or duplicate way, a changed registration or an obstructed seat suppresses the whole group. Five meshes share the existing materials. The normal `signs::obstacles` and `worldFixtures` path supplies 15 collision circles, including seven overlapping circles along the rail. No map, atlas or public interface changes are needed.

Run `bash tests/check-teatroposts.sh` on Linux. It compares unrelated signs with a control build, checks damaged maps, probes the road mesh at every foot, measures the walk and opening clearances and checks the plaque's winding and UVs. It also drives both lanes, checks each collision circle separately and samples moving pedestrians for 160 seconds.

On the supplied map the meshes added 125,928 bytes and 1,938 triangles. The closest clearances were 0.138 m to the carriageway, 0.065 m to the mapped walking strips and 0.242 m to the projected garage and entrance openings. The nearest sampled pedestrian centre stayed 0.442 m from a collision circle's edge. Both 42 m lane passes were clear.
