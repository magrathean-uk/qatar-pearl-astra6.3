# Medina Centrale splash court

The plan follows the rectified floor of film 05 at 138 to 216 seconds. The east-west footway between the galleries crosses the north-south walk at the wet roundel. The two pale rectangles contain groups of six framed access leaves. The hull and its two wakes are on the south-east quarter facing the east steps. The pale dolphin is opposite, south of the west hatch. Q_0169, Q_0172 and Q_0182 show the change from the blue and jade safety surface to polished wet sandstone. Q_0188 to Q_0200 show the petal profiles and the stair returns.

## Registration

The reference centre in world x,z is (120.836, 190.857). The local east axis follows (0.984, 0.178) and south follows (−0.178, 0.984). The ring centre retains the survey offset from the mean of its 19 unevenly spaced vertices. The OSM fountain point 7203069785 is about 7.1 m south-west of this centre. Using that point for positioning would put the grate on a dolphin.

The private builder checks the unique point, the closed 2 m footway 771591893 and both connected paths 771591898 and 771591899. It uses the [gallery registration](MedinaGalleries.md) for both roofs and both neighbouring basins. A missing, duplicated, moved or reclassified feature leaves the generic Terrain geometry intact. The checks tolerate reversed chains and different ring start nodes. Neither TerrainField nor the pedestrian graph changes.

The apron falls towards the 1.56 m grille at 12 mm per metre, rising to 0.05172 m at the 4.84 m outer radius. The paved walks and rubber meet that edge directly. The original path ribbons continue underneath the floor and emerge at the two shallow stone thresholds. Each lateral edge follows the mitred bottom risers of the existing gallery. The exact northern motifs behind the spray, the drying line and the sequence of heights are estimates from the available footage.

## Spray integration

The three rings carry 24 stainless outlets at radii 1.165, 1.69 and 2.266 m. Twenty heads are running in the chosen pattern. Six shared meshes range from 0.38 to 2.17 m of rise. Each uses the existing fountain flight and impact routines. A slender rising thread breaks before the crest. Separated beads have rigid time samples through their poles, with independent highlights down the outside of the falling veil. The landing height accounts for the fall to the centre. The wet surface and glints use the existing opaque reflective Paint path. There are no new light emitters, Water meshes, textures, simulation updates or per-frame allocations.

The original [MedinaSpray](MedinaSpray.md) site guard accepts only the five earlier pools. Its UV interval is specific to them. These vertical jets use a distinct Paint clock at **U = 3298 + elapsed seconds**, within 3298 to 3299.5. V comes directly from the shared encoder. Jet and Drop carry normalised flight progress, Foam and Fleck carry vertical travel in metres, and Ripple carries zero weight. Source and instance phase stay common to the stem, fragments and delayed impact.

The renderer needs to recognise that interval for static Paint within 3 m of the court centre at world y −0.03 to 3.70 m, before its original site and clock rejections. Subtract 3298 for the court clock and retain the existing V decoder. The original shader alone draws the geometry at rest. This change is separate from the portable Terrain work.

On the current map the undeformed spray uses U from 3298 to 3299.45532 and V from −3487 to −3302. The six source slots are 2, 7, 12, 17, 22 and 27 in ascending order of rise. The lowest tip of a returning drop goes just below the stone. Keep that tip in the animation bounds so it moves with the rest of the drop.

| Real-map vertex bounds in metres | X | Y | Z |
| --- | --- | --- | --- |
| Spray only | 118.939667 to 123.124336 | −0.021063 to 2.202916 | 188.590561 to 193.126007 |
| Court including bedding | 106.476883 to 133.808121 | −0.135280 to 2.202916 | 179.851669 to 201.686081 |

## Portable verification

Run `bash tests/check-medinasplash.sh` and `bash tests/check-terrain.sh` on Linux. The first accepts an optional PPM filename for a 1,224 × 864 unlit top view at 36 pixels per metre. It compares the complete Terrain mesh and placement streams against a build with the fountain selector disabled. It rasterises the pad, original ground and actual gallery steps independently. It also checks the registration fallbacks, materials, bounds, crest and return clocks, impact delays, phase wrap, geometry costs and distance cuts. It does not exercise Metal.
