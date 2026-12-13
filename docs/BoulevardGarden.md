# Pearl Boulevard west slip garden

The single-lane slip 162348033 leaves the Porto Arabia welcome garden and runs beside Pearl Boulevard 151542337 to the bridge. Before this change its divider was bare pale ground and the right-hand lawn carried the generic round trees and fallback palms of the area pass. Drive 23 (boulevardRoll22 Q_7944 to Q_8094), the provisional blvdEye22 matched views, blvdLane22 m9, m11 and r2_8, the survey strip and the north-up shots pSlip22 and pWest22 fix the layout. Plantings change across dates (red, white and pink bedding in Q_8004, marigolds in Q_8022), so the stills fix grouping, spacing and edges rather than individual plants.

## What is built

All positions are slip stations s (metres from the first node) and offsets d from its centreline, positive to the right of travel. `src/BoulevardGarden.hpp` holds the frame, the site tables and both templates.

| Part | Where | What |
| --- | --- | --- |
| Divider bed | s 165 to the taper at x = -1015 (s 306.2), between the two paved verges | 24 kerbed pieces of about 6 m. Pale Stone kerbs 0.16 m wide stand 0.30 m above Terrain's divider surface (y -0.10). Dark mulch fills to 0.24 m. Two end kerbs close the run. The bed is 4.2 to 5.2 m wide and stops 0.2 m short of Roads' 1.6 m paved strips on both sides. |
| Bed planting | on the mulch | A continuous clipped hedge, 1.2 m wide and 0.55 m above the mulch, on the boulevard side. The slip side follows the real sequence of Q_7986 to Q_8040 (see Bed planting below): clipped green to the hedge, red and white mounds, clipped green, yellow mounds, clipped green, red and white mounds. The middle holds four clipped balls, one cone and two small frangipani-like crowns (tree family 11). |
| Taper | x > -1015 | Left clear. No geometry of the site lies left of the slip east of the taper station. |
| Lawn palms | garden 1036003536, s 66 to 450 | 21 feather date palms (stocks 1 and 4, booted trunks), with crowns 8.9 to 11.8 m high in groups of 2 to 5 (Q_7944, Q_7956, Q_8004, Q_8022, between the towers, and the Q_8094 row). The lawn under the towers stays open from s 300 to 345 and 362 to 418. |
| [Lawn hedge](SlipHedges.md) | Five runs beside the right verge, with the open gap at s 146–166 | Clipped planting bends back into the lawn. The six isolated low flower patches were removed after the stereo survey. |
| Lawn trees | s 160, 292, 301 | One pruned small tree (Q_7980) and two irregular broadleaf crowns (Q_8040). |

The site stops 8.9 m short of the bridge (east limit x -892.9). The welcome garden west of s 55 (PortoGarden, PortoWelcome water and signs), the roads, the green islands and the Hayr Al Khirregana verge row and lamps are untouched.

## Bed planting

`src/BoulevardBloom.hpp` (included by BoulevardGarden.hpp) plans the slip side of the bed, between the slip-side kerb and the boulevard hedge, from the drive 23 stills (lampFit22 Q_7986 to Q_8040, against the native lowbeam19 sg8 and west23 Q_8022 views). The earlier treatment was two flat ribbon rows, about 0.1 m high, with a 1.4 to 2.4 m strip of bare mulch between them and the hedge.

| Stretch (s) | Real frames | Planting |
| --- | --- | --- |
| 165 to 195.5 | Q_7986, Q_7995 | Short clipped green, 0.30 m, from the kerb to 8 cm short of the boulevard hedge, round the small tree. |
| 195.5 to 221 | Q_7998 to Q_8007 | Red and white mounds round the speed disc and the s 206.4 pole. |
| 221 to 242.5 | Q_8010 to Q_8019 | Clipped green, 0.42 m, with the green shrubs. |
| 242.5 to 268.5 | Q_8019 to Q_8028 | Saturated yellow mounds round the fifth pole (s 254.3). |
| 268.5 to 289.5 | Q_8031, Q_8037 | Trimmed green, 0.46 m, with the ball and cone. |
| 289.5 to the taper | Q_8040 | Red and white mounds again round the s 298.8 pole. |

Zones switch on the 3.93 m bed steps, so the clipped pieces and the flowering runs meet without a gap. Clipped green is the kit Abraj hedge stretched across the bed. Each flowering run has:

- A kerb edging: one kit Abraj ribbon per step, 0.74 m wide and raised 1.6 to 2.0 times, so the blooms stand 0.10 to 0.19 m off the mulch and tilt enough to read in perspective. Red and white is ribbon 0 as built. Yellow is the white-and-pink ribbon 1 with tint (1, 0.95, 0.12): its white blooms turn rich yellow and its pink ones orange. Each piece opens 0.63 m either side of a bed pole.
- Mounds behind it: kit flower beds (makeBed: 1 white, 2 yellow, 3 orange-red tinted (1, 0.76, 0.86) to a true red) in one or two staggered rows at about 2.5 m pitch. Each is a different length, height (0.92 to 1.38 times; yellow is the tallest), width and heading (within 0.09 rad), with ragged ends that tuck into the neighbouring clipped pieces. Red and white alternate in bands every 4.3 m. Mounds slide along the bed or shorten to stay clear of the poles (0.58 m from each pole centre), the topiary and the bed trees. Each mound's mulch disc sits 4 to 10 mm under the bed mulch, and its leaf lumps reach below it.

No mesh is added and no shader changes. The cone at s 211 and the ball at s 292 are dropped, because the real flowering stretches round those poles carry no topiary.

