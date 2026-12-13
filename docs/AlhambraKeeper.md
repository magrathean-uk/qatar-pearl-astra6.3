# Medina fountain garden groundskeeper

A groundskeeper cleans the south opal globe of the east twin lamp beside the [north fountain](AlhambraGarden.md). They wear a royal blue long-sleeved uniform, a lemon-lime vest with two silver bands, a yellow cap and dark shoes. They hold a thin claret pole in both hands. A small blue bucket trolley stands behind them to the north, and a yellow folding A-frame stands between them and the lamp. The scene follows the survey stills Q_1640 to Q_1668 and the keeperSketch23 crop sheet. I left out the exhibition and the crowd.

## Placement

The kit reads the south globe from the landscape's luminous mesh at the east standard (foot at 147.27, 73.86). On the supplied map the globe centre is (147.193, 3.170, 74.319) and its radii are 0.188 m across and 0.181 m high. All feet, wheels and board feet stand on Pavers at y −0.105.

| Item | x, z (m) | Note |
| --- | --- | --- |
| Keeper stance | 148.60, 74.36 | facing west (yaw −1.62), left foot forward |
| A-frame | 148.04, 74.50 | 0.42 m from the nearest shoe, 1.00 m from the lamp foot |
| Trolley | 148.86, 73.12 | 1.13 m from the nearest shoe |

I started from the supplied solve. I moved the keeper 12 cm west and 7 cm south, the trolley 11 cm west, and the board 13 cm west and 9 cm south. These moves keep the props apart and keep the trolley off the east footway (771833691). With the Q_1644 camera the feet project to (1052, 386) and the top of the cap to (1055, 300), within 15 px of the marker. The globe projects to (1006, 218). The build checks three boxes (the standing volume, the trolley and the board) against every static surface except flat walking paving. The hedge, bollards, palms, standard and planters are all clear of them. The nearest pedestrian on any route in 600 s comes within 19.96 m. No prop is within 100 m.

## Motion

Each loop lasts 8.4 s. The keeper reaches up, wipes in two or three strokes, lifts the pole away and relaxes. Then they glance down at the board and along the footway. Every cycle varies the stroke width, the height and the number of strokes, but the rest pose stays the same, so the motion is continuous at each cycle boundary. The pole is rigid. Both hands stay at fixed points on it, 0.22 m above and 0.16 m below the point between the hands. The arms bend by two-link IK to the hand centres, and the error measured on Linux is 0.0000 m. While wiping, the side of the soft wool sleeve rests on the globe surface, 3 mm into the wool, across ±0.54 rad of azimuth. When lifted, the pole is 0.1 rad more upright and the sleeve stands 0.22 m clear of the glass. The shoes never move, and the hips travel at most 44 mm. The torso swivels by ±0.09 rad with the strokes, and the head follows the sleeve.

## Integration

The kit is private to StreetLife in `src/AlhambraKeeper.hpp`. It is built after the Teatro attendant and drawn after it. It appends 17 meshes (259,896 bytes): seven near body templates, seven coarse ones, the pole, the trolley and the board. It adds no static placements, so every existing placement and actor keeps its index. The sign meshes built later move up by 17. The keeper is daytime only, and at night nothing is emitted. Within 110 m of the eye it emits 15 dynamic parts, with the detailed figure inside 40 m. Near, the parts total 5,342 triangles; far, 2,275. The registration requires fountain 10704110, the east footway 771833691 and the lamp in the landscape. Without them nothing is built.

Materials are Cloth for the uniform, vest, cap and sleeve, Interior for the plastic trolley and board, Metal for the ferrule and handle, and Tyre for the casters. No vertex colour is above 0.9. No public API, lighting, landscape, map or graph changes.

## Linux checks

Run `bash tests/check-alhambrakeeper.sh`. It runs the keeper test and the Teatro attendant regression. Add `--streetlife` to run the StreetLife suite as well. Set `ALHAMBRAKEEPER_PPM=<dir>/` to write CPU views. The keeper test compares a full build with one that lacks the fountain ID. It checks the static placements, the roster and the remote dynamic lists. It also checks globe contact, grip error, the linked joints, planted shoes, contact with the real paving, and part intersections with the scene and with the props. Further checks cover pole clearance from the body (0.081 m), Q_1644 projection, culling, LOD and night. Metal appearance and capture belong to native integration.
