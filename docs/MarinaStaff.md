# Marina Quartier attendant

On Street 201 the driver passes the amber board, then the green and red paddles beside the white shade. The three weighted stands are separate from the permanent boom discs and gatehouse notices. The attendant uses the concrete pad already in `marina_quartier`. The site adds no traffic controls, collision proxies, extra guests or map edits.

## What the driver sees

| Front | Registered XZ (m) | Placed centre XYZ (m) | Yaw (rad) |
| --- | --- | --- | --- |
| Green circle, سر / GO | −288.24, −949.17 | −288.530, 0.962, −949.350 | 0.160 |
| Red octagon, قف / STOP | −288.18, −948.41 | −288.390, 0.946, −948.545 | 0.960 |
| Amber square, عند الإشارة / الحمراء قف / ON RED / STOP HERE | −295.30, −939.84 | −295.300, 1.130, −939.840 | 0.745 |

The measured red stand straddled a 50 mm rise at the garden edge. I moved it 250 mm onto the pavers and staggered the green stand by 341 mm from its estimate so the paddles read separately on approach. The amber board retains its surveyed XZ. The pavers are at −0.105 m, the adjacent grass at −0.055 m. All three posts have diagonal braces, a steel foot and a tied sack. The faces have closed backs, clamp rails and hardware.

The two paddles use white type with Arabic above English. The amber face has a narrow red border and four centred dark lines. The strokes, joins, dots and counters are original mesh outlines in `MarinaStaff.hpp`. The printed surfaces use the matte Cloth material with fixed UVs. There is no font, texture or atlas dependency.

## Under the shade

The reference boot midpoint was (−285.02, −948.91) in XZ. The fitted stance is about (−285.10, 0.070, −949.61), 237 mm along the gatehouse wall and 469 mm out from the mast. This keeps both staggered soles on the existing slab and outside the square socket. The near figure wears a blue polo with contrast cuffs and collar, tan flap-pocket trousers and high dark boots with red soles. The adult head, hand and cloth builders are shared with the walkers.

The private StreetLife site builds only with the registered gate, house, approach, gate road and garden edge. It uses the existing dynamic instance list for the idle. The pelvis shifts over the supporting leg, the arms follow the shoulders and the head lifts slightly to look along the approach. Two-link knees keep both boots fixed. The pose is evaluated from absolute time at both detail levels. Detail switches at 43 m, the figure drops out at 112 m and the boards at 154 m.

## Evidence and checks

Q_0942, 0947, 0950, 0954, 0956 and 0959 and the signs201 close-ups show the temporary signs, sacks, uniform and stance. W_2074, 2077, 2081 and 2087 and wGate19 distinguish the permanent fittings. The worksite19, qshade19 and gateMap19 notes supply the registration and road context. No footage or crops are included.

Run `bash tests/check-marinastaff.sh` on Linux. The focused check uses the full map and actual Terrain, Roads, Landscape, StreetLife and Signs geometry. It validates transformed triangles, contacts, clearances, face normals and projected text, then repeats the StreetLife build without the gate anchor. The comparison covers unrelated static placements and dynamic output at the gate and on Street 110.

For a CPU inspection in a disposable stage, set `MARINASTAFF_PPM=1`. The test then writes `staff.ppm` with front views, the approach and the posed figure, plus `mounts.ppm` with the reverse views. These use the actual indexed geometry and simple lighting. The lead handles in-car Metal capture.

| Focused Linux result | Measurement |
| --- | --- |
| Sole clearance to pad edge / socket | 38 mm / 39 mm |
| Minimum sampled head clearance | 328 mm |
| Minimum clearance to carriageway / mapped footway | 1.023 m / 1.525 m |
| Board triangles / static placements | 3,225 / 3 |
| Posed triangles near / far | 4,006 / 1,249 in 12 instances |
| Site meshes / unique triangles / bytes | 18 / 6,886 / 399,288 |
| StreetLife with site / control | 27,942,624 / 27,543,336 bytes |
