# Al Qassar resorts across the bay

The three tallest blocks immediately across Al Qassar bay from The Pearl came
through the far coast bake as flat grey walls. They are real resorts, so the
private `src/AlQassar.hpp` gives them recognisable silhouettes and facade
rhythms inside the same far coast tile mesh. Everything else in
[the far coast](FarCoast.md) is unchanged.

| Way | Building | Survey match (world centroid, seed, height) |
| --- | --- | --- |
| 490138681 | The St. Regis Doha | −2016.2, 2182.4, seed 87, 70 m |
| 490138675 | Al Gassar Resort, twin block | −2214.0, 2178.7, seed 93, 60 m |
| 490138668 | Al Gassar Resort, round tower | −2335.0, 2181.0, seed 66, 60 m |

A patch is replaced only when seed, tagged height and outline centroid (within
8 m) all match, so a rebuilt CoastData that moves or drops a footprint falls
back to the ordinary infill block. No CoastData, interface or renderer change.

## What was modelled

References: the St. Regis factsheet photo
(`survey/alqassar/exterior.jpg`), the CGIS overhead
(`survey/udc12/georef/qassar.jpg`) and the rc12mac `bay13` captures.

* **St. Regis.** Warm sandy cream walls on the surveyed U plan. The two
  seaward (east) wing ends rise as heads to 73.5 m with dark latticed domes
  to 80 m, overhanging the outline by 0.6 m. The body roof is 68 m, within the
  existing infill height check. Dark round-headed ground floor arches, a
  string course at about two thirds height, tall paired window columns and a
  row of arched top floor windows. A broken parapet runs every three bays.
* **Al Gassar twin block.** Body roof 53 m. Four corner pavilions with hipped
  roofs reach the tagged 60 m, as in the overhead. Two window rows split by a
  course, arched top row, arcaded ground floor and broken parapet.
* **Al Gassar round tower.** Roof 54 m under a shallow ribbed crown dome to
  the tagged 60 m. Two window rows, a course and arcaded base.

The scale is set for 1 to 3 km. Paired windows read as one dark column on a
9 m bay (6.8 m on the round tower), so the facade gives large tonal stripes
rather than a sub-pixel grid. Walls facing The Pearl (facing within about 80°
of the direction to −900, 900) get 0.55 m recessed window columns with four
reveals, round arches and arched top windows. Walls turned away keep flat
window stripes and a plain podium. Facades hidden inside the heads and
pavilions are clipped out. Pavilion walls that sit wholly over the block start
at its roof. All detail is coplanar-free: openings are cut from the wall, not
laid on it.

## Budget

Linux (GCC 13.3), `tests/check-farhotel.sh`:

| | Triangles |
| --- | --- |
| St. Regis | 1,951 |
| Al Gassar twin | 1,456 |
| Al Gassar round | 493 |
| Far coast total | 60,107 (was 56,421) |

The far coast went from 5.48 MiB to 5.89 MiB of raw vertices and indices,
under the 6 MiB cap. Tile count, culling band and batches are unchanged: the
detail is part of the existing tile mesh and uses only Stucco, Stone, Metal,
Tile and Concrete.

## Checks

`tests/check-farhotel.sh` builds terrain on the shipped map and checks that
the three footprints are matched, each resort's triangle count (400 to 2,200),
no vertex more than 1 m outside its surveyed outline, nothing below the far
grade, dark windows and arches present, at least 90 % warm cream wall
vertices, the St. Regis domes at the east end above the tagged height and
below 82 m with the back block at 67.2 to 70 m, Al Gassar crowns within the
tagged height, `Geo::validate` on every coast tile and the far coast under
6 MiB. `tests/check-farcoast.sh` and `tests/check-terrain.sh` pass unchanged.

The Metal A/B of the bay views (`bay`, `qass`, `qass2`, `alsea`, `quay`) is
left to the lead.
