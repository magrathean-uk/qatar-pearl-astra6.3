# Pearl Boulevard west slip lamps

Six tall single-arm standards stand on the left of the eastbound slip 162348033, between the Porto Arabia welcome garden and the point where the slip merges with Pearl Boulevard 151542337. Before this change the slip had no lamps at all and the divider bed (docs/BoulevardGarden.md) was bare of them. Drive 23 (boulevardRoll22 lampFit22 Q_7932, Q_7956, Q_7974, Q_7992, Q_8016, Q_8040) and the lead's camera reconstruction lampProf22 fix them: one pale grey cast iron post about 11.3 to 11.6 m high every 45 to 50 m, its single arm bowing to the driver's right over the slip. The trunk road beyond keeps its own row of double swan-necks.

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

- Mesh: the dedicated slip standard, kit lamp slot 6 (`src/BoulevardStandard.hpp`, `makeLantern(6, lod)`), uniformly scaled by 1.26. The spike tip is 11.65 m, the arm crown 10.65 m, the lens centre 9.71 m and the pendant axis reaches 1.59 m. Yaw is the slip direction less 90 degrees, so the arm bows to the right of travel. Top, lens height and reach match the kit swan-neck the slip used before, so the surveyed stations, feet and heights are unchanged.
- Paved poles keep the whole 0.29 m plinth on the 1.6 m paver strip beside the slip (outer edge d -3.3), which is the kerbed edge the stills show. The fits of -3.1 and -3.2 would put the plinth over the strip's edge, so these poles sit at -2.95. The plinth meets the pavers at 0.138 to 0.143 m and is sunk 6 cm.
- Bed poles stand in the slip-side flower row, the plinth clear of the inner kerb (inner face -3.66). They stand on Terrain's divider surface (-0.10) under the mulch, so the base rises through the bed as in Q_8016. Pole 5 uses the far fit of Q_8016 (s 254.3) because 252.1 would put the pole 1.9 m from the bed's frangipani crown at s 252.
- Nothing is placed past s 300. The boulevards merge from s 306 and the bridge starts at x -884. No lamp stands on the bridge or anywhere else.

## The standard

The real slip posts (levelled Q_8022 at (433, 700), lampFit22 Q_7956, Q_7980, Q_8004, Q_8022, Q_8040) are pale pewter-grey painted cast iron, not the black boulevard swan-neck with banner brackets. Native bloomRun23 Q_8022 showed the black kit pole. The standard, in world metres at the 1.26 scale:

- Foot: a round plinth 0.52 m across and 0.48 m high with a rolled top, sunk 6 cm, then two low rolled collars.
- Base: an eight-flute tapered column, ridges with grooves at 0.86 of the radius and side-tilted normals, 0.62 to 1.64 m, in a slightly deeper pewter.
- Top collars: three stacked rolled collars stepping into the shaft at 1.6 to 1.9 m.
- Shaft: slender pale grey, 0.166 m across at the foot tapering to 0.09 m, a knob at 9.0 m, two clamp collars at 9.5 and 10.0 m, a spike collar and a spike to 11.65 m.
- Head: a vertical bar on the clamps carries one arched arm (crown 10.65 m) out to the pendant with an up-turned tip curl, a lower scroll ending in a curl under the arm and a small scroll hanging from it.
- Pendant: hanger rod, cap and flared dark grey skirt 0.6 m across, and a warm white lens bowl (Lamp, sRGB 1, 0.95, 0.84) 0.33 m tall. The night pass makes one emitter per post at the lens centre.
- Finish: Paint (the diffuse coated shader; the generic Metal shader multiplies albedo by 0.29 and reads near black). Tints sRGB 0.71 shaft and collars, 0.56 to 0.58 base, 0.60 to 0.63 arm and scrolls, 0.33 to 0.36 canopy. Instance tint stays 1. No banner brackets: nothing reaches local +x beyond the plinth.
- LOD: near 0 to 95 m, 540 vertices and 916 triangles (36,912 bytes), 8 to 10 sided indexed lathes and 4-sided pipes with smooth normals; far 88 to 560 m, 108 vertices and 153 triangles (7,020 bytes) with the same plinth, top, arm line, canopy and lens. Both LODs pass `Geo::validate` (unit normals, outward winding, no degenerate triangles).

## Integration

Landscape.cpp includes the header after BoulevardGarden.hpp and defines `PEARL_BOULEVARDLAMPS_PLACE` so the placement compiles there only. `boulevard_lamps::place` runs right after `boulevard_site::place`, after every other selection and the thinning. Each pole is a `KLamp` placement of the private kit slot `Kit::kSlipStandard` (6, after the Malaz slot 5; `kLampV` stays 5), so `emit()` gives it the swan-neck bands (0 to 95 m and 88 to 560 m). The night pass finds its lens and `landscapeSolids()` carries a 0.28 m stem to Motion. `buildKit` registers the two standard meshes after the rest of the kit on every map, so a map without the slip, or with the slip rejected, keeps the same mesh ids and bytes as the real map. No public interface changes; `makeLantern(6, lod)` returns the standard.

