# Broadleaf crowns from the road

The Street 201 sapling (#13) and the spreading tree (#9) overlapped as two dense shelves in the opening view. On the Porto lawn, much of the space between branch tips disappeared. In survey frames Q_0870 and Q_0876 there is daylight at the forks, fine growth beyond the main crown and a clear view of the nearest fan. The approved driver mock also leaves lawn below the hanging tips.

## Geometry

`makeTree` retains the seeded crown centres, trunk, species and leaf atlas. A tilted leader carries staggered forks. Some branches share an elbow. Three twigs per near branch carry lateral, outward and trailing growth. A five-sided bough with five rings pays for the third twig. Smaller sprays gather at different points along the twigs, with narrower ones hanging below. The west garden flowering specimen keeps its original vertices because the blossoms attach to them.

The original near sprays also define the lane fitter's reach in 32 directions and twelve half-metre height bands. Moving a single low corner can make the fitter turn or replace a whole tree. The generator retains the peak and constraining corners, checks new cards against the cumulative reach and moves each whole card within the available height. Middle and far meshes select from the same shoots, successively filling the largest gaps on each branch. They use wider cards where the fit permits.

## Linux comparison

Run `bash tests/check-bough.sh` with the map and Leaves.png present. An optional PNG filename writes a comparison sheet. Each row shows near, middle and far from the driver's bearing, then again 45° round the tree. The last row shows three approach views per road. Grey shows wood and the Street 201 fan. The test uses libpng only in the Linux harness.

The harness projects the actual triangles at driver height, samples the atlas alpha and counts solid leaf cores. The nine sites each have eight bearings at 45° intervals and three detail levels. The following near-band means compare the original kit with this change. Gaps are the empty percentage between each column's top and bottom leaves. Edge variation is the mean absolute change in lower edge height over 5% of the width, expressed as a percentage of crown height, excluding the outer 10% at each end.

| Site and family | Gaps % | Edge variation % | Leaf pixels | Width in pixels |
| --- | ---: | ---: | ---: | ---: |
| Street sapling 13 | 6.1 → 9.9 | 3.9 → 4.0 | 12638 → 12120 | 162.0 → 162.6 |
| Street spreading 9 | 5.4 → 13.8 | 3.6 → 4.0 | 9403 → 8581 | 159.5 → 157.9 |
| Street 12 | 10.7 → 16.4 | 4.2 → 4.2 | 7638 → 7318 | 133.1 → 132.9 |
| Street 2 | 3.5 → 8.4 | 4.4 → 4.5 | 7632 → 7200 | 145.9 → 146.5 |
| Porto divider 11 | 6.1 → 11.8 | 3.1 → 3.3 | 5928 → 5146 | 111.5 → 111.9 |
| Porto 4 | 3.7 → 7.9 | 4.0 → 5.0 | 8865 → 8640 | 151.0 → 151.6 |
| Porto 12 | 10.3 → 15.8 | 4.6 → 4.9 | 7084 → 6761 | 124.1 → 124.2 |
| Porto 13 | 6.0 → 9.8 | 3.9 → 4.1 | 9750 → 9326 | 138.0 → 138.4 |
| Porto 6 | 5.5 → 8.4 | 4.8 → 5.0 | 8138 → 7816 | 141.9 → 142.6 |

The opening fan retained 1,619 of 1,859 crown pixels against 1,607 before, treating all overlapping broadleaves as foreground. At 12 m and 6 m back, clear fractions changed from 41.2% and 62.8% to 40.6% and 63.0%. The three Porto lawn views retained 95–97% of their foliage.

For adjacent bands the harness sums the smaller and larger leaf counts in each 8 × 8 pixel cell and divides the two totals. Mean overlap rose from 0.815 to 0.829 near to middle and from 0.788 to 0.843 middle to far. The sapling's far area changed from 122% to 93% of near. These static masks approximate the cutouts. Metal filtering, wind and transitions in motion still need the driver's view.

The 42 tree meshes fell from 104,974 to 103,656 vertices and from 101,234 to 97,676 triangles. A separate before/after comparison on the shipped map matched every ordered instance and solid field and the vertex and index data for all other landscape meshes.
