# Floresta circle approach sign

Pearl Boulevard (1293795419) towards the Floresta Gardens circle (151530851): the 6 m arched ivory frame with the dark cobalt destination panel on the right verge, about 50 m before the circle. Evidence: rectification fashtPanel33, footage blueFrame33 c26 and c36, survey frame Q_9178, triangulation blueRefine33. Signs owns it as one placement, `fasht_panel`, from `src/FashtPanel.hpp` (registration, seat, contacts and mesh). Nothing is copied from footage: lettering is CoreText, the diagram and relief are geometry.

## Seat

- Triangulated outer frame corners at grade: driver's left (1139.376, 4.603), right (1135.827, 7.574); 4.63 m apart, top 5.97 m. Centre (1137.6015, 6.0885), panel axis left to right (-0.767, 0.642), face normal (-0.642, -0.767), yaw 140.07 deg (road heading 131.13 deg; the sign is turned about 9 deg towards the driver, as surveyed).
- On the road: d +12.29; s 2717.72 on the bare polyline chain (axis26 reads 2717.58; the test allows 0.2 m). Footprint including plinths spans d 9.88..14.71, clear of the planned walk (d 4.5..8.5) and cycle lane (d 15.3..18.1).
- Grade: TerrainField Grass at -0.055 under the panel and the right post; under the outer half of the left post the ground is Land at -0.105. The seat is -0.055. Plinths run from 0.10 m below the seat to the 0.52 m cap top, so both posts are buried 5 to 10 cm and touch the grade; the rendered ground under both posts and the middle is Grass at -0.055.

## Fitting (metres, from the rectification at 7.33 mm/px)

| Part | Size |
| --- | --- |
| Frame | 4.63 x 5.97, 0.50 deep, ivory stucco; jambs 0.568 wide; header over a lobed arch |
| Opening | 3.494 wide; flat shoulders at 4.31, concave lobes rising to 5.00 at x 0.68, low pointed crown at 5.24 |
| Lip | 0.07 band, 0.03 proud, mitred round the opening and down both jambs |
| Panel | recessed 0.10 behind the frame face, 0.62 to the arch; vertical cobalt gradient (0.04, 0.16, 0.46) at the foot to (0.21, 0.44, 0.78) under the crown; ivory sill 0.55..0.62; open shadow gap beneath |
| Plinths | one under each jamb, 0.66 x 0.62 with its own 0.72 x 0.68 x 0.06 cap |
| Diagram | white ring centre (0.179, 2.09), r 0.205..0.27; left, ahead and right arms with heads to 0.42; approach stem to 0.60 below |
| Relief | small original pearl (r 0.07) over three waves under the crown; no other branding |

1,401 triangles, 2,546 vertices, 139,020 bytes, no coplanar overlaps. Contacts: one round contact (r 0.40, h 5.97) on each post and four (r 0.20) across the panel.

## Legend and atlas

Fourteen lines, each a white CoreText run (HelveticaNeue-Bold, GeezaPro-Bold) on its own slab: title "اللؤلؤة قطر" / "THE PEARL QATAR"; ahead "لا بلاج فيلا (جنوب وشرق)" / "LA PLAGE VILLAS (SOUTH & EAST)", "حدائق فلورستا" / "FLORESTA GARDENS", "بحري فيلا (جنوب)" / "BAHRI VILLAS (SOUTH)"; left "بحري فيلا (شمال)" / "BAHRI VILLAS (NORTH)", "قرية جياردينو" / "GIARDINO VILLAGE"; right "فيفا بحرية" / "VIVA BAHRIYA". Line left edges and heights come from the rectification (columns at x -0.906, -1.652 and 0.670).

The 4096 sheet has no free 680 px rectangle: the lower-left enamel quadrant is fully used by nine 640 px discs (Shopfronts uses them), the fascias fill the right half. The legend therefore packs as text slabs, not a whole-panel picture, into the one free strip under the fascias: panel `fasht_legend`, 2016 x 50 at (2064, 4036), two rows of 25 px. Slabs are laid on the sign at 196 px/m, the density of a 685 px wide panel. Each slab's ground is painted with the panel's own gradient (`fashtpanel::kGrad`, mirrored as `FG` in make_atlas.mm), so a white-tinted slab over the untextured panel matches it (decoded atlas within 0.5/255). The cobalt field, diagram and relief stay untextured geometry.

make_atlas.mm gains two eighth-column forms: `=x,y` pins a panel anywhere on the 4096 sheet (refused if it or its bleed touches any panel or bleed, or leaves the sheet), and `^panel` marks a legend line packed inside it, measured by CoreText, with its left edge (or `c` for centred) and centre height in metres in the opt column. Lines are emitted to `kAtlasLines` in SignsAtlas.hpp; `kAtlas` gains only `fasht_legend`. Full RGBA comparison against f42c6cc: 142,520 pixels differ, all inside x 2054..4089, y 4026..4095 (the new rectangle and its bleed); every older panel and the existing kAtlas rows are unchanged. Sign.png grows from 1,463,205 to 1,511,448 bytes.

## Registration (fails closed)

Placed only when road 1293795419 (6 nodes, secondary, oneway, pearl=road, name:en Pearl Boulevard, nodes 0, 1 and the last within 5 cm), leg 151530016 (14 nodes, same tags, last node bitwise shared with the road's first) and exactly one pearl=road ring 151530851 (closed, 42 nodes, junction=roundabout, secondary, oneway, sharing the road's last node) are present; the seat and all four footprint corners pass the planner's 0.45 m clearance; and no placement lies within 3.7 m. Otherwise nothing is placed and no coordinate is used.

## Hook

Not committed (shared files): `hook.patch` in the job directory adds to src/Signs.cpp the include, `fashtpanel::append` after TeatroPosts (before ParkTow and EastSpeed, so the exit disc stays last), `fashtpanel::contacts` in obstacles and a 700 m far band; and to src/SignsModels.cpp the include and `fashtpanel::model()`. No generated duplicate conflicts: the nearest placement is the generic round_post 11.6 m back; nothing is removed.

## Checks

`bash tests/check-fashtpanel.sh` (Linux; stage with src, tests, assets/pearl.map, assets/textures/Sign.png; decodes the atlas with ffmpeg or tests/signpreview_decode.py), 8,139 checks: atlas rect and bleed, 14 lines inside the panel and on the sign without overlaps or diagram clash, glyph ink present and unclipped, slab ground equal to the gradient; mesh validity, triangle budget, height, footprint, no z-fighting, UV rule, gradient, areas, materials and winding; seat, yaw, s and d, lane clearance; grade and burial under both posts, rendered grass; no landscape, terrain or road geometry in the box; six contacts with both posts; driver rays 32 m back hit cobalt, white ring, a textured line, ivory jamb, header and both plinths; level rays 0.3 m up pass under the panel; nine guard edits remove only this sign. With the hook applied, check-signs (4,163 checks, 0 failed), check-signpreview (35) and check-parktow pass.
