# Pearl Boulevard portal truss

The one overhead gantry on eastbound Pearl Boulevard (way 563391868), moved from the stock 42 percent station to its filmed spot and rebuilt to the filmed silhouette. Signs layer; code is the lead-applied patch to `src/Signs.cpp` (`gantryOnRoute`, `portalTruss`, `obstacles`) and `src/SignsModels.cpp` (`gantry`, `truss` helpers); checks in `tests/PortalTrussTest.cpp` (`tests/check-portaltruss.sh`, Linux).

## Sources
Drive frames Q_12720, Q_12724, Q_12728, Q_12730 (`builds/approach35`), game still `rc25clean/ironGate35/Q_12732.png`, and the three-view fit `builds/scripts/scanGantry36.{py,txt}` on the 184-camera solve. The fit uses this way's chainage s and offset d right of travel, measured on its last segment (node 6 (-2260.65, -371.79) to node 7 (-2151.18, -339.60), s 94.24 at node 6, way length 208.35).

| point | fit s | fit d | placed s | placed d |
|---|---|---|---|---|
| right support foot | 158.15 | +12.64 | 158.00 | +12.62 |
| right support top | 155.51 | +13.30 | - | - |
| left support top | 160.03 | -10.70 | 158.00 | -10.68 |
| centre | about 158 | about +1.0 | 158.00 | +0.97 |

Heights from the fit (0.6 m foot, 8.1 to 8.2 m tops) are biased by lens and ground and are not used. The truss stands square to the carriageway at s 158.00; the left top fit sits 2 m further on, inside its own scatter (the right top fit is 2.6 m the other way).

## Placement
`portalTruss` places `gantry_233` (span 23.3 m) at world (-2199.76, 0.02, -352.87), yaw 106.39 deg, facing eastbound traffic. It fails closed to the stock code (42 percent of the way, span 2 x (half width + 1.7)) unless the way has 8 nodes, is one-way, `pearl:width` 10.2, length 208.35 +/- 0.05 and nodes 0, 6 and 7 on the centimetre, and every post, the cage and a 1 m margin round each are off every carriageway and trench. Fallback is shown by a 0.5 m node drift and a width change, each giving the stock `gantry_145` at s 87.5.

Clearance (Linux run): left foot in the median, 5.15 m from the boulevard edge and 5.45 m from westbound Pearl Boulevard 521236368; right foot 7.10 m from the boulevard edge and 4.20 m from Al Safliya Street 618291767. No other sign contact within contact radii + 0.5 m, and no placement under the frame. The optional triple verge panels on 618291767 at s -48 belong to another worker and are about 15 m beyond the right support.

## Model
- Twin round grey posts each side (radius 0.17 m, 0.9 m apart along travel) to 7.0 m, cap plate, two ties and two diagonals between each pair, concrete plinth 1.5 x 1.8 m.
- Open rectangular frame: two pairs of 0.16 m chords at 5.75 m and 6.90 m, 0.9 m deep, verticals every 1.17 m on both faces, a mid rail at 6.30 m.
- Seven dark lane-signal boxes inset in the lower bay with a dim lens, centred between the prints.
- Both existing prints (`gantry_pearl` left, `gantry_porto` right), 4.9 m wide, upright and frontmost, raised on two posts each from 7.10 m to 8.49 m on their brown backing.
- Top rail right of the right print; caged maintenance ladder outboard of the right support.
- Overheight: chord underside 5.67 m, webs and boxes from 5.83 m; the stock template hung its prints to 5.39 m. Every template stays under the 8.6 m SignsTest limit.
- `gantry_233`: 844 vertices, 458 triangles, 46,008 bytes; addition over the stock 19,872 bytes is 25.5 KiB (limit 45, target 32). No new texture, no text change.

## Contacts
Stock two 0.45 m circles at the post centres kept, plus one 0.25 m circle per post and one 0.5 m circle for the ladder cage (hx + 0.64), all 7.4 m tall. Kind stays Gantry through the `gantry_` prefix.

## Checks
`tests/check-portaltruss.sh`, `tests/check-signs.sh` and `tests/check-abraj.sh` pass on Linux with the patch (Abraj key 2 sees both prints at 120 m, 7.7 and 11.4 deg off heading, unoccluded).

## Not checked
Landscape lamps and kit near the two feet (Landscape layer not linked in these tests); the lead's full gates and native render.
