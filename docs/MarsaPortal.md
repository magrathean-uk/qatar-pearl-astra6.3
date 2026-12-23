# Via Marsa Arabia passage

The two one-way drives share an opening underneath building 489870262. The Street 110 face has three patterned fanlights, a cedar screen and a recessed restaurant gallery. From the bridge the same striped horseshoe frames a grid of dark glazing. The south lantern changes sides when the car turns round.

## Site and proportions

The bridge survey starts at world `(-929.09, 0, -29.49)`. Positive chainage follows the normalised vector `(.949, 0, .315)`. The gate plan uses the extreme stations of the mapped footprint, about −36.06 and −5.39 m, and the two intact quay edges. The street arch projects to about −31.25 m and the bridge arch to −6.77 m. The wall lamps stand proud of the street face, near −36.8 m. The measured road edges reach 6.36 m right and 4.94 m left of the axis. The paving, railings and colonnade therefore sit 0.66 m to the right of the centred superstructure.

| Feature | Model dimensions in metres |
| --- | --- |
| Outer and inner crowns | 22.2 and 19.8 above street datum |
| Horseshoe springers | About 12.8 across, at 7.0 |
| Sconce centres | 20.72 apart at 4.45 |
| Restaurant lettering | 11.75 above the road |
| Timber underside | 5.36 above street datum |
| Parapet, dome and south lantern | 25.21, 28.93 and 31.79 |

I used the local Street 110 aerial, P_0826 to P_0847, the Q_4971 to Q_5074 approach and the station measurements in `portalNumbers17.txt`. P_0835 and Q_5010 show the arch and upper gallery. P_0840, Q_5042 and Q_5050 establish the beam spacing, iron profiles and paired outriggers. The bridge-facing glazing follows `porto9/v01-1812.jpg`. The carving, colour, glazing divisions, dome profile and side shops are visual estimates. The small gilt ornaments replace the photographed brands. All surfaces use existing materials.

## Integration

`buildDistricts` selects the private C++ kit in `MarsaPortal.hpp`. A missing, split, moved or incompatible footprint leaves the standard district builder in charge. The fitter accepts reversed winding and a different start vertex. Only the short returns of 489870261 and 489870263 tuck behind the new splayed wings. This also moves the projecting arcade of the south return clear of the outbound lane. The signed Sadaf bay moves to the south promenade beside Dallah. All 38 fascia and 12 blade fittings remain.

The two archivolts, timber balconies, side loggias, quay doors and forged panels share meshes across placements. The main variants use the district builder's common bounds and change at 112 and 319 m. The forged panels, ceiling detail and fine tower work drop out at 87, 144 and 180 m. The roof, opening, piers and screen backing remain at distance. No shared API, road, driving, graphics or map changes are required.

The mapped outline runs up to 7 m behind the shops on the north side. The builder supplies contact for both railings, the shop fronts and the five plinths on each side. The railings are 0.58 m or more from the edge of the mapped lanes. The gap at the crosswalk stays open.

## Camera checks

These are world metres and degrees in the native capture convention. The survey poses use `--haze --sun -.68 .268 .69`. The last two rows look back from the bridge.

| View | x, y, z | Yaw, pitch, vertical FOV |
| --- | --- | --- |
| Q_4971 | −1111.673, 1.50, −86.036 | 109.569, 4.730, 25.471 |
| Q_5010 / P_0835 | −1033.552, 1.32, −59.953 | 107.839, 5.290, 25.471 |
| Q_5041 | −984.237, 1.17, −43.650 | 104.769, 5.140, 25.471 |
| Q_5052 | −969.398, 1.25, −39.853 | 105.099, 6.090, 25.471 |
| Wider view under the beams | −958.771, 1.38, −36.569 | 107.319, 5.580, 42 |
| Near bridge end | −902, 3.12, −23.2 | −71.65, 6, 41 |
| Across the water | −867.40, 5, −9.013 | −71.65, 5, 28 |

## Portable checks

`bash tests/check-marsaportal.sh` clips placed district triangles from all distance bands against the full widths of ways 150117963 and 211254571. The previous model intersects the first tested lane at ground level. Both drives now clear 5.36 m over their full 3.1 m widths plus 20 cm on each side. An 11.84 m common corridor also clears 5.36 m between stations −40 and 0. All 44 vertical probes find a roof. These measurements use y = 0 as the street datum. They exclude the final road surface and props owned by the other layers.

The isolated gate with its shops uses 3,295,632 bytes, 27 meshes and 62 placements. Counting all placed triangles in the active distance bands gives 45,300 at 52 m, 13,926 at 198 m and 2,680 at 505 m. Fourteen 4K driver views peak at 47,476 opaque triangles and 15 batches. In `check-districts.sh` the full district set uses 105,476,376 bytes, up 3,064,656. Its 80-view peak rises from 692,419 to 694,193 triangles. All 1,222 mapped building, part and skyline footprints remain represented.

An optional existing output directory passed to `check-marsaportal.sh` receives twelve 1280 × 720 PPM projections of the three buildings. They use a depth buffer and flat tints for geometry inspection. Metal lighting, atlas artwork, traffic and the surrounding landscape require a separate integrated capture.
