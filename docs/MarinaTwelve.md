# Porto Arabia Tower 12 from Corso Venezia

The pink apartment tower stands behind the gold disc on the drive south. The private fitter in `src/MarinaTwelve.hpp` recognises OSM way 548166246 by its four surveyed corners (25 mm tolerance), unique plot, name, building type, level count and height. A rotated or reversed ring describes the same site. A changed or split plot takes the normal Porto path. Only the north-facing podium and shaft wall use this fit. The map, circulation, approaches, shops on the quay, other three elevations and original quay crest stay in place.

## Evidence and estimates

The rectified Q_8484 and Q_8494 views show the pink piers and ivory bands, the stagger between the lower arches and the wing cornices, and daylight through the lantern. In corrected Q_7040 the four pairs of lights run near image columns 495, 599, 633 and 737. The two deep openings lie between those ranks. Q_6978 shows the crown from beyond the bridge.

I checked film 02 at 1162 s for the outer fanlights, braces, stepped eaves, open colonnade and pin. At 1173 to 1175.6 s the closer view separates the round pale inserts from their square recesses and resolves the narrow rails. Four floors sit under the centre arches. The podium has a single arched balcony on the left and two short arches under a small roof on the right. Three tall glazed bays are visible behind the disc.

The earlier native Q_8490 and Q_6978 frames and tower profiles a1 and a4 hide the lantern behind the roof. Q_8476, Q_7038, a0, a2 and a6 show the earlier square dark slots, shop arcade and balcony spacing. Profile a13 is the opposite view from the water. I kept the quay lantern and added a separate open street lantern. The street films establish the street end only. The retained quay crest is an assumption from the earlier model.

| Feature | Model |
| --- | --- |
| Surveyed plot | Four original corners, 25 levels, 110 m to the pin |
| Existing structural levels | Podium at 16.71 m, attic at 89.17 m, roof at 96.80 m |
| Street elevation | 19 stacked decks in each side opening, four decks under the central arches |
| Main balconies | About 5.24 m clear, sliding doors 1.51 m behind the slab edge |
| Paired windows | About 1.63 m total width with a dark vertical division, set 265 mm into the surround |
| Street lantern | Axis 6.52 m inside the plot edge, eight pale columns, 4.49 m opening below the dome cornice |

The dimensions of the relief, colours and hidden surfaces are estimates. The method keeps the original surveyed plan and height. The meshes contain masonry returns and soffits, inset Glass, Stone and Metal surfaces, turned balusters and a domed roof. No image data ships with the tower.

## Integration and checks

`buildDistricts` remains the only call. Repeated spandrels, balconies, circular stones, arches and brackets share meshes. All four placement bands use common bounds and the existing 46, 215, 938 and 16,000 m limits. The longer views simplify the rail profiles and retain the openings, projecting piers and inset glass.

On Linux run `bash tests/check-marinatwelve.sh`. An optional output directory saves six CPU projections of the isolated tower. These help check the geometry. They omit the Metal lighting and the rest of the street. With the original narrow native Q_6978 lens the top of the dome falls outside the frame. Q_8490 shows the full cap and pin.

The focused test uses the transformed indexed triangles. It checks first hits through the arches, inside the recesses and across the balcony rails in five distance samples, then uses the actual distance to each mesh for six driver views. It also compares the quay against the generic version, rejects changed inputs and checks the full district storage difference after mesh reuse. The existing marina, district reuse and district scripts cover the plot envelope, all 31 towers, exact mesh reuse, placement continuity and viewing budgets.

The Linux comparison on 13 December 2026 measured 107,719,776 mesh bytes before and 108,188,544 after, an increase of 468,768 bytes (457.8 KiB) plus 558 placements. The 80 starting views peaked at 699,211 opaque triangles and 799 batches. The gate and Corso Venezia routes peaked at 632,235 triangles. The unchanged marina check passed 236 projected elevations. These figures cover this change in isolation.
