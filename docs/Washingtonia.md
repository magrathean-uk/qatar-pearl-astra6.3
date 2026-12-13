# Street 201 Mexican fan palms

The Q_0876, Q_0882 and Q_0891 frames show the stalks between the upper fans and hanging strips on the lower leaves. The Washingtonia branch of `makePalm` uses six ages of leaf from the upright spear to the spent fans against the stem. The trunk and closed collar keep the previous geometry.

## Blade construction

Each blade has one shared root inside its capped petiole. Neighbouring groups of pleats have different widths, lengths, bends and shading. The V between them stops 14% to 25% of the nominal blade length from the root. Two triangles join the sides of each V to the root. Raised strips can turn over a hinge. Older groups have a fork biased towards the longer side. Crests and troughs have different depths and tints.

The seed controls the arch, tilt and spread of the stalks. The three levels keep 42, 30 and 16 blades. Each retained root matches a root at the previous level within 0.1 mm. The short inner blades overlap more as the small heart fans drop out. The solid Leaves material keeps U inside the unit square and V from 0.05 at the root to 0.95 at each point for `Breeze.metal.h`.

## Linux measurements against ae10ebba

`bash tests/check-fanfronds.sh` measures the mesh at the blade root. It projects the connected ribs onto the root plane. A deep cut has a radius below 60% of both neighbours. An uneven fan has a widest pleat over 1.45 times its narrowest, excluding pairs with a shorter radius below 70% of the longer. A tilted fan has outer unit rays whose vertical components differ by over 0.55.

| Near template | Deep cuts, before / after | Uneven fans, before / after | Tilted fans, before / after | Triangles, before / after |
| --- | ---: | ---: | ---: | ---: |
| First | 0 / 101 | 0 / 41 | 2 / 8 | 4,542 / 4,460 |
| Beacon and fourth | 0 / 100 | 0 / 41 | 1 / 5 | 4,884 / 4,782 |
| Limewashed | 0 / 101 | 0 / 41 | 2 / 9 | 4,472 / 4,458 |

The middle and far meshes retain 29 and 3 deep cuts respectively, with unchanged triangle and byte counts. The previous near mesh failed the new deep-cut check.

`bash tests/check-washingtonia.sh` measures the four [surveyed stems](VergeTrees.md) on the real map. Reach averages the two horizontal half-spans in template axes after scaling. Clearance takes the minimum carriageway margin over all three levels at rest. Each near crown has 1,044 pointed ends. Hanging ends are the subset meeting the original width, drop and direction tests.

| Stem | Near top (m) | Near reach before / after (m) | Lowest leaf (m) | Clearance (m) | Hanging ends | Skirt cover |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| First | 8.85 | 2.452 / 2.504 | 4.608 | 1.353 | 737 | 99% |
| Beacon | 7.95 | 2.500 / 2.539 | 4.096 | 0.435 | 736 | 98% |
| Limewashed | 8.20 | 2.200 / 2.214 | 4.240 | 0.320 | 791 | 89% |
| Fourth | 9.30 | 2.623 / 2.664 | 4.792 | 0.310 | 714 | 89% |

Skirt cover uses the existing 128 samples across the middle 70% of the width, 24% up from the lowest leaf. Centre cover averages nine parallel cuts around the mean blade root, each spanning 40% of the reach and spaced by 4.2% of the reach. The minimum across the four stems rose from 80.0% to 99.5% near, 42.4% to 89.5% at middle distance and 8.6% to 87.7% far. These are orthographic leaf measurements from the approach. The lowest face-to-corner normal dot product at rest and six breeze times was 0.261.

A comparison of the two Linux landscape builds found identical fields on all 63,944 instances and identical vertex and index data for all 12 date palm meshes. Unique landscape geometry fell from 36,639,024 to 36,627,144 bytes, leaving 73,016 bytes below 35 MiB. The CPU projections use approximate daylight. The street, Metal lighting and motion checks belong to the native integration pass.
