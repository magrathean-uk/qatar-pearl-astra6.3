# Street 201 east garden

The opening lawn now ends at the mapped garden. Cream capped walls, ironwork, bronze privacy screens and short clipped beds frame the private plots. The gaps between them keep the drives open. Four palms mark the landing and the continuation beyond the gate. The plots remain sand. There are no new buildings, signs, animated objects or changes on the canal side of the road.

## Evidence and placement

I compared the approved driver mock and the opening 4K capture with preview 6 (the q views, waterB and the day tour). The long run of bright green continued well beyond the footpath and over the private plots. I used the two drone views for the colour and extent of bare ground, and the road videos for the height and layering of the street edge.

* Video 01 at 290, 294 and 300 seconds shows open turf, the path, palms and a low, darker bed behind it. The existing trees and rose walk stay. The new planting sits back from the walk.
* Video 02 at 1017, 1020 and 1025 shows cream piers with darker inserts behind the planting. At 1029, 1031 and 1033 the hedge is below eye level, with taller trees and palms concentrated at the landing. The short silver-green beds are an interpretation of that lower layer.
* I checked the turn against video 01 at 307–331 and the subsequent views through 399, and video 02 at 1036, 1039, 1041 and 1049–1073. There is a cut in video 01. The later street is not a continuous extension of the frontage. The existing tall screening, striped lift arm and lodges already occupy the gate approach. The new louvres sit on the private wall line, clear of that equipment. The paired palms beyond the gate are approximate.

| Bank | Irrigated garden | Sandy parcel | Street wall | Cross walls |
| --- | --- | --- | --- | --- |
| South, opening | 1035999941, 4,272 m² | 1081750227, 13,338 m² | 771916789 | 771916790 |
| North, landing | 1035999942, 3,566 m² | 1081750228, 9,841 m² | 772666897 | 772666903, 772666902, 772666900 |

Areas are for the full map rings. The street-facing sections generally sit 24–30 m from the road centreline. The northern end turns away. Gate nodes 4466270762–64 and 7213686252 coincide with the ends of private ways 771916793–95 and 772666892. The trims also leave 772666893, 772666894 and 772666901 clear. The last divider returns into a pier. The other returns stop back from the drives. Bay spacing, materials, hedge lengths and individual palm positions are visual estimates. The openings deliberately allow for rendered pavement beyond the nominal asphalt.

Using the video 01 survey lens (1,560.5 px at 1,280 px width) and q304 pose (−353.19, −850.68), yaw 24.08°, the landing trunk at (−311.34, −914.20) projects to 70% across the frame. The visible trunk in the film is at roughly 69%. The two farther palms project to 67% and 76% in q318. These are horizontal bearing checks. They do not establish depth or account for pitch, occlusion or a different cockpit lens.

## Integration

Terrain owns this local dressing through its private QanatGardens.hpp. No new translation unit, public API, runtime asset, collision registration or build change is required. The layout expects the shipped wall vertex order. Each bank needs its tagged garden and brownfield around known interior samples. Recheck placement after a map refresh.

* The old 36 m procedural grass strip crossed the wall. The two garden rings now carry gently varying grass at −0.055 m. Sand at −0.085 m uses two warm tints on the existing parcels. Base land, water cuts, paths and their elevations are unchanged.
* The area paint query now takes the arithmetic mean of the vertices once. The old expression displaced the south parcel query from (−321.28, −733.32) to (−627.96, −1260.25). Mainland construction area 1033914365 retains its prior grass explicitly to preserve the unrelated scene.
* The capped wall is about 1.1 m high, piers 1.9 m, screens 1.67 m and clipped beds approximately 0.55–1.15 m above the turf. Footings extend below the lowest base surface. The shared palm and hedge meshes use the existing Leaves atlas and solid leaf convention.
* Seven templates occupy 81,144 bytes of vertices and indices. The 145 instances total 13,668 triangles before culling, excluding terrain paint. The distance limits are 315 m for walls and planting and 450 m for palms. Actual native draw cost and appearance remain for the integration pass.

## Focused Linux verification

Run from the scoped worktree on the Hostman test lane. The default check is discovered by tests/run.sh. The optional fixture pass also compiles the local Landscape, Signs and Motion generators.

```sh
hostman-run the-pearl-qatar --name pearl-eastgarden -- bash -c \
  'bash tests/check-eastgarden.sh --fixtures && bash tests/check-eastgarden.sh && bash tests/check-terrain.sh'
```

On assets/pearl.map the test sampled 14,058 points at intervals of at most 0.20 m across transformed footprints. It includes caps and leaf tips on hedges. Palms use a square enclosing the ground-level trunk, with the crown overhead. All 50 pier centres were within 0.207 m of mapped wall lines. The test excludes water, the paved road footprint and the gatehouse reserve. It checks materials on both banks and the canal, validates each template and rotates a synthetic mainland ring to exercise the centroid fix.

| Nearest feature | Minimum sampled clearance |
| --- | ---: |
| Mapped footpath edge with 0.12 m edging allowance | 0.212 m |
| Built south park paths including connectors and edging | 7.501 m |
| Mapped asphalt edge including private drives | 3.403 m |
| Land or water boundary | 3.595 m |
| Existing trunk, bench or lamp collision radius | 0.860 m |
| Existing hedge runs with 0.56 m lateral allowance | 2.935 m |
| Parked car with 3 m radius allowance | 11.934 m |
| Signs layer obstacle radius including gate equipment | 2.297 m |

These are planar sample minima. The tests do not simulate pedestrian motion, canopy overlap or camera visibility. The general terrain check covers the land and sea samples, road heights, railings and the opening park. No native build or full suite was run. For visual integration compare q290/q294 for the open lawn, q300/q304 for the landing against the sky, q310/q314 for the hedges and q318 for the clear gate and turn. Check the leftward canal view separately.

All three Linux checks exited 0. The terrain run measured 36.2 MiB, with 3,477/3,477 land samples and 2,448/2,448 sea samples covered. The opening grid returned 160 grass and 54 walk hits. The wider terrain test reported 426 folded triangles out of 510,862 within its shore-corner tolerance. The seven new templates passed Geo::validate.
