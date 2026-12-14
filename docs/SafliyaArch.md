# Al Safliya arrival arch

The terracotta arrival portal across Al Safliya Street at the Abraj approach, between the two groups of kiosks, with its pale Pearl crest and the blue direction sign just before it. Signs layer; code in `src/SafliyaArch.hpp`, checks in `tests/SafliyaArchTest.cpp` (`tests/check-safliyaarch.sh`, Linux).

## Sources
Drive03 frames Q_12736 and Q_12738..12744 (Q_12741 for the portal, Q_12738 for the sign), the 184-camera solve and triangulation `archA35` / `stationA35` under `builds/scripts`.

## Station frame
Way 618291767 (eastbound Al Safliya Street, one-way, `pearl:width` 6.6). Origin at node index 3 (-2144.57, -318.37); s runs east along the unit tangent (177, 45.04), heading 104.28 deg; d is positive to the driver's right. Both fittings hang off this way with the eastbound heading as yaw.

| item | s | d | world x, z |
|---|---|---|---|
| portal centre (`gate_safliya`) | -16.05 | 0 | -2160.12, -322.33 |
| direction sign (`safliya_sign`) | -25.10 | +6.25 | -2170.44, -318.50 |

## Model
- Piers: 1.2 m square on d = +/-5.95, clad in three courses of terracotta panels with hairline joints over a dark joint backing.
- Lintel: underside 5.80 m, body to 6.90 m, capped to 6.97 m; 13.1 m body, 13.2 m over the cap. Ten panels front and back, eight across the soffit.
- Thin ochre slats on a dark band under the front of the lintel, lowest point 5.62 m. Nothing over the lane between the piers is lower.
- Crest: pale badge 2.85 m wide, 6.21 m to the 7.08 m shoulder, shallow arc to 7.48 m, standing 12 cm proud of the front beam with a silver rim. Face is atlas panel `safliya_pearl` (172 x 76, top corners clear above 24 px for the shoulder curve).
- Feet: dark clipped hedges (Leaves, hedge UV rule) 1.8 x 2.0 m, set 15 cm outward of the pier, 0.80 m (left) and 0.90 m (right) above a 0.11 m kerb top.
- Sign: 2.38 x 1.76 m blue panel, bottom 2.39 m above the kerb, on three slender ochre posts; face is atlas panel `safliya_fork` (144 x 76). Without the panel it falls back to plain blue.
- Budget: arch 350 triangles, sign 36, 30.6 KB together (limit 43 KiB). All Signs templates 1.88 MiB.

## Guards
`registered()` fails closed unless way 618291767 is unique, open, five nodes with node 3, node 2 and the last node on the surveyed centimetres, tagged road / tertiary / oneway / Al Safliya Street / width 6.6, and joined to 615999327 of the same street. Each fitting is placed only if every pier and hedge corner (and each post) is off every carriageway and no earlier placement crowds it. The appends run after Fasht panel and before ParkTow and EastSpeed, so the first and last placements stay put.

## Contacts
One round contact per foot (radius 0.95 m, height 6.97 m, kind Gate through the `gate_` prefix) and one per sign post (0.12 m). Signs.cpp must test `safliyaarch::owns` before its generic `gate_` branch.

## Comparison with the filmed approach

The blue points on the right appeared to mark a second upstream kiosk. Their depth varies by only 20 cm across 40 samples, and the bottom of the group sits well above the pavement. Projection back into Q_12735 to Q_12738 places them on the bilingual board. The left group has points down to the base and around the corner. It is a kiosk.

The station follows the measured plane. The offset includes a correction for the lateral error in the reconstructed camera path. The face height and post height are estimates from the outline in the four frames. This version keeps the sign to the right of the moving cars. The shot comparison uses the real lens field of view with the roll removed.
