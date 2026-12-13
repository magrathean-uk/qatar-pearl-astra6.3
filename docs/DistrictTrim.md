# Buried window and balcony faces

The private elevation builder omits whole quads at known joints. It keeps the original order and all four corners of every retained face. It needs no scene scan or extra buffer. The bay cache, distance bands and two unindexed bounds anchors stay as before.

## Where the joins close

All dimensions below are local millimetres. Containment holds under the same invertible instance transform, including a change of width independent of depth. The enclosing materials are opaque and two-sided.

* Only upper street windows with continuous plaster opt in. The stone returns extend to −8 behind the wall at zero. The omitted metal returns start at +24 or deeper into the frame. Each outer stile edge is 3.5 beyond the opening, inside the jamb that starts 5.5 inside the opening. The jamb extends 50 below and 70 above it, compared with 10 and 18 for the stile.
* The sill spans −129 to +14 relative to the foot and the lintel spans −18 to +117 relative to the head. Both enclose the stile ends and the central mullion ends across their full width and depth. The transom ends sit 8.5 inside the stiles, between depths 47 and 94. The metal plate at 26 closes their backs and the stile fronts are at 102. Ten quads per near window disappear. Ground and tower windows keep all returns.
* A 27 × 27 upright has a half-diagonal under 20. Its ends at heights 80 and 850 lie inside the lower rail (71.36 to 112.64, half-width 24) and handrail (834.72 to 869.28, half-width 28.8). Short runs with at most 20 per division and sloping runs retain their caps.
* Corner posts span −14 to 866. The 62 × 62 iron post encloses the lower and intermediate rail ends, 48 and 24 wide respectively. The 197 × 197 stone post encloses the lower rail ends, 155 wide. Both handrails rise above 866, so their caps stay. Each cheek keeps its free end. The post, lower beam and upright form a closed union even when a beam contains an upright end and itself ends inside a post.

`railBeam` uses the six independent quads from `Geo::beam`. Slots 2 and 3 are the two end caps. Moving the following quads over a buried cap preserves their vertex bytes and winding because each quad uses the same local index pattern. Only the current beam's tail moves.

## Linux regression

`bash tests/check-districttrim.sh` compares the expanded vertex bytes and bounds against full-return windows and capped beams. It checks strict containment of every omitted corner in representative assemblies, both cheek orientations, short and diagonal runs, exposed caps and six-storey bay savings. The existing Districts and reuse checks cover the map and camera budgets.

On the shipped map at `4f19dfe`, a separate stock comparison found 10,300 removed quads across 84 meshes. All surviving indexed triangles matched in order, byte for byte. All 10,178 affected window placements had continuous backing across the stonework. The largest measured wall-plane offset was 0.258 mm. Reuse still removed 181 duplicate meshes.

| Districts | Stock | Trimmed |
| --- | ---: | ---: |
| Vertex and index bytes | 108,647,748 | 106,422,948 |
| Packed vertex, index and attribute bytes | 59,836,776 | 58,721,576 |
| Catalogue triangles | 1,115,039 | 1,094,439 |
| Meshes | 2,217 | 2,217 |
| Instances | 137,164 | 137,164 |
| LOD joins | 90,981 | 90,981 |
| Peak triangles across 80 views | 699,620 | 692,852 |
| Peak batches | 803 | 803 |
| Street 201 peak triangles | 628,875 | 621,895 |
| Gate and Corso peak triangles | 632,572 | 628,576 |

Packed sizes use `GeometryPack.hpp` on Districts alone. The median time for `buildDistricts` across 15 fresh processes per version on Hostman was 240.1 ms before and 233.6 ms after. The runs alternated order and excluded map loading. Timing varies with host load.

Include the new meshes in the next optional [recess light bake](Recess.md) because the cache key includes mesh indexing. The stock checkout has no baked recess file.
