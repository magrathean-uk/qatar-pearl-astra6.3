# Street 201 garden walk and driveway

The opening15 foot3, foot4, across and bank views showed the stone walk running into the back of the raised kerb. The old lawn and path ended at fixed heights. On the original mesh a 5 cm sampling interval along the walk found jumps of about 80 cm onto the drive, 84 cm off it and 155 cm at the crest pavement. The north-facing film stills in van15trees and Q_0885 show a grass bank with the path climbing towards the gate.

This fit supersedes the flat-lawn caveat in [Street201Verge](Street201Verge.md) for the garden at the opening crossing. The film establishes the shape. The road and pavement meshes supply the heights. Intermediate contours are estimates.

## How the surfaces meet

[ParkGrade.hpp](../src/ParkGrade.hpp) checks the garden, both footways, Street 201 and the two connecting driveway ways. The common node of walk 771916787 and driveway 771916795 is the origin. Coordinates run along the driveway towards the gate and up Street 201 towards the crest. The original mapped centres and the two-metre width of the walk are retained.

Terrain cuts a patch out of the detail grass in garden 1035999941. The stone walk, the 1.5 m dusty crossing and the surrounding turf share edges. Roads finishes the patch using the actual back edges of the kerb, the two radiused corners and the crest pavement. The kerb drops where people cross. The drive falls eastwards, so its two edges are sampled independently. The turf meets the last pavement row and falls back to the island before the quay. The asphalt, markings, Motion profile and bridge retain their original geometry.

Landscape samples the same triangle diagonals as Terrain. The hedge follows the slope along each section and its bottom edge sits under the turf. The bench stands on a small level patch. The existing palms and chain posts keep their positions. The original planting heights in [VergeTrees](VergeTrees.md) still describe the four surveyed stems.

## StreetLife integration

The white-shirt stroller currently uses a fixed height on 771916787. Apply the grade after resampling in plan, before filtering the route into runs. Keep the existing flat height outside the graded section.

```cpp
#include "ParkGrade.hpp"
```

```cpp
verge201::Grade grade(map);
pts = resample(pts, 1.f);
for (auto& q : pts) q = grade.walkPoint(q);
```

The helper preserves x and z and changes only the foot height. It uses the actual triangles on the garden approach and a continuous estimate over the drive and crest. For example, the surface passes through about y = 0.08 m at (-365.99, -796.64) and y = 0.49 m at (-363.23, -804.15). The walk reaches about 0.66 m at the drive and 1.57 m on the pavement.

## Portable checks

Run `bash tests/check-parkgrade.sh` in the Linux test lane. It builds the shipped map and compares the local asphalt and markings with a second build with the pedestrian link unregistered. It probes the detail mesh at the centre and both sides of the walk, crossing and drive every 5 cm or less. It also sweeps across the banks, probes both sides of the actual kerb joins, compares TerrainField with the triangles and checks planting, lights, bench feet, solids, palm and chain contact. Painted road decals are compared separately from the supporting surfaces.

The old LawnStrip height ceiling would have rejected the climb. On this section the top face must be pale paving at the walk height, with the original ceiling elsewhere. EastGarden now intersects sloping faces at the probe position and retains the graded paving and sand in its fixture-clearance test. The road checks include the Street 201 crest and bridge footway.
