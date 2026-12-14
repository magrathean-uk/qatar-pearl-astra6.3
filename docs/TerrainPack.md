# Terrain vertex packing

The terrain layer took 57,270,840 bytes on the supplied map (Hostman Linux, C++20 -O2) against the 55 MiB guard of 57,671,680 bytes in `FarCoastTest.cpp`. That left 400,840 bytes. Packing the near and far ground chunks recovers **7,992,048 bytes** and leaves 8,392,888 bytes for the Pearl Boulevard gardens.

| Hostman Linux, C++20 -O2 | Original | Packed |
| --- | ---: | ---: |
| Vertex and index payload in bytes | 57,270,840 | 49,278,792 |
| Vertex count | 1,001,895 | 835,394 |
| Triangle count | 764,990 | 764,990 |
| Mesh count | 1,057 | 1,057 |
| Instances | 35,192 | 35,192 |

Packing the 684 chunks took 25.9 ms in one measured run. A terrain build took 1,277.6 ms without the hook and 1,098.4 ms with it, so the difference is within host noise. The Mac build of the same tree has slightly different geometry bits (57,554,136 bytes before packing), as expected from platform maths.

## Why these meshes

A bytewise census of all 1,057 terrain meshes found 192,796 repeat vertices (9,254,208 bytes). Ground chunks hold 166,501 of them, because the chunk emitters write every triangle corner separately. The rest stay as they are:

| Class | Repeats | Reason left alone |
| --- | ---: | --- |
| Water sink (61 meshes) | about 11,500 | Water is out of scope. `compact` also refuses any mesh with a Water or Lamp vertex. |
| Kits, CanalArch, far coast, footbridges, Qanat, Medina, Marina court and instanced templates | 11,783 (565,584 bytes) | Spread over hundreds of small meshes. Recess bakes key CanalArch meshes by exact vertex order, and the kits have tests that match standalone builds. The saving would be small. |

## Integration

`src/TerrainPack.hpp` is private to the terrain layer. `Builder::finish` in `Terrain.cpp` records the mesh count, flushes the near and far ground sinks, then calls `terrain_pack::pack` on exactly those new meshes, before far coast, water, templates and the statistics loop. The hook line carries the comment `TerrainPack hook`.

`compact` maps each vertex to the first earlier vertex with the identical 48 bytes in the same mesh and drops the later copies. First occurrences keep their storage order, including unreferenced unique vertices. Signed zeros, NaN payloads, UV, colour, normal and material seams stay distinct because the comparison is bytewise. Only local index values change. Index count, triangle order, winding, mesh IDs, instances, distance bands and barriers do not. A mesh with an out-of-range index is left untouched. Spare capacity follows the `Geo::finish` rule. The pass uses a reused open-addressed table, so there are no per-vertex allocations.

Ground chunks are not baked into `ambient/recess.pao` (see Recess.md), so recess lookups are unaffected. The Metal upload in GeometryPack interns attributes again; it stays correct and its position buffer shrinks with the vertex count.

## Checks

Run `bash tests/check-terrainpack.sh` on Linux. Without the hook it runs synthetic cases (repeats, signed zero, UV seams, unused vertices, Water, Lamp, bad indices, idempotence) and packs a copy of every ground chunk on the map. It then compares each expanded triangle corner bitwise and requires more than 500 kB of saving. With the hook in `Terrain.cpp`, it also builds the layer once without the marked line. It writes every expanded corner, instance and barrier from both builds and compares the files with `cmp`. Then it requires that the chunks contain no repeats.
