# Viva Bahriya crowns (VB6 to VB11)

The six towers between Bay Walk and Tower 11 form the row of rose domes seen east from Pearl Boulevard. Before this change each carried the generic Lattice cap on a 97.71 m roof that covered the whole 43 x 33 m footprint, with four 4.5 m lancet attics on its edges. From the road the parapet and attics hid most of each dome.

`src/VivaCrown.hpp` replaces that cap on map ways 1430849834 (VB6), 1430849833 (VB7), 1430849832 (VB8), 548158182 (VB9), 548158181 (VB10) and 548158180 (VB11). Other Viva towers, sites and buildings are unchanged.

## Geometry

The broad shaft stops at 89.2 m, so its 25 storeys keep their count at a 3.50 m pitch with the existing Lancet penthouse bays. The crown then steps up from the roof:

| Part | Height above street (m) | Plan (m) |
| --- | --- | --- |
| Cream shoulders, two crossing storeys with casements and a cornice | 89.0 to 92.85 | 32 x 20 and 24 x 27 |
| Limestone core with tall pointed lancets, 5 on the long faces and 4 on the short, and a cornice | 92.5 to 99.5 | 22 x 20 |
| Corner piers with pyramidal caps | to 101.5 | 1.5 x 1.5 |
| Drum and moulded ring | 99.45 to 100.3 | radius 10.35 to 10.6 |
| Shaded inner dome, 20 pairs of opposing helical rose ribs, crown ring | 100.3 to 110.14 | radius 10.0, rise 9.5 |
| Bronze finial | to 111.0 | |

The plan sizes apply at scale 1. The crown follows the longest mapped edge. The fitter picks the largest uniform scale (at most 1) at which both shoulder arms plus a 1.5 m margin lie inside the mapped ring, then uses the centre nearest to the footprint centroid. Heights are never scaled. The crown stays at least 1.16 m inside every footprint.

One pair of meshes is shared by all six towers. The near mesh (0 to 318 m) has 3,676 triangles, with rib returns, lancet surrounds and shoulder casements. The far mesh (318 m to the horizon) has 1,088 triangles. It keeps the cross shoulders, the core, dark lancet glazing, the drum, the dome and 20 rib pairs, using wider ribs so the diamonds still read. Both meshes use the existing Stone, Stucco, Glass and Metal materials. Shading follows docs/CONTRACT.md: the inner dome is roseShade on Stucco, the ribs are rose and the glazing is dark against pale limestone.

## Evidence

`bash tests/check-vivacrown.sh` runs on the Linux stage with the shipped map. It builds the full Districts layer and traces 6 x 36 samples on the upper front of each dome from the drive-23 eyes in builds/scripts/domeShots26.txt (eye height 1.645 m, vfov 51.87871 degrees, 1664 x 936). A sample is visible when the first Districts triangle on the active LOD lies within 0.6 m of it.

| Frame | VB6 | VB7 | VB8 | VB9 | VB10 | VB11 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Q_8640 before | 23% | 19% | 41% | 47% | 52% | 17% |
| Q_8640 after | 98% | 94% | 99% | 99% | 99% | 99% |
| Q_8700 before | off | 0% | 0% | 4% | 26% | 4% |
| Q_8700 after | off | 93% | 99% | 97% | 99% | 89% |
| Q_8734 before | off | off | off | 0% | 0% | 3% |
| Q_8734 after | off | off | off | 97% | 96% | 82% |

Apex pixels after the change are as follows. Q_8640: VB7 (1037,366), VB8 (890,385), VB9 (778,404). Q_8700: VB8 (1280,238). Q_8734: VB9 (1454,111). Set `VIVACROWN_LEGACY=1` to measure the old caps. Set `VIVACROWN_PPM=dir` to write flat-shaded CPU rasters of each frame, plus a zoom on the nearest framed crown, for review.

The test also checks the apex (111.0 m with the finial, 110.14 m at the dome), the seating on the shaft, the footprint clearance and that nothing else above the footprint rises past 89.2 m. It checks the 110 MB and 140,000 instance Districts limits and the crown cost.

## Cost

Mesh data grew by 462,576 bytes, from 107,675,868 to 108,138,444. Instances fell by 48, from 138,355 to 138,307. In tests/check-districts.sh the 80-view peak went from 692,578 to 694,402 triangles (+0.26%) and peak batches from 840 to 841. The Street 201 and Corso peaks are unchanged. tests/check-vivaarrivals.sh passes unchanged.
