# Via Marsa Arabia passage floor

The two routes through the west arch share a single tiled opening. `buildRoads` and `RoadFootprint` pick it up from the paired span, the two Via Marsa Arabia ways and their short connecting arc on the Street 110 roundabout. No caller changes are needed.

## Survey and interpretation

Stations follow [the bridge datum](MarsaSpan.md), increasing towards the hotel. The inlay mirrors across d = 0. The wider shoulder is on the south side because the mapped traffic lanes sit off centre.

The supplied entry18 road projection combines 47 camera positions. I used the luminance and local contrast in `inlay.png` and `paving_metrics.npz` with the film from Q_5032 to Q_5074. The first ribbon bay is clearest on the south side. Traffic hides much of the opposite half. Reflections near the bridge also obscure the joints. The cuts reproduce the visible crossings and use symmetry to complete the obscured sections.

| Station in metres | Treatment |
| --- | --- |
| −38.60 to −35.30 | Both roundabout exits meet the red threshold. A charcoal course crosses it between −37.68 and −37.06. |
| −35.30 to −32.00 | Six yellow tapers face each direction. The raised table is visible in Q_5041 to Q_5053. Its 26 mm relief is an estimate. Each taper sits 10 mm above its own sloping asphalt face. |
| −31.40 to −20.37 | Interlocking pale stone ribbons in charcoal tile. The first crossing and paired loops follow the brighter side of the projection. |
| −20.37 to −18.97 | The 1.40 m dark course contains twelve jade lights. Their measured centreline is −19.67 m. Absolute offsets are 0.45, 1.35, 2.23, 3.10, 3.98 and 4.75 m on both sides. |
| −18.97 to −12.63 | A mitred octagonal border surrounds the eight-point star, centred at −15.80 m. |
| −12.63 to −1.80 | The second set of ribbons uses the same transverse cuts with separate longitudinal positions. It meets the existing bridge pavers. |

## Road contact and rendering

`MarsaPaving.hpp` is private to `Roads.cpp`. The original chain numbers, traffic routes and height queries remain intact. The two street mouths now terminate on a common section. The outer edge of the short ring arc and its two straight corner edges bound a triangular fillet. These surfaces also enter the coverage grid. The generic approach strips, median, give-way paint and old west apron are omitted at source. The east apron and all span stations stay as before.

The stone lies at y = 0. The same tile UVs run through the field and inlay, with the existing Tile material providing the joints and polished finish. Adjacent faces partition the surface. Each fitted socket replaces a cut of the crossing stone. The steel rim is flush and the 152 mm lens has an estimated 11 mm crown. Lamp supplies the steady jade colour. The far mesh retains the surveyed pattern, road width and profile, omitting individual sockets and the alternating small ramp courses. Only the outer walk rises to the bridge, reaching 140 mm under the last return signal.

## Portable check

Run `bash tests/check-marsapaving.sh` in the staged Linux checkout with the real map. It measures the projected area and surface cover at both detail levels, samples the pattern, casts sightlines to each lens, checks the ramp paint and probes the LC300 eye and all four tyre treads. It also drives J to the hotel and follows the return lane back to the circle. The adjacent portal test checks signal support with the district and landmark geometry present. Final texture filtering, brightness and reflections depend on the integrated Metal renderer.
