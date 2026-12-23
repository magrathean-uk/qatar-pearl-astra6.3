# Static geometry upload

The renderer keeps the CPU `Scene` and 48-byte `Vertex` unchanged. Each valid mesh
keeps all its vertices in source order, including unused ones. Empty index lists,
incomplete triangles and out-of-range indices leave an empty draw range at the
original mesh ID. They consume no upload space.

| Metal input | Contents | Stride |
| --- | --- | ---: |
| Vertex buffer 0 | Original position and UV, absolute UInt32 attribute ID | 24 bytes |
| Vertex buffer 4 | Original normal, RGB tint and UInt32 material | 28 bytes |
| Index buffer | Local triangle indices in draw order | 2 or 4 bytes |

The maximum referenced local index selects the width for each mesh. Values
through 65,534 use UInt16. A reference to 65,535 or above uses UInt32 because
[Metal reserves the all-ones index for restarting a primitive](https://developer.apple.com/documentation/metal/mtlrendercommandencoder/drawindexedprimitives%28type%3Aindexcount%3Aindextype%3Aindexbuffer%3Aindexbufferoffset%3Ainstancecount%3Abasevertex%3Abaseinstance%3A%29).
Draw offsets are four-byte aligned. Padding between draws contributes no indices.

`GeometryPack.hpp` interns attributes within each mesh by their seven binary
words, including signed zeros. It reuses one flat table and marks the first
occurrence of each attribute in a one-bit-per-vertex bitmap. A second scan
copies those occurrences into an exactly sized buffer in ID order. This avoids
rehashing, reading back write-combined memory or staging another geometry copy.
Both temporary containers go away before recess upload.

Sun, overhead, waterfront, opaque, recess and cabin rear views share the same
indexed draw code. Metal reconstructs a vertex before animation and shading.
`baseVertex` still selects the original position in the vertex stream and the
matching recess byte. Vertex slot 3 still carries the sun layer or recess data.
The library holds only the packed vertex functions. The `scenePixel` overload
for 48-byte vertices remains for the Medina spray probe. Rebuild the metallib
with the renderer. No baked file changes are needed.

## Measurement

Run `bash tests/check-geometrypack.sh` on Linux for the synthetic round trip,
invalid meshes, mixed widths and alignment. Add `--scene` to build the map
layers and parked vehicles in app order and compare every vertex and index.

| Hostman catalogue | Count | Bytes |
| --- | ---: | ---: |
| Vertices | 6,831,890 | 163,965,360 |
| Attributes | 2,364,173 | 66,196,844 |
| UInt16 indices | 15,336,435 | 30,672,870 |
| Alignment | | 1,790 |
| **Total** | **6,620 meshes** | **260,836,864** |

The same scene required 389,276,460 bytes with 48-byte vertices and UInt32
indices. The saving is 128,439,596 bytes (32.99%). The figures cover the three
static buffers only. Optional recess bytes, placement data, textures and driver
allocation granularity are separate.

The 13 December survey measured 386,709,156 source bytes. The subsequent
[Debs terrace](DebsTerrace.md) adds 1,193,880 bytes, giving the measured
387,903,036 before parking. The two parked van meshes add 1,373,424 bytes.

One Hostman run took 348 ms for layout, allocation, vector initialisation and
packing and 148 ms to repack into the same storage. Both runs passed the
bitwise comparison. The largest mesh had 47,365 vertices, so the largest
table used 131,072 eight-byte slots. The bitmap took about 854 kB.

Packing adds CPU work at upload and a dependent attribute fetch in each vertex
shader. A mesh with entirely unique attributes costs 52 bytes per vertex before
indices. Set `PEARL_GEOMETRY_LOG=1` for the three Metal buffer lengths and
elapsed allocation and packing time. It excludes bounds, recess and draw time.
