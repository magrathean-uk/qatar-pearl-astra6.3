# Flat asphalt in the Medina yellow box

The junction of Pearl Boulevard, Street 181 and Hayr Al Khirregana is flat asphalt across the whole yellow box. The levelled domeDrive25 frames Q_8628, Q_8640 and Q_8652 and the 27-frame junction26 plan show no island, kerb or drain inside it. The roads layer still built the kerbs, walks and gutters of the secondary links 859076961, 1302828875, 1302828876, 1302828877 and 1083260461 between the two carriageways. Their ribbons also left a hole along the seam between turn lanes and stacked asphalt pads, and the box paint clipped around all of it.

## Fix

`src/MedinaClear.hpp` runs once in `Builder::finish`, after every surface is built and before `medinabox::paint` and the paint drape. It uses the measured box outline from `MedinaBox.hpp` in the same u,v plan frame.

1. Twelve one-way roads must match their mapped lane counts and smallCross26 endpoints within 0.12 m. Otherwise nothing changes. The list leaves out 1299946895 and 859076964, the two runs the MedinaBox controls rename, so those controls still compare identical surfaces.
2. In the detail and decal sinks, every kerb, walk, cover and gutter triangle with all corners inside the outline (1 mm tolerance) is removed. Vertical kerb faces are tested by their corners. A raised triangle that crosses the outline stays whole and is counted in the build note.
3. Ground asphalt inside the outline is removed. Triangles that cross the outline keep their outer part, with every vertex attribute interpolated, so the carriageway outside is unchanged in place.
4. One flat asphalt layer at y = 0 covers the outline on a 2 m grid starting at its west and north edges, with the usual `asphaltTint` and 0.25 UV scale. The grid lines stay at least 0.2 m from the outline, so no sliver sits under the paint edge. Thin pieces are kept rather than dropped by `T()`.

White markings stay and are re-seated on the new surface by the drape. The box then paints on clean asphalt and is no longer clipped. There is no barrier in the area, no new batch, public API, map edit or driving change. Nothing is raised, so headlights are not occluded.

## Hostman Linux measurements

`bash tests/check-medinaclear.sh` builds the roads twice: with the clear, and with 1302828876 renamed as a control, which leaves the old surface. It samples a 5 cm grid 2 cm inside the outline (179,379 points).

| Inside the outline | Control | Cleared |
| --- | ---: | ---: |
| Samples with no asphalt | 4,611 | 0 |
| Samples on stacked asphalt | 11,660 | 0 |
| Samples under a raised surface | 5,704 | 0 |
| Highest raised surface | 0.154 m | none |
| Kerb, walk and gutter triangles | 448 | 0 |
| Barriers | 0 | 0 |
| White mark triangles, unsupported | 72, 0 | 72, 0 |
| Gold paint | 56.116 m² | 57.786 m² |

Sections at u = 0, 8 and 12 m and at v = −14, −10 and −4 m had 0.12 to 0.15 m kerbs before and none after. The build note reads 444 raised and 4 gutter triangles removed, 509 asphalt triangles replaced (188 clipped), 464 flat triangles over 449.295 m² and 1 raised triangle touching the outline, which stays outside the travel area.

Away from the outline's bounds, 1,582,789 uploaded triangles are bit-identical to the control, none are lost and the only new ones are 34 outer pieces of 509 clipped carriageway triangles. Roads total 102,282,372 bytes (97.544 MiB of 98 MiB), 12,504 bytes less than the control. `tests/check-medinabox.sh` still passes with the clear: 71,910 samples at 10 mm lift, no clashes, nearest footway 2.470 m.

The checks need the one-line hook in `Roads.cpp` (include and call); without it the registration check fails. Native camera comparison stays with the lead.
