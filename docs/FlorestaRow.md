# Floresta Gardens towers, last Pearl Boulevard fountain

Four apartment towers and their parking base stand at the last fountain on Pearl Boulevard. The 11 December extract maps them as four eight-point `building:part` ways with `height=110` (1430846536 flagship, 1430846535 next, 1430846537 and 1430846538 behind) on a parent `building=yes` polygon 1430846534 with a derived 10 m height. The generic Districts path drew blank 110 m office glass, about 25 m too tall (`parkDev30/firstFasht32/Q_9228.png`). Each of the five ways is replaced, roof included, by a dedicated build in `src/FlorestaRow.hpp`. The neighbouring footprint 1430847224 is not touched.

## Heights and registration

Sources: the 17-camera rectified elevation `elev32-1430846536-6.jpg` and `-7.jpg` (metres up the left edge), `masses32.txt`, and the Drive 23 frames Q_9219, Q_9229, Q_9237, Q_9250 and Q_9275. The official description gives 15 and 18 floor towers.

| Way | Coping (m) | Status |
|---|---|---|
| 1430846536 | 84.0 | measured: deck 15.61, eight paired-floor bands of 7.48 m to 75.45, twin arches to 82.0, balustrade to 84.0 |
| 1430846535 | 83.0 | measured, about 1 m lower than 536 |
| 1430846537 | 86.0 | estimated, tower in scaffolding (family range 84 to 90) |
| 1430846538 | 86.0 | estimated, tower in scaffolding (family range 84 to 90) |
| 1430846534 | 16.0 | parking deck; screen openings to about 15.7 |

`tools/survey.py` sets only `pearl:height`, and only when the id, eight points and the full source tag set still match (towers: `building:part=yes`, `height=110`, `pearl:height=110.0`; base: `building=yes`, no `height`, `pearl:height=10.0`; `pearl:min_height=0.0`, no `building:height`). Raw OSM tags stay. The shipped map differs from the previous one by those five lines only. The builder registers by id, exact eight-point footprint (any start corner or winding), exact tag set and the derived height; anything else keeps the generic path.

## Elevations

Wall i of a tower runs from map point i to i+1 (the rings are already counter-clockwise). Walls 0, 2, 4 and 6 are the long faces (25.2, 22.7, 28.6, 26.7 m); 1, 3, 5 and 7 are the chamfers. Wall 6 of 536 faces the boulevard.

* **Shaft, 15.61 to 75.45 m.** Cream plaster. On each long face four window columns at 3.9 m pitch, plus an edge column each side on faces wider than 24 m. Each paired-floor band holds a tall French window with a Juliet rail on the lower floor and the same window over a small bracketed balcony with an open bar guard on the upper floor: moulded ivory architrave, sand sill, mullion, transom, 0.28 m reveals, grey-blue glass. A pair of slim ivory pilasters frames the window group on both sides. Wrap cornices circle the tower at every paired floor.
* **Chamfers.** Stepped corner balconies on every storey: recessed loggia glazing behind a sand slab and a glass guard, the slab depth alternating 0.50 and 0.72 m.
* **Crown.** Each long face carries twin round arches (3.7 m span, fanlight muntins, archivolt, keystone, dark top-storey glazing with a rail at the foot); each chamfer a slim arched light. A sand cornice at the arch tops, a 0.5 m plinth, an open turned balustrade and an ivory coping finish the tower. The roof slab sits behind the balustrade.
* **Base.** Bright white parking block to the 16 m deck with a coping. Modules of three tall tiers of closely spaced small panes between white piers run along every wall, and along the lower storeys of tower faces that stand outside the base. Modules whose run falls inside a tower are left as plain wall.

Cranes, scaffolding and photographs are not modelled. Backs of the two hidden towers, recess depths and roof plant are inferred.

## Integration and checks

One `florestarow::Kit` per Districts build, constructed after the Giardino pair kit and tried right after `giardinoPair.build`. Seven shared inserts (window column, chamfer stack, arch, slim arch, long and short balustrade, base module), each a near and far mesh stored with `storeVariants<2>` so both share cull bounds; near to 230 m, far beyond. Each insert fills its whole cut in the shell, so there is no plane behind glass. One shell object per tower and one for the base (walls with cuts, cornices, coping, roof).

Districts after DistrictPack: 109,030,068 bytes and 135,892 instances, +391,992 bytes and -1,490 objects against 108,638,076 / 137,382. The site alone is 776,064 bytes and 723 objects; 175,070 triangles near and 53,246 far for all five.

Run `bash tests/check-florestarow.sh` on Linux. It checks registration and the derived heights, raw tags, every negative guard (other parcel, open way, moved or extra point, changed tags), start-corner and winding independence, mesh validity, five shells, LOD seams and identical cull bounds, projection below 0.8 m outside the footprints, no sunken shell, each tower's coping height, full tower and base roof coverage, arched crown glazing, rail detail near and less far, triangle budgets, determinism, square views of all 16 long walls in both bands without holes, and the Districts budget against the generic towers. `--views` writes the 536 elevations as PPMs. `--map-guard previous.map` confirms only the five derived heights changed. `SURVEY_PYTHON=... bash tests/check-florestarow.sh --survey pearl-wide.osm.pbf previous.map` rebuilds the map on the survey host. Regenerate map-dependent horizon and lighting bakes with the integrated change.
