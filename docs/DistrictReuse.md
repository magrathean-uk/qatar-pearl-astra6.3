# District mesh reuse

`src/DistrictReuse.hpp` provides `pearl::districts::reuseMeshes(Scene&, size_t firstMesh, size_t firstObject)`. It removes whole meshes that a single district generation emitted more than once, byte for byte, and points that generation's objects at the first copy. Nothing changes on screen: every placement keeps the same transform, distance band, tint and geometry bytes.

## Integration

Two lines in `src/Districts.cpp`:

```cpp
#include "DistrictReuse.hpp"
```

```cpp
void buildDistricts(Scene& scene,const MapData& map) { const size_t firstMesh=scene.meshes.size(),firstObject=scene.objects.size(); districts::populate(scene,map); districts::reuseMeshes(scene,firstMesh,firstObject); }
```

The offsets must be taken before `populate`. Call the pass once per generation. A second call over the same range is a no-op.

## Rules

- Two meshes match only if their vertex and index vectors have the same lengths and the same bytes. Unused vertices (including the two bounds points that fix a variant set's distance centre), colours, materials, UVs, normals, winding, vertex order and signed zeros all count. Nothing is welded, pruned or reordered inside a mesh.
- A narrow key (counts, first, middle and last vertex, four sample indices) groups candidates. `memcmp` decides. No full-content hash is computed.
- Kept meshes stay in first-seen order and are moved, not copied. Objects at or after `firstObject` that refer into the range are remapped once. Every other Instance field, objects before `firstObject`, meshes before `firstMesh` and the barriers are untouched. The range is never merged with earlier meshes, even identical ones.
- If any object before `firstObject` refers into the range, the pass does nothing and returns `skipped`, because compaction would move its mesh.
- The function has no static or global state. The returned `ReuseStats` (scanned, merged, bytes, remapped, skipped) may be ignored.

## Interactions

- Recess light: `Recess::lookup` matches by mesh content, so a merged mesh finds the same baked bytes as each of its former copies.
- Shop banks: `shopLayout` is derived from mesh content, so it is identical for merged copies.
- LOD: each LOD band is a separate Instance. Identical near and middle variants now share one mesh; bands, bounds and distance centres are unchanged, and the Districts LOD join check passes.
- Instancing: more placements share a mesh, so `Visibility::sortByMesh` forms fewer batches. Triangle counts per view are identical.

## Measurements (Linux, Hostman, -O1, 13 December 2026, branch base 254dda3)

| | Before | After |
| --- | ---: | ---: |
| District meshes | 2,147 | 2,000 |
| Mesh bytes | 109,606,452 | 104,941,284 |
| Peak batches, 80 views | 800 | 753 |
| Peak triangles, 80 views | 694,188 | 694,188 |

147 exact copies, 4,665,168 bytes, 61,836 objects remapped. The pass takes about 5 to 7 ms against about 220 ms for `populate`.

## Check

`bash tests/check-districtreuse.sh` (Linux). It covers near duplicates (signed zero, one-ulp colour and normal, material, UV, winding, rotated triangle start, reordered vertices, bounds point, extra unused vertex, repeated triangle), first-seen order, LOD chains, repeated and successive calls, guards, a real city build into a nonempty scene against an independent full-hash oracle, determinism, per-placement geometry and whether `buildDistricts` is integrated.
