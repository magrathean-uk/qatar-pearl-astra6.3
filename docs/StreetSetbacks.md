# Ground floors beside public lanes

Eight buildings needed relief at street level. The two other surveyed fronts already clear a 1.20 m half-width. The changes preserve the upper walls, storeys, roofs and all 412 ground bays across the ten sites. The 410 glazed bays and two shutter doors keep their existing models. Via Marsa Arabia and Marina Way 30 are outside this fit.

## Measured clearances

The distances below are the smallest horizontal gaps in metres from the tested lane centres to district triangles between 0.01 and 2.15 m above the street. Zero means a triangle crossed a centre line. The recess dimensions are modelling estimates derived from these gaps.

| Road | Building | Before | After | Ground floor treatment |
| --- | --- | ---: | ---: | --- |
| 120453631 | 489858906 | 0 | 1.222 | Splay the two western arches 1.75 m along the return. Give them 38% of their original depth and the last eastern bay 90%. |
| 1070409759 | 876258913 | 1.450 | 1.450 | Keep the long glazed wall intact. |
| 1525639801 | 548166255 | 0.679 | 1.259 | Seat four central entrances 0.58 m deeper in Tower 15's existing 1.76 m reveal. |
| 1525687720 | 874818609 | 0 | 1.268 | Recess the central pair by 2.05 m. Move the end jamb 0.42 m along the front. |
| Corso Venezia 256499044 | 772106076 | 1.792 | 1.792 | Keep Lagune Palazzo 1 intact. |
| Corso Venezia 256499044 | 613834497 | 1.075 | 1.283 | Cut a 0.36 m chamfer along each face of Lagune Palazzo 8. |
| Cordoba Street 479775800 | 771295825 | 0 | 1.366 | Pull the two ends 0.96 and 0.83 m along the returns and reduce arcade depth to 52%. |
| Neewat Al Hawli 618658225 | 155286893 | 0 | 1.420 | Open the parking entrance through the projecting wing. Turn the shops along the sides under a 3.40 m soffit. |
| 1356593914 | 1319896352 | 0.021 | 1.370 | Turn one display across a chamfer with 1.48 and 4.40 m legs. |
| Hayr Umm Jinna 151541743 | 876258851 | 0 | 1.418 | Taper two bays from a 0.95 m recess and reduce their depth to 60%. |

The roundabout aerial and the supplied driver view at `(-1024.437, 1.560, 534.185)` show why the relief belongs under the existing upper outline. At Neewat Al Hawli the parking aisle runs through both faces of the 11 m wing. A shallower arch alone would still leave a solid rear wall. The test includes both mouths and the immediate approaches on 155286887, plus the start of 1041613153 at Hayr Umm Jinna. It covers the entrances only, leaving the more distant private parking aisles outside this work.

## Fit and verification

`StreetSetbacks.hpp` is private to `Districts.cpp`. It matches the way and surveyed corners, then refits contiguous ground bays between the new jambs. The permanent shell and all three distance bands share that line. Stone returns, lintels and downward-facing soffits close the exposed edges. The original ring still drives shared edges, upper façades and roof construction. No map, camera, physics or public API changes are required.

Run `bash tests/check-streetsetbacks.sh` on Linux. Its static fixtures use surveyed world coordinates from the local Motion lane and connector export, rounded to millimetres with intermediate points simplified within 8 mm. The test clips the transformed triangles of each plot to the body height and each segment's length, overlapping the ends by 5 cm. It measures the whole lateral interval, including geometry between the original sight lines. Three probes per bay check permanent wall support and ten upward probes check the seven new soffits.

The original diagnostic took dot products with the three scaled model axes, transposing the transform for rotated instances. Use the same basis as Metal's `positionOf` when repeating the ray comparison. The world position is `origin + xAxis * local.x + yAxis * local.y + zAxis * local.z`. With this correction, the nine public road IDs went from 87 district hits to zero in the 719,442-ray run. A separate in-memory trial excluding 43 drivable area records also returned zero on these roads in 525,645 rays. The closest gaps on the unsimplified segments were 1.222 and 1.225 m respectively. The temporary graph inspection is separate from the portable regression.

With the eight adjusted plots omitted, both builders emitted byte-identical vertices, indices and placements for the remaining 2,019 meshes and 132,250 instances. The complete district build adds 4,908 bytes, bringing it to 105,481,284 bytes. Counts stay at 2,029 meshes and 134,840 instances. The 80-view 4K check peaked at 694,211 triangles and 764 batches, up 18 triangles with the same batch count.

The CPU previews use the portable rasteriser with flat glass swatches. The supplied close roundabout pose and parking approach both show a clear road and continuous upper floors. Integrated Metal captures remain part of the native checks.
