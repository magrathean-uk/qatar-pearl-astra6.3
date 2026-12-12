# Street 201 at Corso Venezia

Look towards both lions from `v939` and `lc3`, then at the near ironwork from `lf3`. Use `lc2` and `lf2` for the far gate against the yellow building. From `vhigh`, check the two grass strips beside the driveways on the right and the clear turn between the lions. The camera arguments are in the supplied `rc16bmac/lions16/manifest.txt`.

## What the film supports

I compared the six original native views with video 01, frames Q_0932, Q_0935, Q_0938, Q_0939, Q_0941 and Q_0945. The two cream profiles are readable on the approach. In the 1,280 px frames the near and far crowns separate from x 299 and 458 at Q_0935 to 133 and 358 at Q_0939. The near black lantern finial sits around y 338 and 310 respectively, a little below the cornice at y 326 and 302. I treated the black fittings and short dark planting at the pavement edge as permanent. The high green screens and lane diversions are temporary.

The [survey](ArrivalSurvey.md) fixes the tall piers at (−305.12, −956.62) and (−292.32, −972.11). I kept both of them, the two lower piers and [the folded leaves](VeneziaLions.md) as built. The near low pier appears on the other side of the shaft in the film. Its hinge position is uncertain. Both lanterns use the existing single street model, with the far cluster simplified to match the nearer example. The offsets, bed depth and colour are estimates.

## Placement

* The gate planting pass now leaves a 5 m buffer around the near leaf for its trees and fallback palms. The old tree at (−303.28, −953.06) stood 3.69 m in front of the gate plane. Removing that candidate alone exposed a second tree at (−306.87, −955.04) on the iron. The same buffer excludes the orange shrub at (−301.08, −954.04). The small tuft on the paved splitter beside the arrow also goes. I found no separate palm trunk at the gate.
* The last west pavement lantern crossed the lions between captures. Its replacement and a matching far lantern stand 1 m towards the street and 0.90 m inboard from each low pier, at (−306.52, −953.37) and (−289.38, −974.09). Each rises 4.89 m above local grade with its standard 0.22 m contact radius.
* Each iron leaf has a 4.10 m long, 1.05 m high clipped bed behind it, centred 1.85 m back from the post line. The iron is 0.30 m back. At 1 m nominal bed thickness that leaves roughly 1 m of open space behind the bars. The upper ironwork remains open.
* The 10 m hedge runs after crossing 7213686202 were clipped into six segments, three isolated. Their roots ended at −0.03 m over lawn at −0.055 m. On garden 1035999942 the replacement pairs follow the line between driveways 772666893 and 772666894. They span 5.12 m and 3.18 m with a 0.64 m top, leaving the narrow strip nearest the guardhouses open. Both halves of each run pass the placement checks together. The existing hedge generator and district templates are unchanged.

## Verification

Run the three focused checks on the Linux test host. The first is discovered by `tests/run.sh`.

```sh
bash tests/check-veneziagarden.sh
bash tests/check-landscape.sh
bash tests/check-lions.sh
```

I ran all three on Hostman. The landscape check passed 66,212 assertions and the lion check retained 3.59 m to the nearest mapped carriageway. The latter checks the existing stone and iron. The new fixture has its own clearance measurements.

| Landscape measure | Original | Revised |
| --- | ---: | ---: |
| Blocked rays, ten original camera positions | 144 / 360 | 0 / 360 |
| Blocked rays from v939, near and far combined | 13 / 36 | 0 / 36 |
| From lc3 | 15 / 36 | 0 / 36 |
| From lf3 | 28 / 36 | 0 / 36 |
| Landscape vertices inside the pier and leaf clearance boxes | 108 | 0 |
| Isolated tall hedge segments on the right | 3 | 0 |
| Landscape meshes / instances / solids | 543 / 63,830 / 17,251 | 543 / 63,830 / 17,251 |

The ten positions are q314, lc0, lc1, v939, lc2, lc3, lf2, lf3, v942 and v945. The portable test adds two points between captures at (−317.48, −914.65) and (−303.86, −932.06). It casts three rays at each of six heights from each eye towards each pier. It uses the full near geometry and treats the entire leaf cards as opaque. Each ray ends at its target so that backdrop foliage is allowed. The revised scene clears all 432 rays.

For a repeatable control the test pulls the east slip endpoint 1.10 m back in a separate in-memory map, outside the survey tolerance. This reproduces the ten-view original counts and gives 184 blocked rays across all twelve eyes. The control also checks for orphan lanterns and compares all 63,761 instance records outside a 37 m radius of (−300, −950) with the revised scene. This includes positions, meshes, transforms and distance bands. The distant tree chunk still has the same placement but loses the removed crown.

The eight box sections and two lanterns share existing meshes and total 9,368 triangles at full detail before culling. No new API, textures, runtime or build changes. At every transformed vertex the terrain height matches the placement’s base datum within 12 mm. All vertices stay off the built carriageway. Minimum plan clearances were 1.38 m to the mapped asphalt edge, 0.48 m beyond the kerb and implicit pavement allowance, and 0.61 m beyond the mapped path including 0.12 m edging. The test also checks the 48 lines from the twelve eyes to the two stanchion sign centres, the arm STOP and the turn arrow against these ten placements.

These are geometric samples, including targets outside the original camera crops. They do not simulate traffic or pedestrians, reproduce the native shading, or establish continuous visibility at every position. The native images are the starting point. I did not run the shared app or the full suite. Compare the named views after integration.
