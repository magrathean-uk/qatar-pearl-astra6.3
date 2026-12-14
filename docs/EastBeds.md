# Pearl Boulevard east median beds

The private Terrain pass in `EastBeds.hpp` follows the two measured lawns in [EastLawn](EastLawn.md). It adds 31 separate hedge volumes and 15 low verges. It leaves the palm and lamp placements, grass, gravel, paving, ironwork, TerrainField and collisions unchanged.

## Set-out

Stations are metres along 151530856 from 1644.28, 1028088163 from 2162.6 and 151530016 from 2259.4. A negative offset is on the driver's left. The pass runs after the lawn has verified the seven control ways, both opposing carriageways and the clear strip. It interpolates the actual four edges of each lawn section. The green verge runs only along the gravel bays, stopping short of the lamp spurs. The grass from the last inbound spur to the first outbound bay stays open.

The table in `runs` records the fitted start, end, height above the 170 mm lawn, maximum width, length of the tapered cut and planting type. A negative cut narrows the start and a positive cut narrows the end. A positive setback measures the turf left in front of a kerb-side bed. The other beds follow the far edge of the white gravel. The profile narrows beside the [date palms](EastDates.md) using their installed stations and offsets. The reconstructed crown offsets drift towards the driver and would put some plants in the path.

| Drive 23 view | Placement |
| --- | --- |
| Q_8734 | Low dark brush behind the gravel from the first date to just before the third |
| Q_8748, Q_8772 | Dry cut flanks, lime crowns, a gap between the two cuts and a deeper olive green |
| Q_8796 | Clear grass and stone before the low planting and pale end |
| Q_8820 | Pink flowering face between the green cut and the smaller red flush |
| Q_8832, Q_8856, Q_8904 | A clear spur, the last low bed, then open grass to the circle |
| Q_9036 | Open gravel after the dry end with the next crimson bed ahead |
| Q_9084, Q_9120 | Crimson giving way to pale sage, then green hedges and a clear interval before the final bay |

## Geometry

Each run has its own indexed sections, rounded shoulders, darker inset foot and closed ends. The base extends 24 mm into the lawn. The [clipped Leaves material](Hedge.md) supplies the world-space leaf relief and highlights. The near meshes share cutout hedge twigs and small folded bracts. Sprays compress across narrow sections and slide back inside angled ends. The exit gets detail on both faces. The west fence backs the inbound planting.

Ground cover detail ends at 39 m, ordinary sprigs at 60 m and flowering sprays at 78 m. The verge and hedge volumes persist to 128 m and 425 m respectively. These are additive details, so the plant underneath remains visible through the transition. The supplied atlas, hedge tile and shaders are unchanged.

## Portable check

Run `bash tests/check-eastbeds.sh` on Linux with the map, Terrain and Roads sources and their includes. The check uses the exported Scene on the shipped map. It also moves an interior node of 151530018 by ten centimetres and separately adds a crossing path at s 2074. Either change must suppress the planting.

Ownership comes from the builders, not from place or size. Hedge volumes carry the EastBeds base marker. Sprays and the [ParkPetals](ParkPetals.md) tiles on the EastWalk soil strips are matched vertex for vertex against templates rebuilt by `eastbeds::spray` and `parkpetals::tiles`. A leaf mesh in the window claimed by neither, or by both, fails. Every EastBeds instance of an owned mesh is checked, including the 23 spray instances whose origin lies outside the old window. ParkPetals keeps its own check in `check-parkpetals.sh`.

The two neighbouring beds are also checked together. A spray lifted 2 m must lose every root. A ParkPetals tile laid on a hedge must stay a ParkPetals tile, and a copy of it with one vertex moved 1 mm must fail as unowned.

The test checks mesh winding, leaf UVs, buried bases, each twig and bract root, and grass under all transformed vertices. It measures triangle clearance against the two road bands, the stone, paved links and near ironwork. Palm and lamp distances are from the installed axes. The eleven camera projections sample opaque bed triangles on a two-pixel grid in the left windscreen, with a 48 m depth limit. They check openings, flower concentrations and clear grass at the circle. The low verge and cutout sprigs are excluded from this projection.

| Measured on the supplied map | Result |
| --- | ---: |
| Detailed and distant asphalt or marking gap | 0.4960 m and 0.2497 m |
| Gravel or paving gap | 0.1257 m |
| Nearest palm and lamp axes | 0.7709 m and 1.4839 m |
| Fence gap | 0.2950 m |
| Embedded roots | 78,943 of 78,943 |
| Owned hedges, sprays and ParkPetals tiles | 46, 1,054 and 340 |
| Meshes and unique triangles | 81 and 49,118 |
| Geometry and instance count | 2,540,760 bytes and 1,100 |
| Total including instances | 2,606,760 bytes |
| Terrain geometry with ParkPetals | 56,978,580 of 57,671,680 bytes |

Heights, widths, cut angles and colour mixes are visual estimates from the drive. The projections use the fitted eye and vertex colours. They do not model other scene occlusion, branch transparency or Metal lighting. The matched native controls predate this planting. The final rendered comparison belongs to the integrated native build.
