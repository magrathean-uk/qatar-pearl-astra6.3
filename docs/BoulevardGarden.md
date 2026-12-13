# Pearl Boulevard west slip garden

The single-lane slip 162348033 leaves the Porto Arabia welcome garden and runs beside Pearl Boulevard 151542337 to the bridge. Before this change its divider was bare pale ground and the right-hand lawn carried the generic round trees and fallback palms of the area pass. Drive 23 (boulevardRoll22 Q_7944 to Q_8094), the provisional blvdEye22 matched views, blvdLane22 m9, m11 and r2_8, the survey strip and the north-up shots pSlip22 and pWest22 fix the layout. Plantings change across dates (red, white and pink bedding in Q_8004, marigolds in Q_8022), so the stills fix grouping, spacing and edges rather than individual plants.

## What is built

All positions are slip stations s (metres from the first node) and offsets d from its centreline, positive to the right of travel. `src/BoulevardGarden.hpp` holds the frame, the site tables and both templates.

| Part | Where | What |
| --- | --- | --- |
| Divider bed | s 165 to the taper at x = -1015 (s 306.2), between the two paved verges | 24 kerbed pieces of about 6 m. Pale Stone kerbs 0.16 m wide stand 0.30 m above Terrain's divider surface (y -0.10). Dark mulch fills to 0.24 m. Two end kerbs close the run. The bed is 4.2 to 5.2 m wide and stops 0.2 m short of Roads' 1.6 m paved strips on both sides. |
| Bed planting | on the mulch | A continuous low clipped hedge, 1.2 m wide and 0.55 m above the mulch, on the boulevard side. Two rows of bedding (the Abraj ribbons) on the slip side cycle red and white, pink and magenta, and white and pink every 12 m. The middle strip holds six clipped balls, two cones and two small frangipani-like crowns (tree family 11). |
| Taper | x > -1015 | Left clear. No geometry of the site lies left of the slip east of the taper station. |
| Lawn palms | garden 1036003536, s 66 to 450 | 21 feather date palms (stocks 1 and 4, booted trunks), with crowns 8.9 to 11.8 m high in groups of 2 to 5 (Q_7944, Q_7956, Q_8004, Q_8022, between the towers, and the Q_8094 row). The lawn under the towers stays open from s 300 to 345 and 362 to 418. |
| Lawn hedge and beds | d 6.0 to 6.4, and d 4.9 in front | Low box hedge in 4 m pieces over four runs, with gaps at every trunk, and six 2 x 1 m beds of pink, white and orange-red. |
| Lawn trees | s 160, 292, 301 | One pruned small tree (Q_7980) and two irregular broadleaf crowns (Q_8040). |

The site stops 8.9 m short of the bridge (east limit x -892.9). The welcome garden west of s 55 (PortoGarden, PortoWelcome water and signs), the roads, the green islands and the Hayr Al Khirregana verge row and lamps are untouched.

## Integration

Landscape.cpp includes the header once, defining `PEARL_BOULEVARDGARDEN_PLACE` so the Ctx section compiles there only. `boulevard_site::place` runs right after `placeNobili`, after every other selection and the thinning, so nothing elsewhere changes order or spacing. `boulevard_site::finish` appends the two bed templates after all other meshes, including the West Garden's, and adds the bed and palm instances.

Generic placements give way only in the two zones: everything except lamps and benches on the divider between the bed start and the taper, and on the lawn the area-pass datum (y -0.04) within 17 m, plus any generic stem within 12 m of the slip. Their solids go with them.

Registration checks the exact traces of the slip (15 nodes; secondary_link, oneway, width 3.4, maxspeed 80), the boulevard (27 nodes; secondary, oneway, width 6.8) and the garden ring (37 nodes; closed, leisure garden). A missing, duplicated, moved, cropped or retagged way leaves the generic placement as it was.

Reuse: the hedges, ribbons, cones, balls, beds, trees and palms are shared kit meshes. The palms use their three shared bands (0 to 26, 23 to 88 and 82 to 680 m) and, like the Porto fans, add no skyline chunk geometry. The only new meshes are the bed body and end kerb, at 9,072 bytes.

## Checks

Run `bash tests/check-boulevardgarden.sh` on Linux. It builds Map, Terrain, Roads and the Landscape layer and compares the real map with a control that differs only in the slip's maxspeed, a tag Landscape never reads. Measured on 13 December 2026:

- Registration accepts the real map and rejects an empty map, a missing slip, a duplicated boulevard, a moved slip node, a cropped slip, a widened boulevard, a moved boulevard node, an opened lawn ring, a retagged lawn and a two-way slip. The empty map places nothing.
- Builds are identical when repeated, including a rebuild after the control. Only skyline chunks over the site change among the shared meshes.
- 62 generic instances were removed (18 LOD0 stems), all inside the two zones and none of them lamps. Every addition lies inside the site.
- Low planting and kerbs are at least 1.29 m from any lane edge. Trunks and crowns below 4.5 m are at least 1.79 m from a lane edge, and new stems at least 3.32 m. The stem gap to every other solid is at least 1.34 m. Lamp count is unchanged.
- Each bed piece sits on Terrain Land at y -0.10. Each palm sits on Terrain Grass at its exact height.
- Mesh data changes by -22,368 bytes, because the private templates add 9,072 and the removed generic crowns leave the chunks. Instances change by +376. The layer stays inside LandscapeTest's ceilings at 64,907 instances and 36,651,888 bytes.

The layer is close to both ceilings. With the site in place, 48,272 bytes and 93 instances of headroom remain, so any further site in this layer has to free space elsewhere.

## Caveats

The divider lamps in the stills are not modelled by any layer, so the bed has none. The bed start (s 165) follows the end of the Roads trench parapet (last face at s 138.5) and the first planting in Q_7980. The blvdEye22 camera fit is provisional (median 0.7 m on the road), so the lead's native cameras should confirm the palm groups and the frangipani positions.
