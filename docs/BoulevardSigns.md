# Eastbound Pearl Boulevard signs

Drive 23 shows a divided speed disc beside the slip at Q_7992 to Q_8004 and two merge warnings at Q_8040 to Q_8055. Q_8004 shows a car beside 80 above a horizontal rule, with a box lorry beside 60 below. At Q_8052 the heavy stroke climbs diagonally on the divider sign and vertically on the lawn sign. The thinner branches enter from below and from the right respectively.

## Placement

Stations are metres along way `162348033` from its first node. Positive offsets are to the driver's right. Each post faces approaching traffic. Heights come from the built surfaces, independent of the camera solve.

| Template | Station | Offset | Base height | Support |
| --- | ---: | ---: | ---: | --- |
| `boulevard_80_60` | 211.900 | −5.40 | 0.140 | Mulch between the flower rows and the clipped cone |
| `boulevard_merge_left` | 316.400 | −4.38 | −0.105 | Paved divider behind the nose kerb |
| `boulevard_merge_right` | 316.400 | +4.38 | −0.055 | Lawn opposite the nose |

The survey puts the warnings near station 318.1 at offsets −4.38 and +4.07. The [garden](BoulevardGarden.md) ends at 306.90, but the paved divider continues to 317.42 at the left post's offset. The joined road covers the surveyed left position with asphalt. Moving both warnings 1.70 m back puts the pair 1.02 m before the taper, clear of its 0.24 m kerb. The lawn post moves 0.31 m outward to match the divider post. The speed disc stays at its measured position, 5.4 m along the slip beyond the surveyed lamp at 206.5.

## Geometry and contacts

The 0.90 m disc and the rounded triangles, about 0.84 m wide and 0.74 m high, are proportioned from the stills. Each has a dark turned standard with a flared foot, a finial and two mounting straps. The 22 mm metal plate uses the same backing and flush lettering technique as the park countdown. Each symbol, window, hub and digit opening occupies its own part of a single plane. All front triangles use plain `Sign` UVs. The atlas is unchanged.

`planSigns` checks the garden, the seven approach, bridge, landing and exit ways and all three seats. A missing match or blocked seat suppresses the group. `makeTemplate` builds the faces and `obstacles` gives each standard one 0.17 m radius contact up to the finial. The existing `worldFixtures` adapter carries these to Motion. No map or public interface changes are required.

## Linux check

Run `bash tests/check-boulevardsigns.sh` on Linux. The check compares all other placements, instance transforms, meshes and contacts with a control map. It probes the built terrain, planting and roads under each foot, reads the transformed faces from the driver's seat, and checks lane passes and deliberate contact with each post. With the joined road present it also checks the old left seat against the actual taper surface.

With the joined road, all 75 support probes matched within 1 mm. The closest sign vertex was 2.26 m from a lane edge. Motion kept all three contacts. The collision checks used the full world fixture set.

The three templates add 2,308 triangles and 153,600 bytes. The disc has 1,320 triangles and each warning has 494. On the supplied map Signs uses 44 templates, 214 instances and 1,328,544 bytes, leaving 768,608 bytes to the 2 MiB limit. The atlas count stays at 543 triangles.
