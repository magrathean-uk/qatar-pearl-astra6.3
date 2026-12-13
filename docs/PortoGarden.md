# Porto Arabia welcome garden

Film 21 frame Q_0539 shows six separate fan palm trunks behind the letters. The last two crowns rise above the others. Q_0540 to Q_0542 show the open foreground and a dark, scalloped line of bushes beside the lagoon. The stem offsets, crown heights and bends in the planting are estimates from these views and the gate and pier surveys.

The origin is (−1243.70, −157.20) in world x,z metres. Local x follows (0.403, 0.915) between the small pavilions. Local z follows (−0.915, 0.403) towards the approaching driver. The lawn stays clear across x ±10.1 from z −5 to +17, including the two pavilions at x ±8.31. The separate tower at (−1242.55, −143.60) keeps a 2.55 m clear radius.

Six Washingtonias sit 8.23 to 8.89 m behind the centre, rooted at the actual grass level of −0.055 m. Their near crowns reach world y 9.59 to 11.22 m. Twenty-one overlapping topiary balls follow the two bends of the south bank. The lower shoulders of the balls sit below the turf to conceal their stems. The nearest low foliage or bark vertices clear the water outline by 3.25 m and the edge of Hayr Al Khirregana by 6.79 m.

## Integration

The private Landscape pass checks every point of lagoon 151543355, lawn 1036003536, both carriageways 120453640 and 120453641 and roundabout arc 1028125465. The map classification, road widths and dry planting sites must also match. A failed check leaves the ordinary scene intact. A parked vehicle supplied through `landscapeAvoid` suppresses individual plants within the existing exclusion distance.

The replacement runs after spacing and thinning. It removes seven shade trees, a date palm, one tuft and the lamp at (−1256.382, −149.479). Nine old contacts and one night emitter go with them. Each new palm contributes one `PalmTrunk` at its rendered foot. The three palm bands and two shrub bands use shared meshes. The palms end at 680 m. The old crowns are omitted from two skyline meshes, retaining the original cell insertion order so other mesh indices stay stable.

| Landscape on the supplied map | Ordinary | With garden |
| --- | ---: | ---: |
| Instances | 64,510 | 64,543 |
| Meshes | 571 | 571 |
| Mesh bytes | 36,693,408 | 36,676,320 |
| Solids | 17,112 | 17,109 |
| Night emitters | 6,564 | 6,563 |

Run `bash tests/check-portogarden.sh` and `bash tests/check-landscape.sh` on Linux. The focused test changes only the pond ID for its control. It compares the remaining placements, indexed skyline triangles, shared geometry, solids and lighting, then samples the Terrain and Roads triangles under the planting. Damaged surveys and new obstructions are compared with ordinary planting on the same modified maps.

## Native comparison

Use the original `lowbeam19/portPeek22/manifest.txt` poses with `--time 2.1 --sun .605 .77 -.211`. The portable test casts 273 segments from the seven non-overhead positions to sample the front wall and lettering area. Local Landscape geometry blocked 126 before and zero after, treating leaf cards as opaque. The integrated shots still need the actual Landmarks lettering, pavilion and tower plus the rest of the street scene.

| Pose | Eye x, y, z | Yaw, pitch | Vertical FOV |
| --- | --- | --- | ---: |
| f0 | −1258, 48, −157 | 90, −74.846 | 43 |
| f1 | −1264, 1.70, −149 | 68.199, 0.798 | 34 |
| f2 | −1253, 1.72, −141 | 26.565, −0.705 | 48 |
| f3 | −1246, 1.70, −137 | 21.038, 1.234 | 45 |
| f4 | −1268.6, 1.78, −158 | 94.844, 1.741 | 43 |
| f6 | −1273, 1.85, −139 | 59.036, 0.491 | 33 |
| Q_4853 | −1257.6727, 2.9974, −126.3892 | 8.6229, 10.5386 | 50.08 |
| Q_4857 | −1254.5046, 2.9723, −125.1029 | 14.4422, 10.4718 | 50.08 |
