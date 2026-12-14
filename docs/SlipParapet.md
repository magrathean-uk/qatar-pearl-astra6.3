# Gateway slip parapet

The low wall follows the left pavement of eastbound way `162348033`. Stations are metres along the mapped slip from its first node. Negative offsets run to the driver's left. The separate retaining wall on Pearl Boulevard `151542337` still protects the through lanes.

## Survey and fit

I compared the paired film and native views at Q_7956 and Q_7974 with the large Drive 23 stills at Q_7935, Q_7956, Q_7962, Q_7974, Q_7980, Q_7986 and Q_7995 and the corresponding available sunA views. Q_7974 shows the pale battered base, narrow pink-blond pavement, dark seams, white fins and two silver tubes. Q_7980 resolves the upper tube bending down into the coping. Q_7986 and Q_7995 show planting beyond the end.

The original longitudinal rail sat on the trench back, 8.41 to 9.91 m left of the slip centreline, between stations 65.57 and 138.47. In the native Q_7974 the next feature on the pavement was the bed at 165 m. The wall in the film already passes behind the first standard and continues past the third.

I used the metre ticks in the rectified `early.jpg` strip to estimate height, post pitch and panel joints. Its assumed plane at −3.55 m is a useful guide to the near runs. The sparse `leftSolve25.txt` includes poles, planting and roadside hardware. Its early medians near −6 m and the subsequent narrowing inform the approach. Individual percentiles do not fix a continuous wall line. The [drive registration](BoulevardDrive.md) has a 0.7 m median lateral residual.

| Part | Built dimensions |
| --- | --- |
| Extent | From the section at 30 m, beyond the gateway junction, to 164.60 m. Projecting the mitred first end back onto the nearest segment gives 30.42 m. |
| Walk | The original [pavers](BoulevardShoulder.md) keep their heights and outer edge at about −3.44 m. A matching warm stone strip seats the wall from that edge. The toe reaches −3.55 m near Q_7974. |
| Concrete | Toe rises to 0.215 m, then recedes 0.13 m to the knee at 0.445 m. The 0.26 m coping is at 0.975 m, about 0.83 m above the walk. The panel seams stop at the knee. |
| Rail | Two round tubes, 66 and 74 mm diameter, centred 0.164 and 0.338 m above the coping. The 53 angular painted supports are 2.587 to 2.596 m apart, measured between their feet. A 0.18 m radius bend returns the upper rail to the coping at the bed end. |
| Contact | Both vertical faces come from the indexed wall quads. Each exposed end has a concrete cap and its own contact. The sloping toe projects 13 cm beyond the vertical contact. The raised kerb remains below Motion's 25 cm step threshold. |

**The lamp bays are wider than the film suggests.** The [lamp checks](BoulevardLamps.md) require more than 2 m from each fixed pole axis to any road wall face. The toe eases out around 66.3, 116.4 and 162.1 m. The clear distance from kerb to toe measures 1.05 to 2.47 m after widening. All three footings keep their original pavers. The tail stops 0.37 m before the projecting end of the first [bed piece](BoulevardGarden.md). The old portal and the slip wall have no shared endpoint in the measured geometry. The gateway end closes on the walk without a transverse wall across the intervening ground.

## Integration

`SlipParapet.hpp` is private to Roads. It recognises both recorded traces, road tags, widths, the gateway trim and the through chain. The slip has the same back edge with either asphalt profile, so equivalent numeric widths and changes to the downstream canal deck do not relocate this wall. The carriageway cover is sampled across both surrounding pavement rows and the full wall footprint. A competing drive cancels the fit.

The ordinary left edge supplies the actual paver seam. The structure goes in the Roads detail chunks and fine work in the markings chunks. An optional predicate in `RoadsUnderpass.hpp` omits just the old longitudinal bars and posts on the registered south-facing open approach. Post spacing on the other approach, the cross rail, tunnel hardware, both through walls, all existing contacts, the traffic surface and the grade remain unchanged. No new public API, asset or runtime dependency.

## Linux checks

Run `bash tests/check-slipparapet.sh` from the project root. The control changes only the through road's speed tag to 60. This disables the local fit while retaining the widened slip, lamps, garden and merge. The test cuts the emitted triangles every 10 cm, checks the rendered edges against Motion contacts and drives the Land Cruiser into the wall and through the clear section beyond. It compares all prior barriers and the ordered exterior triangles, including the portal and other side. Only the local paver tint is ignored on existing paving. It also exercises altered maps and a new competing branch.

| Real map | Measurement |
| --- | --- |
| Cross-sections | 1,335 with both contact faces, continuous footing, batter and rails up to the terminal bend |
| Lamp axes and fixtures | Nearest axis 2.15 m from the face, 1.74 m clear after allowing for the fixture radius and projecting toe |
| Collision | 134 new faces including two end caps, seven driven impacts and one clear run past the end |
| G start | With barriers and fixtures enabled and moving traffic off, the autopilot reached station 175.04 in 1,538 ticks at 120 Hz, with zero hits and no off-road ticks. |
| Geometry | 4,230 local triangles replace 264 old rail triangles. Roads grows from 101,936,244 to 102,183,564 bytes, up 247,320 bytes. |

The existing Linux checks for roads, underpass, boulevard shoulder, boulevard garden, boulevard lamps, slip lawn and boulevard merge also passed. The underpass check sampled 1,340 sections on the two carriageways with zero gaps and counted 148 lamps and 140 studs.

The native visual comparison belongs to the integrated build. Recheck the lamp setbacks at Q_7935 and Q_7956, the wall and seam at Q_7974, and the returned rail at Q_7980.
