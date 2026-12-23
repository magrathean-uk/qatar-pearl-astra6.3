# Road paint seating

Markings (lane lines, zebras, give-way lines, zigzags, arrows, chevrons, stencils) are laid out in the chain frame:
centreline position, longitudinal grade, no crown, no junction pads, no vertical curvature inside a bar. The asphalt
that is actually emitted carries all of those, so flat paint quads drifted in and out of the surface: zebra bar ends on
Street 201 faded under the real grade, and the dense survey on e555e6d (denseRoad17) found 60 floating and 105 sunk
marking triangles.

`src/RoadPaint.hpp` (`pearl::roadpaint`) fixes this once, after every chunk is built and before upload
(`Builder::drapePaint` in `src/Roads.cpp`):

1. `Surface` indexes the detail asphalt (and the Marsa Malaz kerb sink's asphalt) on a 2.5 m grid, only in cells
   that hold paint.
2. `drape()` moves every RoadMark vertex in the marks and decals sinks to `kMarkY` (10 mm) above the asphalt under it.
   The surface is the one closest in height to the paint, within 0.3 m, so a mark never jumps to another deck or the
   road under a bridge; where pads are stacked within 25 mm (junction patches over strips) the top one is used.
3. A paint triangle is bisected along its longest edge while any of 12 interior and edge samples misses the 10 mm
   lift by more than 3 mm (down to 2 cm edges). Midpoints are shared between neighbours.
4. Vertices with no asphalt under them (paint lapping a kerb line) follow the mean shift of their paint neighbours.
   A triangle that would stand on edge across a real step in the asphalt gets its own corners at its highest height.

Plan shapes, widths, colours and layout are unchanged; only heights move and some triangles are split. The road
surface, kerbs, fences and the car are not touched.

## Checks

`tests/check-roadpaint.sh` (lane test, Linux) builds the city and samples every painted triangle at 15 points (corners,
edges, interior, inset 4%) against the closest detail asphalt within 0.3 m:

- zero samples floating above 30 mm or sunk below 4 mm citywide;
- the two Street 201 main-approach zebras (crossings 2621574361 at -378.0,-793.1 and 7213686202 at -315.4,-920.5),
  every sample within 3 m, zero off;
- samples with no asphalt within 0.3 m of their height: at most 3,027 (`kOffAsphalt`), so a marking left in the air or
  behind a removed road fails; those of them with asphalt 0.3 to 2 m above or below: at most `kDetached`. When either
  ceiling is passed the check lists the places by 5 m cell;
- road geometry under 98 MB.

The remaining defects are listed by 5 m cell when any appear. Results on 13 December 2026 (hostman):

| | before (e555e6d) | after |
|---|---|---|
| dense samples floating / sunk | 885 / 1587 | 0 / 0 |
| samples outside 5..15 mm | 3997 | 14 |
| Street 201 zebra samples off | 122 / 95 | 0 / 0 |
| stock RoadsTest marking lift | 8 floating, 17 sunk | 0, 0 |
| road geometry | 96.77 MB | 96.82 MB (+1046 vertices) |
| drape cost in build | - | about 210 ms |

Paint with no detail asphalt within 0.3 m of its height (3027 samples, mostly paint lapping past the asphalt edge) is
left as is apart from following its neighbours; the check holds it to that count. Surface gaps and
grade faults are a separate job.
