# Pearl Boulevard west slip lamps

Six tall single swan-neck lamps stand on the left of the eastbound slip 162348033, between the Porto Arabia welcome garden and the point where the slip merges with Pearl Boulevard 151542337. Before this change the slip had no lamps at all and the divider bed (docs/BoulevardGarden.md) was bare of them. Drive 23 (boulevardRoll22 lampFit22 Q_7932, Q_7956, Q_7974, Q_7992, Q_8016, Q_8040) and the lead's camera reconstruction lampProf22 fix them: one plain iron pole about 11.3 to 11.6 m high every 45 to 50 m, its single neck bowing to the driver's right over the slip. The trunk road beyond keeps its own row of double swan-necks.

## What is built

Positions are slip stations s and offsets d from the slip centreline, negative to the left of travel, in the frame of `src/BoulevardGarden.hpp`. `src/BoulevardLamps.hpp` holds the table and the registration.

| Pole | s | d | Foot | Lead's fit (s, d) |
| --- | --- | --- | --- | --- |
| 1 | 66.3 | -2.90 | Roads paver strip, y 0.14 | 66.3, -2.9 (Q_7932) |
| 2 | 116.4 | -2.95 | Roads paver strip, y 0.14 | 116.4, -3.2 (Q_7947, Q_7956) |
| 3 | 162.1 | -2.95 | Roads paver strip, y 0.14 | 162.1, -3.1 (Q_7974) |
| 4 | 206.4 | -3.98 | Divider bed, y -0.10 | 206.4, -3.3 (Q_7992) |
| 5 | 254.3 | -3.98 | Divider bed, y -0.10 | 252.1, -3.55 (Q_8016: 251.1 to 254.3) |
| 6 | 298.8 | -3.98 | Divider bed, y -0.10 | 298.8, -3.5 (Q_8040) |

- Mesh: the shared kit lamp 3 (tall single swan-neck, arm and pendant to local -x), uniformly scaled by 1.26. The top is 11.65 m with the finial and 11.43 m at the neck crown, the pendant hangs at 9.73 m and the neck reaches 1.59 m. Yaw is the slip direction less 90 degrees, so the neck bows to the right of travel.
- Paved poles keep the whole 0.29 m plinth on the 1.6 m paver strip beside the slip (outer edge d -3.3), which is the kerbed edge the stills show. The fits of -3.1 and -3.2 would put the plinth over the strip's edge, so these poles sit at -2.95. The plinth meets the pavers at 0.138 to 0.143 m and is sunk 6 cm.
- Bed poles stand in the slip-side flower row, the plinth clear of the inner kerb (inner face -3.66). They stand on Terrain's divider surface (-0.10) under the mulch, so the base rises through the bed as in Q_8016. Pole 5 uses the far fit of Q_8016 (s 254.3) because 252.1 would put the pole 1.9 m from the bed's frangipani crown at s 252.
- Nothing is placed past s 300. The boulevards merge from s 306 and the bridge starts at x -884. No lamp stands on the bridge or anywhere else.

## Integration

Landscape.cpp includes the header after BoulevardGarden.hpp and defines `PEARL_BOULEVARDLAMPS_PLACE` so the placement compiles there only. `boulevard_lamps::place` runs right after `boulevard_site::place`, after every other selection and the thinning. Each pole is an ordinary `KLamp` placement, so `emit()` gives it the usual swan-neck bands (0 to 95 m and 88 to 560 m). The night pass finds its pendant and `landscapeSolids()` carries a 0.28 m stem to Motion. No mesh, template or public interface is added.

Registration checks the exact traces and tags of the slip (15 nodes, secondary_link, oneway, pearl:width 3.4, not a bridge) and the boulevard (27 nodes, secondary, oneway, pearl:width 6.8). A missing, duplicated, moved, cropped, reversed, closed or retagged way places no lamps. The slip's maxspeed is deliberately not read, so the garden's own control map (maxspeed 60) keeps the lamps and `tests/check-boulevardgarden.sh` still sees identical lamps on both sides.

## Checks

Run `bash tests/check-boulevardlamps.sh` on Linux. It builds Map, Terrain, Roads, Motion, Signs and the Landscape layer. Measured on 13 December 2026:

- Registration accepts the real map and the garden control. It rejects an empty map, a missing slip or boulevard, a duplicated slip or boulevard, a moved slip or boulevard node, a cropped, reversed, closed, bridged, two-way or retagged slip and a widened boulevard. The empty map places nothing.
- Builds repeat exactly. Against a control whose slip width is written `3.40` (parsed as 3.4 everywhere, rejected by both registrations) the only difference is 12 instances at the six feet, 6 stems and 6 lamps. Mesh count and mesh bytes are unchanged.
- Each pole uses the shared kit LOD0 and LOD1 meshes. It stands within 2.5 m of the lead's station and 0.75 m of the lead's offset, 45 to 50 m from the next. The top is 11.65 m, the pendant 9.73 m and the reach 1.59 m to the right of travel. The pendant hangs over the slip's lane (poles 1 to 3) or its paver strip (poles 4 to 6).
- Paved feet sit on Roads' pavers within 12 mm all round the plinth. Bed feet sit on Terrain Land at -0.10 inside the bed kerbs and in front of the hedge, with no Roads surface under them.
- Below 4.5 m every part of a pole is at least 0.91 m from a lane edge. Every pole is at least 5.71 m from a Roads wall face (the trench parapets) and 3 m from the 80/60 sign position (s 211.9, d -5.4). No bark or foliage between 1 and 12 m up is within 1.37 m of a pole, and the stem gap to every other solid is at least 2.61 m.
- Each pendant has its own night emitter (6,559 to 6,565), and each stem is kept as a Motion lamp fixture.
- The layer has 64,919 instances (ceiling 65,000) and 36,651,888 bytes, both unchanged except for the 12 instances. That leaves 81 instances and 48,272 bytes of headroom.

`tests/check-boulevardgarden.sh`, `tests/check-landscape.sh`, `tests/check-landscapepack.sh` and `tests/check-fixtures.sh 5` pass unchanged.

## Caveats

- The kit pole carries the boulevard banner brackets at 4.6 and 6.9 m, which the real slip poles lack. The brief allowed no new mesh.
- The neck reaches 1.59 m. From the bed the pendant hangs over the paver strip rather than the lane; the stills suggest a slightly longer reach. A longer reach needs a non-uniform scale that would also thicken the pole.
- If only the garden is disabled (garden control), the bed poles stand on the bare divider at its surface height.
- The lead's native views should confirm the head direction and height against Q_7956 and Q_8016.
