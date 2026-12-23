# District vertex packing

`src/DistrictPack.hpp` provides `pearl::districts::packMeshes(Scene&, size_t firstMesh)` and the per-mesh `weld(Mesh&, table, remap)`. At the end of `districts::populate` it welds byte-identical vertices inside each mesh the generation added. Nothing changes on screen: every index position still selects the same 48 bytes.

## Integration

Three lines in `src/Districts.cpp`, each tagged `// DistrictPack hook`: the include, `const size_t packFrom=scene.meshes.size();` as the first statement of `populate`, and `packMeshes(scene,packFrom);` as its last. `buildDistricts` then runs `reuseMeshes` on the packed meshes as before.

## Rules

- A vertex is dropped only if an index uses it and an earlier vertex in the same mesh has the identical 48 bytes; its indices then point at the first occurrence. Signed zeros, NaN payloads, one-ulp differences, UV, normal, colour and material seams stay distinct. No geometry is simplified and no threshold is involved.
- Every vertex no index uses stays, duplicates included, in its original relative order, so bounds points and unused LOD anchors survive and every per-mesh extremum is unchanged. A used copy of an unused earlier vertex is welded onto it.
- Kept vertices keep first-seen order. Index count, order and winding do not change. Mesh IDs, mesh order, objects, barriers and meshes before `firstMesh` are untouched.
- Meshes with Water or Lamp vertices, with no indices or with an out-of-range index are left alone. A `firstMesh` at or past the end does nothing. A second pass is a no-op.
- No static or global state; the scratch tables are locals of `packMeshes`. The pass is deterministic, so DistrictReuse still sees identical meshes as identical.

## Interactions

- DistrictReuse: merges the same 191 meshes on the city as without packing; every placement keeps its expanded geometry.
- Shop banks: `shopLayout` reads triangle corners, which are byte-identical.
- Recess light: `Recess::lookup` keys on vertex count and content. A `recess.pao` baked before this change misses on the 355 welded district meshes (they fall back to neutral 255) until it is baked again from the current scene. `tests/native-recessfile.sh` counts such meshes for the shipped file.

## Measurements (Linux, Hostman, -O1, 13 December 2026, base 76399d2)

| | Before | After |
| --- | ---: | ---: |
| populate mesh bytes | 115,212,396 | 113,867,724 |
| Districts after reuse | 109,949,148 | 108,638,076 |
| Meshes welded | | 355 of 2,672 |
| Vertices removed | | 28,014 |

1,311,072 bytes freed after reuse (1,344,672 before reuse). The pass takes about 63 to 68 ms against about 330 to 380 ms for `populate`.

## Check

`bash tests/check-districtpack.sh` (Linux). Synthetic cases cover welding and first-seen order, signed zero, NaN payloads, one-ulp, UV, colour and material seams, unused duplicates and anchors, empty and single meshes, no indices, out-of-range indices, Water and Lamp meshes, a nonempty prefix, start at and past the end, an empty scene and a second pass. When the hook is present the script also builds `populate` without it, dumps that city and checks the hooked city against it: per-index bit equality, an independent ordered-map oracle, unreferenced vertices, extrema, objects and barriers, the pass on the reference reproducing the hooked scene exactly, a second pass, a nonempty prefix, DistrictReuse placements, `buildDistricts`, the 1 MB floor, the 110,000,000-byte ceiling and timings.
