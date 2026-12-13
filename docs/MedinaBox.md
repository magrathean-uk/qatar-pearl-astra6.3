# Pearl Boulevard yellow box

The box sits between the marked crossings at Street 181 and Hayr Al Khirregana. The levelled domeDrive25 frames Q_8628, Q_8640 and Q_8652 show the approach, gold thermoplastic and departure. The 27-frame junction26 plan and its 5 m grid give the pattern and approximate dimensions. The distant edge is distorted by the flat-road projection. The mapped carriageways are further apart, so I fitted the outline to the rendered road and kept the grid in metres.

## Fit

The plan origin is world (110, −137.4) in x,z. Unit u points along (1, .365) and unit v along (−.365, 1). The near edge is 25.60 m long and the opposite edge 21.95 m. The ends turn in at the median noses and give-way marks. The outline is 150 mm wide. The two 135 mm diagonal families repeat every 3.60 m along either axis, at u + v and u − v equal to multiples of 3.60. The second family stops at the first so the crosses have a single paint layer.

| Bounds in metres | Minimum | Maximum |
| --- | ---: | ---: |
| u | −9.500 | 16.100 |
| v | −16.700 | 2.850 |
| World x | 100.099 | 129.911 |
| World z | −155.436 | −129.202 |

The ten road checks in `src/MedinaBox.hpp` include the eastbound chain 859076962, 1299946895, 1028088151 and the opposing chain 1041978540, 859076964, 1028088161. They check the one-way asphalt roads, lane counts and surveyed endpoints within 50 mm. Only this junction uses the fit.

`Roads.cpp` calls the private helper once before the standard paint drape. It subtracts the actual detail asphalt triangles from a local rectangle to find any gaps, including a diagonal seam between turn lanes. Those voids, kerbs, walks, covers and existing markings cut the strokes. Short breaks inside the grid follow these features. The ordinary RoadMark chunk, 10 mm lift and 650 m distance band apply. No new batch, public API, collision surface, map edit or change to the Abraj entrance.

## Hostman Linux measurements

The unmodified map and a build with either 1299946895 or 859076964 renamed in memory give the same ordered vertices for every triangle outside this addition. The baseline also matches the pre-change build.

| Uploaded roads | Before | With box | Added |
| --- | ---: | ---: | ---: |
| Triangles | 1,559,067 | 1,559,625 | 558 |
| Vertices | 1,740,385 | 1,741,237 | 852 |
| Mesh bytes | 102,247,284 | 102,294,876 | 47,592 |

The addition is 47.592 kB (46.4765625 KiB), all markings. Roads use 97.556 MiB of 98 MiB, leaving 465,572 bytes.

`bash tests/check-medinabox.sh` found 56.116 m² of paint. All 85,374 samples were 10 mm above detail asphalt. No painted triangle overlapped a kerb, other existing detail, other marking or another part of the box at 0.1 mm edge tolerance. The nearest sampled footway centreline was 2.470 m away. The test also checks the shoreline, water rings, border, diagonal spacing and stroke width. Native camera comparison remains with the lead.
