# Teatro Palazzo 4 parking attendant

One original adult attendant stands on the shared pier between the resident and public garage mouths of [Teatro Palazzo 4](TeatroFrontage.md), as in survey drive 22 (Q_8488, Q_8494, Q_8498, Q_8502, Q_8507). No face is copied.

## Placement

`src/TeatroAttendant.hpp` registers only when `teatrofront::fit` accepts the Teatro footprint, Corso Venezia 256498987 and footway 1035349233. Otherwise nothing is built and the StreetLife roster is unchanged.

| Item | Value |
| --- | --- |
| Pier centre | z -628.10, half width 0.26 m |
| Wall face at the pier | x -644.332 (refitted wall `x = -644.55 + (z + 634.45) * 1.43 / 41.71`) |
| Stance | (-643.750, 0.1397, -628.100), 0.58 m in front of the pier, 2.68 m west of the carriageway edge |
| Ground | adopted apron grade: road edge level rising evenly to the 0.17 m thresholds over 3.264 m (5.2 %) |
| Facing | body yaw 0.40 (north-north-east, up the arriving lane), head 0.21 to 0.82 by day |

Both shoes are planted at fixed points on the graded apron and tilted into its plane. The figure stays 0.32 m clear of the pier face, 0.05 m inside the resident mouth edge (z -628.36), 0.10 m inside the public mouth edge (z -627.84) and 2.43 m west of the carriageway. At build time the standing volume (0.68 x 0.6 m, from 0.06 m above the apron to 1.95 m) is tested against every static triangle already in the scene; any hit removes the attendant.

## Figure

The generic WalkingClothes and PersonHead templates are reused unchanged: a white short-sleeved collared shirt (`oi` 1 shirt torso with collar and placket), bare forearms, black pressed trousers and black leather shoes. Added here: two dark shoulder boards, a black belt with a steel plate buckle, a left breast pocket with flap and three placket buttons. Detailed (q 0) under 43 m, coarse (q 1) to 112 m, nothing beyond. 14 meshes, 3406 unique triangles, 167,640 bytes. Twelve dynamic parts per frame: 4000 placed triangles near, 1285 far.

## Animation

Absolute time keeps the pose continuous across bands. By day a 15 s weight shift (hip sway up to 41 mm), breathing at about 0.2 Hz, and occasional restrained glances up the lane and across the mouths. At night the sway and glances halve and come less often. The shoes never move.

## Checks

`tests/check-teatroattendant.sh` (Linux): registration against each of the three ways and a moved footprint corner; stance numbers; mesh validity and materials; every placed vertex on or above the apron and clear of the through lanes; sole contact; joint continuity; planted shoes; pier and mouth clearance; no intersection with district or landscape triangles; unobstructed sight of head and chest from three driver eyes in the arriving lane; pedestrians (closest 9.9 m) and props clear; identical static placements and dynamic lists elsewhere when the Teatro anchor is removed. `TEATROATTENDANT_PPM=1` writes front, side, back, driver and pier proof views.

Both shoes sit on the [graded apron](TeatroApron.md) inside the white pier outline. The test samples the actual asphalt triangles beneath the contact vertices at both viewing distances. It also rebuilds the road mask without the garage and checks that the figure clears the through lanes.
