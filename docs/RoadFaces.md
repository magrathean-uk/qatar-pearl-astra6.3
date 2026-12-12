# Road wall contacts

`buildRoads(scene,map)` and `buildRoadsStats(scene,map)` append world-space wall faces to `scene.barriers`. Existing entries stay intact. Pass the completed collection to the player collision layer after initialisation. Road generation has no Motion dependency. A footprint query has no output scene.

Each `RoadBarrier` spans one rendered panel. Interpolate the top from `a.y` to `b.y` and the bottom from `lowA` to `lowB` at the same fraction along the x,z segment. Check vertical overlap locally. A retaining wall can reach ground while the fascia on the next span stops at the soffit.

## Geometry choices

* The detailed strips supply the two side faces before chunk recentering. A complete street-side quad is required for its return. This excludes collapsed crest tapers and folded panels. The bridge end caps stop at the walk. The two [Gewan terminals](GewanFork.md) extend down to −0.25 m.
* The Marsa causeway contributes its plinth and both horizontal rails at their own widths and heights. Individual iron pickets, posts, ordinary kerbs, paving skirts, overhead lintels and distant copies contribute no faces.
* [Abraj](Underpass.md) uses the mesh's merge mask and paired portal rows. The vertical cladding spans the top of the battered toe to the start of the ceiling cove or the open coping. The toe slope and cove stay outside that vertical span. The open backs extend to −0.40 m. Two faces follow each ramp-end cap. The separate low wall beside Street 100 uses its coping line, projecting the 9 cm batter onto that line.
* Plain tunnel faces run from road edge to coping or soffit. A return is exported only where both tops stand above its −0.40 m foot. The inverted strips buried in the roof and the transition quads with an inverted end are excluded.

## Regression

Run `bash tests/check-roadfaces.sh` on the Linux test lane. It builds only Roads, Map and the test. It checks each exported top edge against indexed detail triangles and prints a mesh digest for comparisons using the same map and compiler.

The 40 perpendicular starts from the original drive log include two open approaches to the merge. At 181.72 m on 1050980426 both rays miss the cream mesh. The remaining 38 rays on 256498981, 1034237764, 1034237765 and 1050980426 hit both sides of a rendered wall. The separate open causeway 151514601 stays clear. These are geometric intersections. Powered impacts and contact response belong to integration.
