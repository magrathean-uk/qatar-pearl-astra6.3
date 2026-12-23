# The Pearl on Apple M3 Pro

## A smaller geometry upload

The city, car and scenery use **261.41 MB** of static vertex, attribute and index buffers, down from **390.13 MB**. That frees **128.72 MB, or 33.0%**, with the same objects, vertices and triangles. The land, road and building geometry stays at full precision. The renderer shares identical normals, colours and material numbers within a mesh, then uses the shortest safe index for that mesh.

These are decimal megabytes of graphics buffers on the integrated test build of 13 December 2026, before the next round of additions. The CPU scene still uses its original 48-byte vertices. `Engine::init` frees it after the upload, since 23 December 2026, so its 390.13 MB no longer stay in memory while you drive. The peak while the city is built is unchanged. Textures, shadows, lighting fields, frame buffers, instance data and other allocations sit outside this figure. This measurement excludes the memory needed to build the scene.

| Measured in bytes | Before | After |
| --- | ---: | ---: |
| Vertex stream | 328,654,368 | 164,327,184 |
| Shared attribute table | Included above | 66,342,808 |
| Local triangle indices | 61,478,160 | 30,740,868 |
| **Total** | **390,132,528** | **261,410,860** |

The tested catalogue contained 6,628 meshes, 6,846,966 vertices and 15,369,540 indices. Packing the Metal buffers took 75.2 ms on the first captured run. The native renderer can report the actual count at launch with `PEARL_GEOMETRY_LOG=1`. Counts change with the site inventory.

## Image comparisons

I captured 35 viewpoints at 1600 × 900, covering both lighting modes, front, side and rear cabin views, still water, moving fountains, balconies, bridge soffits and distant towers. Each of six configurations used the same camera list and simulated times. The two original runs matched one another byte for byte. The two new runs matched one another too.

| Comparison | Identical PNG files |
| --- | ---: |
| Revised shader, original 48-byte vertices against the new 24-byte stream | 35 / 35 |
| New vertex stream with forced 32-bit indices against compact indices | 35 / 35 |
| Original build against the complete change | 9 / 35 |

The first two comparisons isolate storage. The new shader entry points also share vertex functions. **That shader change accounts for a very small image difference.** Keeping the old buffers and changing only the shader reproduced the same difference as the full revision. Across 50.4 million pixels, 2,709 changed (0.005375%). Mean absolute channel difference across all samples was 0.0000301 out of 255. The largest single-channel difference was 14. The separate Linux round trip compared the original vertex fields and indices bit by bit.

## Driving test

Apple M3 Pro, macOS 27.2, Metal 32023.922. Each row gives two runs of the same 480-frame canal tour at 2560 × 1440, fixed simulation step of 1/60 second. The order was original, compact, compact, original. Each run used a fresh process. Timings are offscreen GPU measurements with the development lighting fields.

| Lighting | Original median GPU time | Compact median GPU time | Original 95th percentile | Compact 95th percentile |
| --- | ---: | ---: | ---: | ---: |
| Day | 16.668 / 16.376 ms | 15.363 / 15.408 ms | 19.083 / 18.949 ms | 17.561 / 17.605 ms |
| Night | 13.965 / 13.964 ms | 12.920 / 14.058 ms | 15.630 / 16.976 ms | 14.538 / 17.418 ms |

Average daytime median GPU time fell by 6.9%. Night results varied. The highest resident size that the OS reported over these four tours per configuration fell from 1,898,004,480 to 1,761,509,376 bytes. Those runs still kept the CPU scene. This is a process measurement and cannot establish total machine memory use. The complete app with fresh lighting needs its own run.

## Reproduction

The geometry experiment used the same city revision, `eb0efa6`, for each shot, with the renderer change in `9b0f1cb`. The compact version was integrated in `92a29df`. In the source tree see `docs/GeometryPack.md`, `tests/check-geometrypack.sh --scene` and `docs/ref/GeometryViews.txt`. The local evidence set is in `builds/lowbeam19/meshPack22` with `ref`, `kit`, `ref2`, `kit2`, `oldABI` and `wide` folders. The benchmark arguments were `--tour --benchmark 480 --fps 60 --size 2560 1440` with `--night` on the second route.
