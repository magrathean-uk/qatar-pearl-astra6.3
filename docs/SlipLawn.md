# Pearl Boulevard slip lawn

On the eastbound slip 162348033, turf meets the right kerb from station 40.51 m to 464.59 m. The gateway paving and the last 6.38 m panel before the bridge walk remain. The opposite pavement still supports the first three lamps.

## Drive 23

I compared the orthographic strip from 69 registered shots with Q_7956, Q_7995, Q_8022, Q_8058, Q_8094 and Q_8100 and their matching avenueBase24 views. The native view showed a pale strip all the way to the canal. In the footage the sunlit grass starts at the coping, with a little wear and a patch of works near Q_8058. Q_7932 confirms grass early on. Q_8112 and Q_8118 show the return to paving at the bridge. I chose the existing section rows closest to the changes. The footage does not resolve the joins to the centimetre.

The thin line further into the lawn is visible near Q_8094 and Q_8100. It curves around planting in some views and disappears behind works in others. I left the garden and its paths alone. A continuous paved walk there would be speculative.

## Geometry

`SlipLawn.hpp` is private to Roads. It uses the existing registered shoulder, the eastbound right normal and the existing garden check. Missing or changed garden geometry falls back to the normal shoulder. No public interface, map, collision, placement, lighting or shader changes are required.

- The stone face and coping keep the original vertices. At full width the asphalt edge is at d 2.50 m, the coping ends at 2.59 m and the grass starts at the same vertices, y 0.13375 m.
- The grass rolls through the former pavement back at d 3.44 m, 12 mm above a straight grade, to Terrain's garden at y −0.055 m. The mapped lawn boundary moves in and out. I used a join at d 4.20 m, moving out smoothly to 4.70 m on the final bend where the boundary reaches 4.44 m. This avoids the warning sign at s 316.4 m, d 4.38 m and the flower beds. The grade follows the two existing elevations. The footage supplies the edge treatment and colour direction.
- The two end sections share their paving vertices. A triangular return closes each exposed end. The new triangles replace the former paving top and its retaining face. The shared all-distance ground mesh carries both kerb and grass across the asphalt detail change.
- The Grass material uses Terrain's world X and Z divided by two. The tint follows samples of Terrain's garden triangles at the join, warming towards the coping. The upward normals follow the fall and ease back to vertical at the lawn. These triangles use the standard grass response to sun, ground light and vehicle beams.

## Portable checks

Run `bash tests/check-sliplawn.sh` on Linux. Removing just garden 1036003536 from an in-memory map supplies the original paved control. The test compares all other triangle data in world coordinates, including both kerbs, and all barrier records. It checks both masks, both ends, triangle edge pairs, winding, texture coordinates, the grass grade and the contact with the actual Terrain mesh.

| Roads on the supplied map | Paved control | With lawn |
| --- | ---: | ---: |
| Static bytes | 101,938,860 | 101,936,244 |
| Triangles | 1,553,869 | 1,553,871 |
| Vertices | 1,735,259 | 1,735,204 |
| Meshes | 1,815 | 1,821 |
| Instances | 1,935 | 1,941 |
| Barriers | 10,593 | 10,593 |

The six extra chunks keep the edge at all distances. The two extra triangles close the ends. There are 71 shared coping edges and 71 lawn edges. All 4,615 garden probes meet Terrain with a maximum per-channel tint difference of 0.00982 before lighting. The 2,210 sections include 12,720 probes on turf with no road paving beneath. Terrain uses the Pavers material on the island base at y −0.105 m. The test checks that exact datum separately and rules out additional paving above it. The separate shoulder check keeps all 2,254 original sections and the left pavement and placement checks. Native comparison of the lit finish remains with the lead.
