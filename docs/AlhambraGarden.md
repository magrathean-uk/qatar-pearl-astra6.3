# Alhambra Street fountain garden

Two dark iron standards stand just outside the south corners of the [north fountain](MedinaFountains.md). Each carries two opal globes. The palm pairs frame the Souq entrance as the camera crosses Alhambra Street.

## Survey fit

I used the Q_1610, Q_1630, Q_1644, Q_1658 and Q_1690 stills, the Q_1690 native comparison and its camera manifest, and Q_0338. The archive walk shows the curled ironwork in Q_0464, the round crowns behind the palms in Q_0478 and the stepped column and separate fan palms in Q_0489. I omitted the temporary exhibition and its equipment.

The table uses the supplied bulb picks from the north survey. The last column projects the model with the Q_1690 manifest camera at 1280 × 720.

| Globe | Survey x, y, z (m) | Model x, y, z (m) | Model pixel x, y |
| --- | --- | --- | --- |
| West, near | 133.52, 3.33, 71.91 | 133.52, 3.30, 71.89 | 93, 234 |
| West, far | 133.77, 3.27, 70.96 | 133.76, 3.30, 70.99 | 149, 245 |
| East, far | 147.20, 3.15, 73.51 | 147.35, 3.17, 73.40 | 1158, 262 |
| East, near | 147.05, 3.15, 74.40 | 147.19, 3.17, 74.32 | 1214, 253 |

Both drops on each post hang at the same height. Each bow follows the measured, nearly north-south line. The 0.93 m separation projects to about 56 pixels on the west and 57 on the east. The visible globes are 0.38 m wide and 0.36 to 0.38 m tall.

The feet sit at (133.64, 71.44) and (147.27, 73.86) on paving at y −0.105 m. The east post shifts about 17 cm along the view from the measured midpoint. This clears the flared foot from the clipped hedge by about 5 cm. Across Q_1644 and Q_1690, the largest difference between projections of the survey picks and model centres is 3.34 pixels. This measures the fit to the supplied solve. It excludes lens distortion and errors in the survey.

The two walks and the island aerial constrain the rows. I estimated palm positions, crown widths and heights from the changing alignment of trunks and leaf silhouettes. The photogrammetry pick for the right palm falls inside the fountain border. I used the visible east pair beyond the path. The western pair stands at (131.00, 64.60) and (130.43, 61.85), the eastern pair at (154.97, 64.06) and (153.46, 66.48). Four more fans step forward along the walks. The eight [Washingtonia](Washingtonia.md) palms reach 7.65 to 8.95 m above the world datum. Four shorter ficus trees form the darker background at the sides. All use existing kit meshes at three distances.

## Integration

The private pass runs after generic placement and thinning, before Isola records its ranges. It recognises fountain 10704110, both sides of Alhambra Street (251387765 and 251387767) and the two footways (771833691 and 771833692). It honours the normal parked-car exclusions. The generic west twin lamp at (128.048, 65.265) and the 12 m east date palm at (154.698, 70.015) give way with their contacts. The east fan occupies the same seat. Its distant skyline proxy remains in the original horizon chunk. All existing meshes retain their bytes and indices. Mesh references after the four inserted templates move by four slots.

The post, mirrored bracket, turned bead and paired shades are shared. The two shades on each post use one warm `Lamp` mesh with its origin at the foot. The vertical instance scale sets the optical height. The existing night collector sees one light pool per post, with no separate light on the old pole. The small collars stop at 95 m, the standards at 360 m and the planted kit instances at 680 m. No public API, map data, collision adapter or shader changes are needed.

## Linux checks

Run `bash tests/check-alhambragarden.sh` on Linux. The test compares the built scene with an in-memory control that changes only the fountain ID. It checks the indexed ground surfaces, footway and road clearance, light collection, player contact, camera projections, culling, parking and fallback on a cropped path. The silhouette check uses the portable CPU rasteriser with opaque leaf cards. Material appearance, cutouts, breeze and the final Metal view belong to native integration.

| Landscape on the supplied map | Control | With garden |
| --- | ---: | ---: |
| Mesh bytes | 36,677,448 | 36,693,408 |
| Instances | 64,246 | 64,307 |
| Solids | 17,078 | 17,090 |

The four templates add 15,960 bytes, leaving 6,752 bytes below 35 MiB. The garden places 66 instances and replaces five, a net increase of 61. The nearest collision disc clears the footway by 0.396 m and the road edge by 2.817 m. Motion accepted all 14 new contacts. With traffic off, the car crossed the frontage in all three lanes without touching a fixture. Both direct approaches stopped the front bumper about 5 mm from the lamp foot.

At the Q_1690 eye the new placements use 8 visible batches and 48,124 triangles. Looking back along the same bearing from 80, 230 and 800 m gives 15,240, 6,240 and zero triangles respectively. These counts cover the new placements alone.
