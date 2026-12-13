# Street 201, second crossing

The right-hand verge carries a single roundabout warning and a blue 100 m
countdown beyond the two existing amber pedestrian beacons. The olive work
screen follows the lawn up to the first Corso Venezia driveway.

## Survey fit

The two passes are Q_4132 to Q_4162 and Q_0927 to Q_0951. Q_4142 and the
paired close-ups in qrBlue20 show one rising white stripe, the unit م on
the left and the digits ١٠٠ on the right. Q_4145 and Q_4148 show the low
rail, folded corner and yellow spars. The post finial is above the warning.

Use the registered XYZ columns in treePos20b and the grass and paving
levels in gardenFloor20. The origin is crossing 7213686202 on 256499042.
Measure along the street towards Corso Venezia and to the driver's right.
The local frame keeps both plates and their support upright on the same axis.

| Feature | Along (m) | Right (m) | World height (m) |
| --- | ---: | ---: | ---: |
| Warning apex | 2.010 | 5.835 | 3.736 |
| Blue panel foot | 2.010 | 5.835 | 1.382 |
| Street fold A | 9.450 | 5.630 | 2.929 |
| Drive fold B | 18.550 | 5.930 | 2.884 |
| Garden return C | 7.550 | 7.540 | 3.064 |
| Far spar | 17.337 | 6.011 | 3.908 |
| Near spar | 10.565 | 7.655 | 3.731 |

The measured warning apex and panel foot are 347 mm apart laterally.
The fitted face sits 213 mm gardenward of the apex measurement so the full
900 mm warning clears the 5.34 m footway edge. A was on paving. Moving A
392 mm gardenward leaves room for the rail. B stops short of the driveway
kerb. The approximate C fell on walk 772666895. The return moves 1.67 m
towards the street, with the near spar moved 750 mm to stay inside it.
The hidden side and the shallow closed top are inferred from the visible
folds. The skirt extends below the lower ground level.

## Integration

`planSigns` checks the street, marked crossing, crossing walk, garden,
longitudinal path and drive before adding `park_round_100` and `park_screen`.
The countdown reserves the normal roundabout warning spacing. Both meshes
use the existing 330 m sign range. The coloured sign faces share a single
plane with cut-outs for each ink. No atlas, font or public API changes.
`obstacles` supplies one post and a continuous line of overlapping contacts
around the fabric.

Run `bash tests/check-parkmarker.sh` on Linux. It probes the sign faces
and lenses, verifies the closed fabric edges and checks the placements,
contacts, generated road meshes, path widths and edited-map fallback.
