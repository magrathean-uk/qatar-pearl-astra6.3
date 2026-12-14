# Street 181 crossroads signal heads

The Pearl Boulevard crossroads with Street 181 and Hayr Al Khirregana gets its own signal masts and working heads. They replace the seven generic, hash-coloured `signal_r`/`signal_g` posts that Signs placed at this site only. Every other junction, sign and fixture is unchanged.

## Sources and fit

The eastbound set follows the triangulated mast in `builds/scripts/uvSignal26.txt` and `uvsignal26-8640.jpg`, with the levelled frames Q_8628, Q_8640 and Q_8652. The footage frame sits about 5 m behind and 2 to 5 m wider than the rendered road (the yellow box ends at u 11 in the footage grid and at u 16.1 on the rendered road, see [MedinaBox.md](MedinaBox.md)). So I mapped the footage points onto the rendered kerbs and then moved each base to the nearest point with the needed clearance from the actual `RoadFootprint` carriageway, including the side streets and slips.

| Footage (u, v, height) | Rendered |
| --- | --- |
| Overhead heads (11.17, −0.30, 7.18) and (10.92, 3.17, 7.05) | Heads over the two eastbound lanes at v −3.0 and 0.6, centres 7.04 and 7.12 m |
| End post (10.8, 7) with a low perpendicular head | Mast m1 at (17.4, 6.4), 1.20 m from the nearest carriageway, low head at 3.55 m facing Hayr northbound |
| Island lens (14.4, −3.44, 2.89) | Post p1 on the median beyond the box at (19.6, −4.7), head at 2.9 m |

The other approaches are not in the footage. I built them as the half-turn of the eastbound arrangement fitted to their own kerbs, so they have lower confidence: the westbound mast m3, the near-side corner posts, the two median noses and the Street 181 and Hayr islands. Positions there may be off by a lane width compared with the real street.

## Plan

Local frame: origin world (110, −137.4) in x,z; u along (1, .365) normalised (eastbound), v along (−.365, 1) normalised (to the eastbound driver's right).

| Key | u | v | Kind | Heads (traffic faced) | Clearance |
| --- | ---: | ---: | --- | --- | ---: |
| medina_m1 | 17.4 | 6.4 | 7.9 m mast, swan elbow, arm to v −3.6 | 2 overhead eastbound, 1 northbound | 1.20 m |
| medina_p1 | 19.6 | −4.7 | 3.55 m post | eastbound far side, westbound bay | 1.10 m |
| medina_p2 | −12.6 | −4.55 | 3.55 m post | eastbound bay, westbound far side | 0.90 m |
| medina_p3 | −14.0 | 5.2 | 3.55 m post | eastbound near right, southbound far side | 1.10 m |
| medina_m3 | −13.0 | −22.2 | mast, arm to v −12.2 | 2 overhead westbound | 1.70 m |
| medina_p4 | 23.5 | −18.7 | post | westbound near right, northbound far side | 1.90 m |
| medina_p5 | 8.8 | 9.0 | post | northbound (Hayr link) | 1.20 m |
| medina_p6 | 8.0 | −19.5 | post | northbound far side, southbound near left | 2.20 m |
| medina_p7 | −7.5 | −27.0 | post | southbound near right | 0.80 m |

That is 9 fixtures and 17 heads: 5 eastbound, 5 westbound, 4 northbound, 3 southbound. Overhead heads hang at least 6.2 m above the carriageway. No pole head overhangs a carriageway. No static part is lower than 5.6 m above a carriageway. Nothing stands in a lane, on a crossing or on a free-turn slip; the slips get no heads.

## Integration

`src/MedinaHeads.hpp` (namespace `pearl::medinaheads`) is header only and portable.

- `site(map)`: true only when the seven mapped signals 9568795994 to 9568796000 are traffic_signals nodes within 0.1 m of their surveyed positions and on their one-way approach ways as shared vertices, and the ten yellow-box roads keep their lane counts and endpoints within 50 mm. Otherwise the site is disabled and Signs places the generic heads as before.
- Signs: `nodes()` skips the owned signals while `site(map)` holds and adds the nine `medina_*` placements with instance yaw 0. `makeTemplate` returns `mastMesh(key)` (silver pole, elbow, arm, plinth, black head clamps). `obstacles()` gives each one Motion fixture at the base (mast radius 0.15 m, post 0.10 m, heights 7.9 and 3.55 m), so collision matches the visible poles. They are drawn to 520 m.
- Heads are not static. `build(scene, map)` adds eight head meshes once (200 mm pole head and 300 mm overhead head; red, amber, green and dark). `draw(frame.dynamic, meshes, U, V)` adds the 17 instances each frame, the boulevard aspect for eastbound and westbound heads and the crossing aspect for northbound and southbound heads. Only the active lens uses Lamp (emissive by day and night); the others are dark Paint, so each head shows one clean circle, also in mirrors.
- `src/App.mm`: builds the meshes after `buildStreetLife` and before the renderer upload, reads `medinacycle::present(map)` once and, in `frame()`, maps `medinacycle::lamp(boulevard, motion.medinaSignalTime())` to the aspects. Play and capture both go through `frame()`, so they share the one clock. If the controller does not register the site the heads are drawn dark. There is no HUD, switch or override, and the player's car is not controlled.

The phase table is the wave26p-medinacycle contract, a gameplay approximation that the footage does not supply. These heads keep no time.

## Caveats

- `src/App.mm` needs `src/MedinaCycle.hpp` and `Motion::medinaSignalTime()` from wave26p-medinacycle. The branch builds the app only after that merge. The portable code and `tests/check-medinaheads.sh` do not need it. When the header is present the test also checks the real `lamp()` and `present()`.
- Landscape solids (lamp columns, palms) are not in the portable check. Motion drops any fixture that reaches into a lane in any case. The native shots should confirm no street lamp shares a base.
- The arm, elbow and head sizes are typical Qatari overhead hardware read from the footage, not measured drawings.

## Checks

`bash tests/check-medinaheads.sh` (Linux, hostman) builds against the real map. It checks registration, the nine plan entries and their unique keys, that no stale generic head remains at an owned node, the base clearances above, paved ground, one fixture per base with no overlap with any other sign fixture (gap above the radii plus 0.3 m), mesh validity and budgets (each mast under 1,400 triangles, heads under 600), that head yaw faces its traffic and lies within 40° of a driver 30 to 40 m upstream, that the clamps line up and the overhead heights hold, that each aspect lights exactly its own lens on every head for all 16 boulevard and crossing combinations, and, with the controller header, that 0 to 100 s never releases both groups. Negative controls: moving signal 9568795997 by 1.5 m, deleting 9568795994, retagging 9568796000 or changing the lane count of 1299946895 each disable the site, put the generic heads back, draw nothing and leave every other placement byte-identical. `tests/check-signs.sh` still passes, with 218 placements.
