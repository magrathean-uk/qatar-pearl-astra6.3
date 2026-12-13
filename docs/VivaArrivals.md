# Viva Bahriya arrivals

The drive at Tower 17 crosses the original building line twice. A continuous recess follows the inner branch, wraps the corner and carries on beside the long return. A two-arch screen stands on the narrow strip between the through drive and the outer loop. The other towers use the same residential bays on seven tapered fronts, two cut corners and the middle section of Tower 6.

The map, service-way aerial overlays and street views locate the frontages and bends. The architecture below the first floor is an estimate. Each entrance has a bronze double door with sidelights, handles and wall lamps. Flanking windows use the residential curtain and blind panes. Stone piers, recessed frames, segmental fanlights and a continuous backed wall fill the recess behind the pavement.

## Survey

The hit counts come from the supplied siteTrips19b triangle probe restricted to these 14 ways. It traces the centre and both sides at ±0.806 m, 1.56 m above the active paths and their connectors. The last column is a separate measurement from each mapped centre line to the closest Districts geometry between 0.01 and 2.80 m above grade. It includes the raised steps, the round joins at bends and every detail level.

| Tower | Plot | Service way | Hits before | Hits after | Distance (m) |
| --- | --- | --- | ---: | ---: | ---: |
| 17 | 548158172 | 1477850899 | 39 | 0 | 1.817 |
| 17 | 548158172 | 770048369 | 46 | 0 | 3.675 |
| 17 | 548158172 | 770048370 | 5 | 0 | 4.604 |
| 17 | 548158172 | 548158171 | 15 | 0 | 3.923 |
| 7 | 1430849833 | 770048354 | 19 | 0 | 4.045 |
| 4 | 1430849836 | 770048345 | 17 | 0 | 4.108 |
| 23 | 1430849844 | 769708380 | 13 | 0 | 4.211 |
| 12 | 548158176 | 911490659 | 13 | 0 | 4.120 |
| 24 | 1430849845 | 548158158 | 12 | 0 | 3.655 |
| 13 | 548158175 | 911490655 | 7 | 0 | 4.223 |
| 8 | 1430849832 | 911754352 | 7 | 0 | 4.214 |
| 6 | 1430849834 | 770048350 | 6 | 0 | 2.150 |
| 19 | 1430849840 | 769708384 | 2 | 0 | 3.527 |
| 5 | 1430849835 | 770048348 | 2 | 0 | 3.775 |

The before and after runs used the same 27 lane paths and 25 connectors. The 4,119 rays returned 203 hits before the change and none afterwards. A separate sweep along the 1,373 path segments at all detail levels found a minimum distance of 1.817 m from the path centre, at Tower 17.

The probe groups turns by their source road. An additional pass covered 17 turns entering from other roads. All 612 rays passed, and the closest geometry across those 204 segments was 2.122 m from the path centre at Tower 6.

## Fit and verification

`VivaArrivals.hpp` is private to Districts. The fitter matches the plot ID, the two ends of its surveyed facade and a corresponding service way. It cuts whole ground bays back to the nearest retained jamb. The lintel meets the original wall at 5.27 m, with the same shading above the joint. The 4.64 m soffit closes against the inset wall. Its twin lamps come down to 4.487 m. The limestone doorstep stands at 0.167 m, above the adjoining pavement, with a granite edge where the pavement turns away. Roads still owns the public surfaces.

There are 55 bays, 11 double doors and 104 pairs of downlights. Lamp fittings simplify at 115 m and the glazing changes from residential atlas panes to glass at 215 m. Each pair of variants shares its bounds. The wall, lintel, soffit, pier shafts, steps and the open arcade at 17 keep their depth at distance. The fittings use the existing emissive Lamp material and leave the street-light grid alone.

Run `bash tests/check-vivaarrivals.sh` on the Linux stage with the real map. It checks swept road widths plus 0.24 m, four connecting turns, both mouths at 17, the return, backed glazing and light coverage at five distances. It also checks the pier feet, light supports, upper storeys, roofs, rear bays, Tower 14 and the motor showroom. The separate Motion probe runs only in a disposable copy. Neither the road network nor vehicle collision behaviour changes.

The full Districts mesh grew by 272,976 bytes, from 106,965,312 to 107,238,288. The 80-view check still peaked at 692,742 triangles. Peak batches rose from 782 to 786.
