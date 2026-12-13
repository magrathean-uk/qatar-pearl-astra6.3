# Marina Quartier on Street 201

The second Qanat survey shows two small قف / STOP plates fixed to the booms. W_2081 gives the spelling **مارينا كارتييه** above **MARINA QUARTIER**. W_2074 and W_2077 show the raised feet of the green posts, the scalloped cloth and the low border beside the lawn. W_2082 shows the silver cabinet caps, mirrored reflective strips and arched service doors. Q_4154, Q_4158 and Q_4162 are the approach checks.

## Fit to the map

The only closed placement is `gate_closed_62` on node 9476461845. Its midpoint is XZ (−280.66, −967.92) and yaw is +0.694445 radians. The cabinet centres use the mapped 6.20 m carriageway plus 0.95 m per side. That gives 8.10 m between centres on the paved verges. The 10.09 m survey spacing would leave too little room beside the house. The two 98 mm booms leave a 122 mm gap between the caps. The centre of each 324 mm octagon is level with the boom.

The `marina_quartier` placement keeps the old post's collision origin and class. The artwork and fittings use the first wall of 772666904. In `src/MarinaGate.hpp`, `atWall()` maps local metres to the world. The origin is the midpoint of the oculus wall, +x runs right across the facade and +z faces the lawn. This separates the survey adjustment from the road and Motion. The other lift gates retain their raised templates. Neither house moves. The two existing near facade kits carry the buff arches and rolled cornice under the salmon tile hips.

| Feature | World XYZ in metres |
| --- | --- |
| Left motor pavement | (−283.772, 0.135, −970.512) |
| Right motor pavement | (−277.548, 0.135, −965.328) |
| Left STOP face | (−282.235, 1.105, −969.161) |
| Right STOP face | (−279.154, 1.105, −966.596) |
| Bilingual plate | (−280.945, 1.610, −957.547) |
| Outdoor fan | (−278.960, 0.660, −959.170) |
| Warning plaque | (−277.836, 1.980, −958.895) |
| Mast base on concrete | (−284.938, 0.070, −950.113) |

The front wall fixes the condenser and cable run. The two green posts stay outside the pavement. The shade has eight tensioned panels and eight ribs. Its mast sits further into the lawn than the survey estimate so the outer tips clear the two-metre footpath 772666895. The rib junction is at 2.20 m and the fabric tips at 2.01 m. The warning graphics reproduce the visible symbols and 991. Fine print is represented by short rules.

## Animated staff handover

No person or chair is baked into the static layer. The original boots estimate falls inside 772666904. These alternatives use the street-facing side beside the arched door. Ground heights come from the emitted paving. Use one pose at a time.

| Pose | World XYZ in metres | Yaw in radians |
| --- | --- | --- |
| Seated, ground below chair centre | (−277.133, 0.150, −964.190) | −0.78702 |
| Seated, centre between boots | (−277.537, 0.142, −964.592) | −0.78702 |
| Standing, looking down the approach | (−278.772, 0.143, −962.971) | −2.42802 |

The seated yaw is −π/2 relative to the oculus wall and −1.48146 relative to the gate. The chair and boots use local gate XZ (5.097, 0.609) and (4.530, 0.559). Both face across the carriageway. Boot heights refer to the soles.

## Checks and artwork

Run `bash tests/check-marinagate.sh` and `bash tests/check-signs.sh` on Linux. The focused test measures both pads, the fitted meshes, contact locations, sign faces, staff ground heights and clearances on the real map. The gatehouse check builds just the two houses.

The four new panels occupy the unused last road row in the 4096² sheet. Regenerate with `bash tools/signs/build-atlas.sh` on macOS. CoreText shapes each language separately. The fan grille and reflectors are drawn in the same offline pass. All earlier panel coordinates are retained.

The focused Linux run measured 404 triangles and 41,520 bytes for the gate, plus 1,348 triangles and 105,696 bytes for the entire forecourt. Both mapped houses together use 27 instances and 11,508 near triangles. The nearest gate vertex is 8.679 m from the slip centreline. The forecourt clears the edge of the footpath by 0.146 m and the Street 201 pavement by 0.091 m.
