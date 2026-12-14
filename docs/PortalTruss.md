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
Remeasured (lead, `builds/scripts/portalFid36.txt`, Q_12720..12728 at 4K): the truss bottom and top were fitted separately. The earlier "8.1 to 8.2 m top" had picked out the underside of this high gantry, not its top: the bias-corrected underside is 8.05 m (first pass 8.1 m) and the top 10.22 m. Only the surveyed span 23.30 m (`gantry_233`) takes these heights; every stock span keeps the old template unchanged and under the 8.6 m SignsTest limit.

- Twin round grey posts each side (radius 0.17 m, 0.9 m apart along travel) to the top chord, cap plate, ties and diagonals between each pair, concrete plinth 1.5 x 1.8 m (feet unchanged).
- Deep frame: two pairs of 0.20 m chords, steel underside 8.05 m, top 10.22 m, 0.9 m deep, 0.13 m verticals every 1.17 m on both faces, a plated grey underside 1 cm above the chord soffit.
- Three black square lane indicators (1.71 m, filling the frame between the chords, 8.28 to 9.99 m) over the three 3.4 m lanes of the 10.2 m carriageway (local x -4.37, -0.97, +2.43), dim inner face.
- Both prints on their whole existing atlas rectangles (`gantry_pearl` 992 x 272, `gantry_porto` 992 x 272, no subrect), upright and frontmost on brown backing, bottoms at 10.42 m (top + 0.2): left 5.5 x 3.4 m centred x -0.85, right 3.8 x 3.5 m centred x +5.15. Both prints overlap or sit right of the centre line, so tests tell them apart by emission order and atlas U, not by the sign of x. The atlas art (aspect and text) is another worker's.
- Top rail right of the right print; caged ladder outboard of the right support, to the top chord.
- `gantry_233`: 888 vertices, 480 triangles, 48,384 bytes; addition over the stock 19,872 bytes is 27.8 KiB (target 32). Overall top 13.97 m (right print plus backing).

## Contacts
Stock two 0.45 m circles at the post centres kept, plus one 0.25 m circle per post and one 0.5 m circle for the ladder cage (hx + 0.64), all 7.4 m tall (contact heights live in `src/Signs.cpp`, not changed here). Kind stays Gantry through the `gantry_` prefix.

## Checks
`tests/check-portalspan.sh` (Linux, 2 CPU, ulimit -v 2800000, 225 s per binary) runs check-portaltruss, check-signs and check-abraj. PortalTrussTest pins the truss underside 8.05 +/- 0.02 m, top 10.22 +/- 0.02 m, each print centre and width +/- 0.02 m, height +/- 0.02 m, bottom 10.42 +/- 0.02 m, its U range inside its own panel, three full-height indicators, overall top 13.9 to 14.0 m and the addition under 32 KiB.

## Not checked
Landscape lamps and kit near the two feet (Landscape layer not linked in these tests); the lead's full gates and native render.
