# Covered arrivals at Porto Arabia

Seven tower podiums keep their mapped upper outline. At street level the shop wall follows the inside of each drive. The apertures stay open when the glazing changes detail and when the ceiling lights leave view.

## Survey and measurements

The labelled access sheets, the seven service aerials and the corresponding Metal views identify the outside edges and the route through each plot. The map gives the centre lines and widths. The heights, flared reveals, window spacing, colours and lighting are architectural estimates.

The hit columns count obstructions reported by the supplied siteTrips19 probe at 1.56 m on the centre and two side tracks of the active paths and connectors. The other columns give the smallest horizontal distance in metres from the mapped centre line to any Districts triangle. The first measurement includes steps from 0.025 m above grade. The second starts at 0.16 m, above the steps, and includes the column bases. Both extend to 2.86 m and include all detail levels.

| Tower | Plot | Service way | Before | After | From 0.025 m | From 0.16 m |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| 1 | 14065630 | 1053930056 | 14 | 0 | 1.695 | 2.031 |
| 1 | 14065630 | 1053930055 | 31 | 0 | 3.145 | 3.335 |
| 29 | 548166266 | 1115152789 | 26 | 0 | 3.546 | 3.558 |
| 27 | 548166264 | 1115777806 | 38 | 0 | 3.184 | 3.184 |
| 31 | 1053404362 | 155286887 | 20 | 0 | 2.701 | 2.701 |
| 6 | 496237255 | 489870256 | 18 | 0 | 1.695 | 1.719 |
| 21 | 548166250 | 1119540867 | 14 | 0 | 2.420 | 2.434 |
| 7 | 489871443 | 1053965972 | 12 | 0 | 1.695 | 2.034 |

Tower 1 has three adjoining map pieces. Its two canopies follow the outside edges across the joins. Tower 6 has a narrow open side where the drive approaches the plot edge. Tower 7 carries the drive between two rows of shops. The straight drives have raised stone thresholds with a dark inlay. On 1053930056 and 1053965972 the survey envelope is 3.50 m wide and the rendered asphalt is 2.90 m wide. The thresholds meet the outer face of the 0.24 m kerb. The columns allow the wider survey envelope plus 0.24 m on each side.

The loops at 21 and 27 turn around retained shops. At 29 the shallow island takes an open arcade. The return leg of 27 accounted for 12 of the 38 hits at the opposite arcade of Tower 28, plot 548166265. All ten arches keep their widths. Seven sit 1.40 m farther back and the two flanking bays move 0.12 m to clear the kerb. The end piers stay put.

At 31 the lane grazes the podium. A shallow soffit at 3.17 m meets garage 155286893 above its existing grille. The measured section ends 46 m along the long straight, just beyond the tower. The tower clears the full surveyed width. The garage grille still tapers inside the nominal 2.90 m half-width. The regression checks the inside driving track as well as the road centre and the nine nearby parked cars. The garage, road, map and collision model are unchanged.

## Integration and checks

`src/PortoDriveways.hpp` is private to Districts. It registers surveyed plot edges against the service ways and supplies only the replacement ground course to `marinaBase`. Unmatched walls take the usual path. Shared lobby meshes switch from atlas panes to ordinary glass at 215 m with matching bounds. The inset walls, lintels, columns and soffits remain at long range. The main ceilings are 4.52 m above the street, with fittings down to 4.316 m.

Run `bash tests/check-portodriveways.sh` on the Linux stage with the source and map. The test compares the same plots with and without their service ways, checks upper storeys, roofs, remote bays, plot containment and mesh growth, then checks the full district scene. It clips transformed triangles against the swept road and parked car footprints. It probes the fourteen mouths in both directions, the lobby fronts, permanent backs, lighting and garage shoulder at 12, 46, 215, 450, 683 and 1,200 m. The supplied Motion probe runs separately on a disposable snapshot.
