# Porto Arabia Tower 10 from the G slip

Tower 10 (La Croisette, OSM way 324810764) is the pale limestone tower after the pink Tower 9 on the right of the G drive. The private fitter in `src/MarinaTen.hpp` recognises the way by all fourteen surveyed corners (25 mm tolerance, any first corner, either order), its unique plot, name, building type, 25 levels, ground base and 110 m height. A changed, split or renamed plot keeps the generic Porto tower.

Only the faces turned towards the slip and the Hilton turn are refitted: the four flank runs facing the slip (map edges 0, 2, 4 and 6), their short returns (5 and 9) and the 45.7 m head (edge 13). The marina end, the north-east flank, the inner steps, the common roof slabs and the terracotta crest keep the existing model, colour and visibility ranges. The podium below these faces keeps its arcades but takes the limestone tint.

## Reading the footage

`elevations24/T10-registers-slip.jpg` (Q_8024, Q_8041, Q_8057, Q_8066), `pair10.jpg` and `T10-Avenue-8026.jpg` show the slip flank. The end register is mostly Tower 9; only its left edge (Q_8025, Q_8027) shows the end of a Tower 10 stack, tribune and roof. The 4K frames Q_8041 and Q_8064 and the native Q_8058 confirm the assignment: from the slip the driver sees the flank square on (cos 0.9 at Q_8064) and the head obliquely.

* Deep stacks of broad bowed balconies with white balustrades hold the corners. Over the lower stacks a sloping lead pent roof on raking struts at about 67 m (rectified 67.7 m); above it a shallower stack of four floors.
* A central strip of paired square lights, one pair per floor, separates two stacks on the wide faces.
* An uppermost tribune of tall round-headed openings (three over each stack, a pair over the strip) at about 83 to 89 m, under very pronounced overhanging roof planes.
* A lower projecting wing at the head end of the flank: three rows of loggias in two groups of three, the top row arched, under a cornice and lean-to roof at about 31 to 33 m.

Rectified heights carry several metres of parallax. Depths, colours and the hidden faces are estimates.

## Geometry

The existing levels are kept: ground 5.27 m, pitch 3.955 m, podium top 17.1 m (level 3), eaves 99.6 m and crest base 100.2 m. Stacks run floors 4 to 15, the pent sits at level 16 (68.55 m), the upper stack floors 17 to 20 (0.72 depth), and the tribune from level 21 (88.3 m) to the eave. The strip runs floors 4 to 19.

| Element | Model |
| --- | --- |
| Balcony slab | Parabolic bow, 2.1 m out at the centre, 0.85 m at the cheeks, doors 0.3 m behind the wall |
| Stack width | 9.2 m on the head and long flank, narrower on the short runs |
| Square lights | 1.5 m by 1.5 m, 0.38 m reveals, sills at 1.05 m |
| Tribune | 0.5 m proud, 0.9 m deep openings, slender piers, frieze and cornice |
| Eave | 2.1 m overhang, flat shaded soffit with corbels, roof plane rising to the crest ring |
| Wing | Front 0.55 m inside the plot line, loggias 1.05 m deep, cornice on the plot line |

Everything stays inside the surveyed plot, as `check-marina.sh` requires, so the bows, pent and eave stop at 2.1 m in front of the 2.13 m shaft inset. Convex corners hip the eave outwards and re-entrant corners pull it back.

Soffits, recess heads and the glass under each slab are vertex-shaded darker, so occlusion reads without the Metal pass. The limestone is warm white (0.917, 0.872, 0.787) with paler balustrades.

## Cost and ranges

The balcony run and the strip are four-floor meshes on the Marina bands (46, 215, 938, 16,000 m), simplifying to fascia, solid band and soffit with distance. The tribune pair uses near and far meshes on the same bands, the pent one instanced mesh, the corbels the 683 m detail chunk. Plain walls, courses, eaves and the wing live in the shared block chunk.

On Linux on 13 December 2026: district mesh bytes 106,615,692 to 106,863,552 (+247,860), instances 137,836 to 137,658 (-178), peak over the 80 starting views 692,752 triangles (was 692,852). The isolated tower from the three registered drive eyes peaks at 36,903 triangles against 38,281 generic.

## Checks

On Linux run `bash tests/check-marinaten.sh [views]`. It probes the placed indexed triangles at 20, 130, 400 and 1,300 m: bowed slab projection and profile, door depth, rail, shaded soffit and glass, recessed square lights and piers, dark tribune openings, eave soffit depth and roof plane, pent lip, roof slope and strut, wing loggias and cornice. It casts sight lines from Q_8025, Q_8040 and Q_8064, checks the plot envelope, the unchanged marina faces and crest height, fallbacks for renamed, re-numbered, moved, 24-storey, 111 m and split plots, ring order, and the storage and instance budgets. The optional directory saves CPU projections from the three drive eyes (no Metal lighting).

Known limits: the inner step faces (map edges 1 and 3) and the marina side stay in the generic orange model and show as thin strips at the re-entrant corners. The head end has two stacks and a strip by analogy with the slip flank; only its edge is observed.
