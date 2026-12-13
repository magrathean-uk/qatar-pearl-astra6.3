# Corso Venezia sun

From Teatro Palazzo 4, look south towards the fork ahead of Qanat Quartier Drive. The gold disc stands between the two one-way returns. The left return carries vehicles towards the camera. The right one leads away.

## Registration and proportions

Film 02 at 1175 s gives about 470 pixels across the coping, 381 across the outer arch and 78 across the roundel including its pale rim. The next close view shows the set-back feet, the light inner band of the arch and the clipped hedge. The front panel appears blank. Film 22 has a vehicle across the sight line, so the rear repeats the front mouldings and gold finish as an estimate.

| Feature | Model measurement |
| --- | ---: |
| Coping | 8.70 m wide, 1.54 m deep |
| Outer arch | 7.09 m across |
| Roundel | 1.448 m outside, 1.340 m gold |
| Disc centre | 2.764 m above road datum |
| Crown | 4.389 m above road datum, about 4.24 m above paving |
| Hedge top | About 0.51 m above paving |

The wall centre is at x −636.70, z −574.50. This places the sun on the continuation of the straight Corso approach, 1.10 m east and 0.10 m north of the initial estimate. The wall follows the chord between the mapped junctions on Qanat Quartier Drive, at −3.37° yaw. The west edge of the return constrains the fit. The hedge and plinth extend down to y −0.135 m because the paved margins sit above the lower ground in the centre.

The map has no separate way for the monument. The private builder in `src/VeneziaSun.hpp` checks all survey stations and road sections for the approach (256498987), east and west returns (256499012 and 256499027) and cross street (256498977). It also checks the closed land ring 13 and coverage of the site. Missing, cropped, displaced or duplicate inputs suppress the whole assembly, including contacts. Recheck registration after map changes.

## Construction

The cap, bevelled panel and feet use mitred sections. The projecting hood and recessed arch courses share a circle centre. Both gold faces have a shallow convex profile, rolled lip, dark reveal and rounded cream bead. The disc seats into both the coping and the underside of the arch. The clipped bed uses the existing [hedge material](Hedge.md).

`buildLandmarks` adds two static placements with a distance change at 105 m and a cut-off at 540 m. The near mesh has 11,052 triangles. The far mesh retains the openings and both faces in 1,573 triangles. Together they add 688,668 bytes of vertices and indices. Eight [contact faces](BarrierContact.md) follow the chamfered body, leaving the planting soft. No public interface, texture or shader changes are needed.

## Portable checks

Run `bash tests/check-veneziasun.sh` on Linux from the repository root. It loads `assets/pearl.map`, tests registration failures and compares the real Landmarks build with a control missing only the east return. It checks both mesh bands and five projected silhouettes, measures ground and road clearance from built triangles, drives both turns with Motion and checks front and rear plinth contact.

Set `VENEZIA_SUN_NEIGHBOURS=1` to add Districts, Landscape, StreetLife and their fixture contacts. Set `VENEZIA_SUN_VIEWS` to a directory for PPMs. With both options the check also writes matching overhead and approach views for the discBase22 w1 and w4 cameras. These are CPU geometry previews without the native materials, shadows or exposure. Run `bash tests/check-landmarks.sh` for the wider scene checks.

On the supplied map the frontal preview measures 477 pixels across the coping, 388 across the arch and 79 across the rim. The planted bed and stonework leave at least 0.86 m to the asphalt and 0.62 m to the exposed kerb. These are conservative horizontal separations between projected triangles. Footway end plates that run down below street level form part of the ground under the planting.