## Integration

Landscape.cpp includes the header once, defining `PEARL_BOULEVARDGARDEN_PLACE` so the Ctx section compiles there only. `boulevard_site::place` runs right after `placeNobili`, after every other selection and the thinning, so nothing elsewhere changes order or spacing. `boulevard_site::finish` appends the two bed templates after the West Garden's meshes and adds the bed and palm instances. Later passes (the east median dressing in EastDates.hpp) append their own meshes after the pair, so the pair is not necessarily last; the test finds it by exact identity.

Generic placements give way only in the two zones: everything except lamps and benches on the divider between the bed start and the taper, and on the lawn the area-pass datum (y -0.04) within 17 m, plus any generic stem within 12 m of the slip. Their solids go with them.

Registration checks the exact traces of the slip (15 nodes; secondary_link, oneway, width 3.4, maxspeed 80), the boulevard (27 nodes; secondary, oneway, width 6.8) and the garden ring (37 nodes; closed, leisure garden). A missing, duplicated, moved, cropped or retagged way leaves the generic placement as it was.

Reuse: the hedges, ribbons, cones, balls, beds, trees and palms are shared kit meshes. The palms use their three shared bands (0 to 26, 23 to 88 and 82 to 680 m) and, like the Porto fans, add no skyline chunk geometry. The only new meshes are the bed body and end kerb, at 9,072 bytes.

## Checks

Run `bash tests/check-boulevardgarden.sh` on Linux. It builds Map, Terrain, Roads and the Landscape layer and compares the real map with a control that differs only in the slip's maxspeed, a tag Landscape never reads. Measured on 13 December 2026:

- Registration accepts the real map and rejects an empty map, a missing slip, a duplicated boulevard, a moved slip node, a cropped slip, a widened boulevard, a moved boulevard node, an opened lawn ring, a retagged lawn and a two-way slip. The empty map places nothing.
- Builds are identical when repeated, including a rebuild after the control. The two private templates are found by exact identity with `bedBody()` and `bedCap()` (one adjacent pair, none in the control, cross-checked against the longest common mesh prefix and suffix). Every other control mesh maps to the same content at its index, shifted by two after the pair; only skyline chunks over the site may differ. Placements are compared with control mesh ids mapped the same way.
- Re-measured on 13 December 2026 at 1ef2825: 86 generic instances were removed (28 LOD0 stems), all inside the two zones and none of them lamps. Every addition lies inside the site. 24 bed bodies, 2 caps, 23 palms, 12 trees, 104 hedge pieces, 169 low pieces.
- Low planting and kerbs are at least 1.29 m from any lane edge. Trunks and crowns below 4.5 m are at least 1.79 m from a lane edge, and new stems at least 3.68 m (35 new stems). The stem gap to every other solid is at least 2.61 m. Lamp count is unchanged.
- Each bed piece sits on Terrain Land at y -0.10. Each palm sits on Terrain Grass at its exact height.
- Mesh data changes by -28,560 bytes, because the private templates add 9,072 and the removed generic crowns leave the chunks. Instances change by +398. The layer has 64,445 instances and 36,680,052 bytes.

The layer is close to its ceilings. With the site in place 20,108 bytes, 22 site instances (cap 420) and 255 layer instances (ClockGardenTest, 64,700) remain, so any further planting here has to free placements first.

Run `bash tests/check-gardenproof.sh` on Linux to prove the test itself: the real build passes, and five negative controls built with `GARDENPROOF_PERTURB` (the two meshes after the pair swapped, one of their vertices moved, one east-median placement moved 0.5 m, a third bed template, a cropped shared mesh) each fail on their own assertion.

Run `bash tests/check-boulevardbloom.sh` on Linux for the bed planting. Its zones are read from the real frames and kept apart from BoulevardBloom.hpp, so the same test measures any planting. Measured on 13 December 2026 (the earlier ribbons in brackets):

- Top-down, LOD0, slip side of the bed: bare mulch 12 to 20% in the flowering stretches and 0% in the clipped ones (earlier up to 71%). Mean planting height 0.26 to 0.66 m (0.08 m). The longest stretch with planting across less than a quarter of the bed is 0.50 m (7.75 m).
- Driver's eye, 1.64 m, from the slip, 4 to 30 m ahead: soil 0.6 to 7.7% of the bed's pixels (30 to 42%). Red plus white 23% and 22% in the two red-and-white stretches (2 to 4%), yellow 13.6% in the yellow stretch (0%). From the boulevard's near lane: red plus white 40% and 47%, yellow 17.6%.
- 30 to 90 m (LOD1): no soil, red and white 7 to 9%, yellow 1.9%. The kit's far flower beds and ribbons carry fewer, larger blooms, so the yellow thins with distance.
- No leaf mass floats above the mulch, nothing low comes within 0.49 m of a bed pole's centre (stem 0.28 m) and nothing passes the taper. tests/check-boulevardgarden.sh, check-boulevardlamps.sh, check-portogarden.sh and check-clockgarden.sh pass unchanged.

## Caveats

Colours are measured from vertex colours times tints, before light, with the alpha-tested leaf cards counted as half opaque; the lead's Metal captures are the check on the lit result. The kit flower bed's leaf cards still show more green than the real marigold mass, whose blooms hide their foliage.


The divider lamps in the stills are not modelled by any layer, so the bed has none. The bed start (s 165) follows the end of the Roads trench parapet (last face at s 138.5) and the first planting in Q_7980. The blvdEye22 camera fit is provisional (median 0.7 m on the road), so the lead's native cameras should confirm the palm groups and the frangipani positions.