Registration checks the exact traces and tags of the slip (15 nodes, secondary_link, oneway, pearl:width 3.4, not a bridge) and the boulevard (27 nodes, secondary, oneway, pearl:width 6.8). A missing, duplicated, moved, cropped, reversed, closed or retagged way places no lamps. The slip's maxspeed is deliberately not read, so the garden's own control map (maxspeed 60) keeps the lamps and `tests/check-boulevardgarden.sh` still sees identical lamps on both sides.

## Checks

Run `bash tests/check-boulevardlamps.sh` on Linux. It builds Map, Terrain, Roads, Motion, Signs and the Landscape layer. Measured on 13 December 2026:

- Registration accepts the real map and the garden control. It rejects an empty map, a missing slip or boulevard, a duplicated slip or boulevard, a moved slip or boulevard node, a cropped, reversed, closed, bridged, two-way or retagged slip and a widened boulevard. The empty map places nothing.
- Builds repeat exactly. Against a control whose slip width is written `3.40` (parsed as 3.4 everywhere, rejected by both registrations) the only difference is 12 instances at the six feet, 6 stems and 6 lamps. Mesh count, every mesh id and mesh bytes match the control.
- Each pole uses the standard's LOD0 and LOD1 meshes. It stands within 2.5 m of the lead's station and 0.75 m of the lead's offset, 45 to 50 m from the next. The top is 11.65 m, the pendant 9.73 m and the reach 1.59 m to the right of travel. The pendant hangs over the slip's lane (poles 1 to 3) or its paver strip (poles 4 to 6).
- Paved feet sit on Roads' pavers within 12 mm all round the plinth. Bed feet sit on Terrain Land at -0.10 inside the bed kerbs and in front of the hedge, with no Roads surface under them.
- Below 4.5 m every part of a pole is at least 0.91 m from a lane edge. Every pole is at least 5.71 m from a Roads wall face (the trench parapets) and 3 m from the 80/60 sign position (s 211.9, d -5.4). No bark or foliage between 1 and 12 m up is within 1.37 m of a pole, and the stem gap to every other solid is at least 2.61 m.
- Each pendant has its own night emitter (6,559 to 6,565), and each stem is kept as a Motion lamp fixture.
- The layer has 64,547 instances (ceiling 65,000) and 36,695,820 bytes on 13 December 2026 (35 MiB is 36,700,160): the standard adds 43,932 bytes, leaving 4,340.

`bash tests/check-boulevardstandard.sh` (Linux) checks the standard itself: `makeLantern(6, lod)` is the standard, both LODs validate, both together stay under 48,272 bytes, only Paint and Lamp, no +x brackets, pale finish, eight ridges and eight grooves, two foot collars, three top collars, knob and two clamps, shaft taper and plinth inside the stem radius, arm crown and thickness, top and lens within 0.05 m of the kit swan-neck, and a night-pass compatible lens on both LODs. On the world it compares the garden control with the lamp control: every mesh id and byte matches, the six posts use the standard in both bands with unit tint, the other kit swan-necks are unchanged, lamps +6, emitters +6 each at its lens, and the real map stays inside the layer budget.

`tests/check-boulevardlamps.sh`, `tests/check-boulevardgarden.sh`, `tests/check-portogarden.sh` and `tests/check-landscape.sh` pass unchanged. `tests/check-clockgarden.sh` fails its "clock and eight near jets" check at HEAD as well. `tests/check-boulevardbloom.sh` fails one far-band share (boulevard 30 to 90 m, red-white Q_8040: 1.4 % against 2 %) because its classifier counts only Metal, Lamp and Bark as pole pixels, so the painted post dilutes the bed; with Paint added to that test's pole classes it passes with the HEAD numbers (1.8 % red, 1.5 % white).

The black swan-neck lamps of the kit and the gateway poles have their own check: `bash tests/check-swanlamps.sh` fails when any part of a template stands more than 3 cm away from the rest. The spike of the swan-neck stands on the pole top and its scroll grows out of the pole under the neck, with the vertex counts of the earlier detached parts, so the mesh ceiling above is not touched.

## Caveats

- The arm reaches 1.59 m. From the bed the pendant hangs over the paver strip rather than the lane; the stills suggest a slightly longer reach. A longer reach needs a non-uniform scale that would also thicken the pole.
- If only the garden is disabled (garden control), the bed poles stand on the bare divider at its surface height.
- The lead's native views should confirm the head direction and height against Q_7956 and Q_8016, and the Paint finish against levelled Q_8022.
- The mesh headroom left under 35 MiB is 4,340 bytes.
