# St Regis arrival court

The hotel keeps its mapped outer wings, pool terraces, headland and existing roof kit.
The inside edge now steps back behind a low limestone hall. From the bridge the
driver sees an eight-bay hotel wing between two much nearer wings. The three
upper rows of rooms, central pair of roundels, ribbed ballroom wall and tall
blind slabs break up the former continuous arcade.

## Survey fit

The reference is video 01 and the aligned Marsa court 18 solve. All coordinates
are metres in the map frame. North is negative Z. The upper landing is at
Y 12.45. Only landing-level parts use this as their local origin. The hotel
storeys, slab tops and roof silhouette use absolute heights.

| View | Modelled feature |
| --- | --- |
| Q_5151, Q_5172, Q_5196 | Clear gap between the tall wings, ribbed ochre walls, low end pavilions and rose-copper domes |
| Q_5256, Q_5264, Q_5268 | Projecting north rooms, pale finials, pointed marble surrounds, three upper rows behind alternating shop arches |
| Q_5288, Q_5292 | Raised bronze crest, small raised T and lozenge in ST REGIS, separate MARSA ARABIA line |
| Q_5296, Q_5302, Q_5308 | Four screened piers, stepped corbels with central cusp, recessed soffit, bronze rings and grille |
| Q_5314, Q_5318 | Three pairs of glazed doors inside the large arch, flanking pilasters, darker base and recessed side doorway |
| Q_5331, Q_5338 | Bronze parapet, short and long spans, dark north reveals, double colonnade and clear passage |

The sign wall is centred at (−585.00, 82.25) in X,Z, with its front normal
parallel to (−4, −1). The crest centre projects near (565, 275) in the
1280 × 720 Q_5288 frame. The arch crown is at Y 18.38, the wall cap at
Y 24.37 and the glazing about 3.16 m behind the face. The lettering and
intertwined crest use relief strokes. The geometry approximates the filmed
letterforms. The partial canopy inscription and retail signs are omitted.

The lobby and canopy are separate. The canopy is square on the south frontage.
Its four 1.55 m plinths stand at (−606.95, 87.45), (−617.40, 82.92),
(−611.48, 97.90) and (−621.93, 93.37). The north gallery runs from
(−609.65, 21.40) to (−616.44, 42.00). Its middle arch heads span the
service route without intermediate shafts. The south gallery runs from
(−630.65, 72.60) to (−639.35, 92.43). The apron supplies the floor beneath
the colonnades, door reveals and canopy.

## Integration and checks

`landmarks::regis` remains the entry point. `regisMasonry` handles the
shell and includes the new private court kit through `LandmarksHotels.hpp`.
The named placement requires closed way 876258916, the 33-point ring and
six matching map anchors. A different footprint retains the generic building
fallback. The shell suppresses repeated bay stacks on the new inside edges
only. No extra textures, map layers, runtime data or front-end changes are needed.

Run `bash tests/check-regisarrival.sh` on Linux. It validates the meshes and
storage budget and checks every triangle of the shell and court against all
201 segments between the 202 solved camera centres, in plan, at all heights.
For both paved circles and the approach corridors it reserves 5 m above even
the highest road level. The grade-plan centrelines are test fixtures, independent
of the road builder. The test checks the pier bases and capitals in world space.
It also rasterises the masonry from Q_5288 to check visible metal, glass and
the ochre recess. This diagnostic intentionally excludes the foreground eagle,
trees, parked cars and other partial occluders. It does not reproduce Metal
lighting or substitute for an integrated drive.
