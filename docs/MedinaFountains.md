# Medina Centrale fountains

The camera looks across Alhambra Street to the island, then follows the round basin and long runnel towards the Souq. The road stays open between the island and the other two basins. The runnel meets the higher pool under its circular coping.

| Mapped fountain | Film 05 | Street view |
| --- | --- | --- |
| 10704110 | Q0326, Q0330, Q0334, Q0338 | A clipped box hedge surrounds white gravel, 14 cones, stone outlets and short uplights. Twelve garden jets rise towards a dark turned vase. Swans and floral outlets throw water beyond the scalloped rim. Water falls from the crown into the small dish, the lower bowl and the oval pool. |
| 771591925 | Q0009, Q0013, Q0323 | Four tapering faces under a flared dish. Water runs between projecting black fins, over 25 stepped courses and into blue tile. |
| 771591924 | Q0015, Q0312, Q0317 | Eight pairs of cut granite domes on circular drums, with bronze sockets, separate arcing streams and displaced patches of foam. The cobalt channel opens into the southern roundel. |

The aerial and mapped rings set the plan. Heights, stone profiles, outlet counts and the partly obscured backs are estimates from the film. Compare the earlier overhead view m3 and street views m11 to m16 from the Medina capture manifest. In particular, m13 and m14 face the island from opposite sides. In m15 each pair of jets should land in two distinct patches of foam.

## Placement

Terrain records the ring indices of closed, labelled fountains as it classifies inland water. Only the three IDs above with matching local bounds and area replace the generic geometry. Other rings retain the original terrain path, including 771591889 and 771591892. If the obelisk is missing the channel has its own north wall. The original rings and water queries in `TerrainField` remain unchanged. Its height is the drawn water level of each basin: 0.505, 0.408 and 0.30 m.

The local bearing is 0.166 radians. The island origin is (141.06, 69.14) in world x,z. Its water ellipse has radii 5.28 and 2.99 m at y 0.505 m. The upper point of the casting is at y 3.866 m. The round pool and runnel share (139.24, 87.36). The round pool has radius 2.05 m at y 0.408 m. The channel is 2.05 m across at y 0.30 m with its terminal circle centred 17.8 m down the axis.

## Surface and spray

All geometry is opaque. The existing `Water` path resets normals and applies coastal colour. These pools instead use `Paint` with disturbed, upward normals, a darker tile line and the renderer's existing glossy reflections. Gloss varies with the view. The jets use a constant downward acceleration of 9.81 m/s². Each axis starts on an outlet or lip and ends at a receiving surface. Breaks and independent drops follow the same flight clock as the continuous water.

The [live spray](MedinaSpray.md) uses private `Paint` UVs for the airborne water, wall highlights, foam and broken ripple rims. The old fixed pair (3296, −3296) is inactive. Pool beds, fittings and stone retain their original UVs. The vertex shader checks the material, both coordinates, the static instance flag, world y between 0.26 and 3.70 m and one of the following northern plan bounds.

* Within 5 m of the island origin.
* Within 1.12 m of the round pool origin.
* In the court's local frame with |x| below 1.5 m and z between 3 and 16 m.

The two southern gallery basins have separate bounds. All five groups use the same absolute scene time. The public interface, assets and instance counts are unchanged.

## Portable check

Run `bash tests/check-medinafountains.sh` on Linux. It builds Terrain, Roads and Map serially. It checks the real scene against the same map with only the three selectors disabled, compares all other water triangles and probes the bare, cropped and isolated cases. It recovers the stream ends and tangents from the indexed meshes, checks nozzle seating, flight, clearance, foam and landing, and exercises the renderer's visibility selection.

The principal meshes switch at 112 m with matched bounding centres. The domes simplify at 75 m. The last spray drops out by 95 m. Beyond 200 m only the three main meshes and a single repeated dome mesh remain, with the domes ending at 430 m and the three bodies at 650 m. The checks use mapped trunk and footway positions. The combined moving population and final Metal views belong to the app integration run.

On the supplied map, the focused Hostman run measured 23 meshes and 142 placements. All close details together use 87,652 placed triangles, falling to 2,382 in the distant band. Terrain rose from 54,565,308 to 56,096,328 mesh bytes, leaving 1,575,352 bytes under the 55 MiB limit. All 104 streams landed on a modelled surface. The other 8,633 indexed water triangles matched the generic build byte for byte.
