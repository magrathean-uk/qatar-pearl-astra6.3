# Landscape vertex packing

The combined gardens took 36,702,840 bytes on the supplied map at 5c32b6a. The 35 MiB limit is 36,700,160 bytes. Packing the four gateway pole designs at both levels of detail removes 529 duplicate vertices. That saves 25,392 bytes of vertex data and leaves **22,712 bytes** for future changes.

| Hostman Linux, C++20 -O2 | Original | Packed |
| --- | ---: | ---: |
| Vertex and index payload in bytes | 36,702,840 | 36,677,448 |
| Vertex count | 631,488 | 630,959 |
| Triangle count | 532,618 | 532,618 |
| Mesh count | 567 | 567 |
| Instances | 64,246 | 64,246 |
| CPU vector capacity in bytes | 56,793,696 | 37,006,216 |

The last row includes the payload. The layer now follows the spare-capacity rule in `Geo::finish` after construction. On this build, the vectors retained 19,787,480 fewer bytes including the vertex saving. Capacity depends on the standard library and does not measure process memory. Only the first row counts towards the guard.

## Why these meshes

A bytewise census across all 567 meshes found only 565 repeat vertices. Hashing all 631,488 at every launch would add work for no further usable saving. The runtime pass selects the eight pole templates by the IDs assigned by the kit. It leaves the other repeats in place.

| Site | Repeats | Layout dependency |
| --- | ---: | --- |
| Marsa forecourt | 18 | `MarsaForecourtTest.cpp` identifies the apron by the original index array. |
| Corso Venezia gatehouses | 12 | `VeneziaGatehousesTest.cpp` matches each mesh to its standalone kit by indices and vertex count. |
| Isola lawns | 6 | `IsolaGarden.hpp` records the corresponding world positions in `lawnWorld` during generation. The test probes those points. |

West Garden also pairs lit and unlit turf vertices by index. The pole pass keeps every Lamp vertex because night lighting averages the colours of individually referenced bulb vertices.

## Integration and reproduction

The public entry point remains `buildLandscape(scene, map)`. After the last site finishes, the private pass maps each eligible vertex to the first occurrence of its complete 48-byte representation in the same mesh. It retains unique unindexed vertices, including bounds witnesses. Only local index values change. Mesh IDs, winding, triangle order, placement, collision data and earlier layers stay intact. The layer totals use the finished vectors.

Run `bash tests/check-landscapepack.sh` on Linux. It compares every expanded triangle corner, both kinds of bounds, placements, collision solids and the night light grid with an independently populated scene. It also checks seams, signed zero, unused bounds points, repeated builds and a scene with layers on either side. The first measured run took 520.74 ms to populate and 8.75 ms to pack once. A separate complete build took 534.92 ms. Timing varies with host load.
