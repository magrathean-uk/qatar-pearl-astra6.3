# Debs W Remman terrace

The south shopfront of Debs W Remman faces the north side of the Medina Centrale splash court. Six cantilever parasols shade part of a run of 13 square tables and 26 dark bentwood chairs. Five people sit at three tables. Eight narrow heaters and eight low flowering pots mark the edges and frame the opening onto the court.

## Setting out

The reference views are film 05, Medina Q_0169, Q_0172, Q_0177 and Q_0182, and the piazza frames Q_0498, Q_0516 and Q_0545. The paired heaters, pale enamel, suspended fabric, small honey-coloured bowls and open central approach come from those views. The individual furniture positions and the guest arrangements are estimates. All geometry is procedural.

The datum is the join of mapped footways 771591896 and 771591899 at world (123.30, 174.87). Local x follows the south edge of way 771591912 from (122.05, 170.50) to (128.28, 171.48). Local z points towards the jets. The shop edge is 4.12 m behind the junction. The built arcade projects a further 1.32 m towards the walk, so the two rear groups sit out in the deeper wings. The other six groups face the water across the front of the terrace. The west end leaves room for mapped hydrant 7203069803.

Feet, plates under the masts, heater bases and pots meet the indexed paving at world y = −0.105 m. The two 2 m footways are at −0.018 m. The furniture stays on the lower paving and leaves the full width of both paths and the central shop approach free.

| Closest projected vertex on the supplied map | Distance |
| --- | ---: |
| Footway centreline | 1.261 m |
| Northern limit of the [planting beds](MedinaPlanters.md) | 0.335 m beyond the limit |
| Any of the six reserved tree centres | 1.909 m |
| Parasol cloth to any reserved tree centre | 3.495 m |

The beds extend further north than the jade mat. The test projects both detail levels against their northern limit and checks the existing gallery, steps, pots, planting and building geometry in the assembled scene.

## Assembly

`streetlife::buildStats` calls `debs::build(scene, map, fp)` after MedinaLife. Its returned occupancy is local to the pedestrian sweep. The sweep uses a 0.32 m margin around the furniture and mast bases. The approach and the overhead fabric stay open to walkers. No state is added to the renderer, animation lists, public headers or map.

Registration requires the unique named ground-floor restaurant, its complete 14-corner survey, the connected paths, the registered splash court, both gallery and basin pairs and continuous underlying land. Ring start and winding may vary. A changed site, a path crossing a table, an enclosing obstacle or a conflicting earlier placement suppresses the whole addition before any mesh or occupancy is added. The scene check culls by transformed bounds and then compares indexed triangles with the reserved spaces. The door and return walk have separate clearance checks above the path surface.

Each shade has eight curved cloth panels with turned hems, ribs, a crank and a suspended diffuser. The heaters have a tapered body, reflector, brushed rails and fine guards. Narrow glass glints leave the core visible with the existing opaque glass shader. Both lights use the emissive Lamp material and leave the street-lamp grid unchanged.

The three settings reuse MedinaLife ceramics, glassware, food and linen. At the occupied tables the plates sit further in to clear resting hands. The quay guest rig supplies tailored seated figures, including a guest holding a cup and another reading a phone. Their poses are baked into this terrace at build time. The cushions roll down under the knees and use the rig's 0.49 m seat height. The table surface is at 0.74 m.

## Cost and checks

The kit contributes 21 meshes, 93 static placements, 18,782 unique triangles and 1,193,880 bytes of vertex and index data. Near and far models share their bounding centres so the distance bands meet in the renderer. Small tableware ends at 36 m. People, shrubs, chairs, heaters and parasols change detail at 38, 39, 42, 49 and 62 m respectively. The last parasols end at 285 m.

| Common test distance | Terrace triangles |
| ---: | ---: |
| 0 m | 72,700 |
| 40 m | 50,841 |
| 50 m | 19,701 |
| 65 m | 12,189 |
| 120 m | 10,276 |
| 200 m | 1,488 |

Run `bash tests/check-debsterrace.sh` on Linux. It checks registration, obstruction, mesh validity, band changes, guest intersections, paving contacts, protected space, StreetLife integration and five minutes of pedestrian positions. The two solved 1280 × 720 views from AndaluciaHomesTest use a CPU depth buffer against nearby static geometry. Q_0516 includes 43,924 terrace triangles and Q_0546 includes 38,670, each in ten batches. The checks count visible cloth, metal and wood after occlusion. Native lighting and appearance remain part of the integrated review.

The two companion checks are `bash tests/check-streetlife.sh` and `bash tests/check-medina.sh`. The latter runs MedinaLifeTest. The integrated StreetLife geometry is 28,050,108 bytes against its 30 MiB cap. The five earlier layers already total 335,851,884 bytes before StreetLife, above the 300 MB target in the [contract](CONTRACT.md).
