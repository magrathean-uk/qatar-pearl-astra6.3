# Gewan entrance signs

I used video 03 frames Q_12772 to Q_12785. The island post, blue fork and truck cab are clearest in Q_12780 and Q_12781. The opposite post carries two round signs. The grey back, projecting hood and thin yellow stand move independently of that post in Q_12776 to Q_12781. The footage does not establish the unit's purpose. Q_12784 and Q_12785 show the two outward-pointing white triangles, short supports and three pressed ribs on the near terminal.

## Layout

The existing `planSigns`, `makeTemplate`, `buildSigns` and `obstacles` interfaces cover all five placements. The planner checks the shared Al Safliya junction and the position and tangent of way 1034237764 at the rail section. Local +z faces the approaching driver, along `-splitter::tangent`. Local +x points to the driver's right.

| Template | Seat in [GewanSplitter.hpp](../src/GewanSplitter.hpp) | Base y | Model dimensions in metres |
| --- | --- | ---: | --- |
| `gewan_fork` | `blue` | 0.454 | 3.07 high, 0.75 × 1.43 board, 0.62 blue disc centred 1.01 above paving |
| `gewan_30` | `speed` | 0.547 | 3.07 high, 0.736 truck and 0.62 speed discs centred at 2.32 and 1.53 |
| `gewan_unit` | `at(-6.50,3.69)` | 0.737 | 2.78 high, 0.52 × 0.79 grey case |
| `gewan_end` × 2 | `land`, `sea` | 1.072 | 0.76 × 0.54 front plate, 0.71 × 0.45 yellow field, 1.62 returns |

The four fixed seats and levels follow [GewanFork.md](GewanFork.md). I estimated the sizes from projected proportions. I fitted the extra stand against the four known controls, using horizontal foot positions about 874, 907, 954, 1025, 1069, 1131 and 1212 px in frames 12772, 74, 76, 78, 79, 80 and 81. Its height follows the ramp and the walk crossfall. These estimates share the [survey](RampSurvey.md) registration uncertainty.

The turned posts have fluted feet, rear clamps and metal backs. Geometric lettering, arrows and prohibition marks use untextured Sign. Only the 30 uses an existing atlas tile. Both wall ends share one mesh. The plate sits just in front of the wall, with its reflectors 59 mm forward of station zero. The side folds follow the entry grade below the coping, around the 320 mm wall. From the through road the existing promenade fence partly screens the seaward reflector. Each placement contributes one round fixture at its seat. Continuous wall contact belongs to Motion.

## Verification

The Linux test lane discovers `tests/check-forksigns.sh`. It checks empty and synthetic maps, dimensions, mesh validity, raised artwork, UV orientation, solid backs, rib profiles, both wall seats, post paving and clearances against the mapped road segments. Rays through the actual road and signs check the approach at 3188, an intermediate view near Q_12780 and the landward plate at 3196, after the island post has passed. The existing Abraj drive checks fixture acceptance and the turn. The signs, fixtures, splitter and roads checks cover placement, collisions, traffic and the fixed comparison views.
