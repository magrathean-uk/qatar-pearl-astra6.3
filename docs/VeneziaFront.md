# Corso Venezia at the Nobili link

Driving south on 256498987, Teatro Palazzo 4 is on the right and Nobili Palazzo 1 is on the left. Compare the approach in Film 22 at Q_8460 and Q_8465, then the view underneath at Q_8471, Q_8474 and Q_8476. Q_8479 to Q_8507 show the service bays, the entrance arch and the grille pattern close to the car. Film 02 at Q_1164, Q_1171, Q_1175 and Q_1178 and the corrected Q_6978 to Q_7034 sequence give a second view of the returns, balcony rails and colours. No film frames ship with the simulator.

## Registration

The private fitter checks the unique building way, name, type, height, level count and every vertex of the six- or seventeen-point ring within 25 mm. Either palace can be built alone. A cropped or displaced wing falls back to the district generator. The other Nobili building, 772099140, has the same name and shares a long wall. It keeps its original geometry.

The [crossing](NobiliLink.md) still owns the span and both bearings. The west support overlaps the last part of the street wall and the east end meets the oblique yellow plinth. No street furniture, vegetation, road, collision shape or driving route changes.

| Elevation | Placement in metres |
| --- | --- |
| Teatro 4, 912649427 | From the south-east corner (−647.28, −599.85) north along edge 2. The [existing service door and two garages](ParkingDoor.md) keep the six-bay spacing, 3.888 m ground datum and original recesses. Two openings with low yellow sills occupy the final bay. |
| Teatro upper return | Project the courtyard corner (−666.72, −624.88) onto the street edge. The ice-blue return has two screened rows, then three groups of three lights over the 10.30 m terrace. The two outer groups have ivory balusters and iron attic rails. The top cornice is at 19.96 m. |
| Nobili 1, 772373819 | From the north-west corner (−627.70, −657.46) south along edge 16. Seventeen divisions run under a white band at 5.86 m. Four adjacent screens and one separate screen sit above the service openings. The blue storey carries five green hoods below the open balconies at 8.91 m. |

The video establishes the visible grouping, colours and layering. The exact heights, internal depths, terrace plan and hidden returns are estimates fitted to the map. Teatro's upper silhouette follows the visible rows. The map height remains 18 m for other systems. The coloured panels below the canvas omit the photographic advertisements. The garage interiors have closed backs.

## Construction and checks

`buildDistricts` retains the shared palazzo, canal and parking kits. The near grille has 77 pierced octagons with bevelled edges and a separate recessed backing. A lighter diagonal grille takes over at 42 m. At 98 m the small pieces become simpler frames, fanlights and open rail outlines. The plaster, cut openings, terrace and roof stay in the permanent shell.

Run `bash tests/check-veneziafront.sh` on Linux. The test rebuilds the two buildings, rejects changed outlines and duplicates, probes first visible surfaces across four viewing bands and measures the full district storage delta against a control with the same footprints and Palazzo classification. The existing district, parking door and Nobili link scripts cover the camera budget, oblique garage sight lines and crossing clearance.

Set `VENEZIA_VIEW_DIR` to a directory to write eight optional CPU views including both buildings and the crossing. Q_6978 and Q_7014 use the supplied native camera poses. The views omit the rest of the city, foliage, road meshes, textures and Metal lighting. The high Teatro corner appears farther right than in Film 02 with this camera fit. The street edge and garage centres remain on their mapped line.

On Linux the district meshes occupied 107,173,944 bytes with the original fronts and 107,719,776 with the fitted pair. Both figures include mesh reuse, giving a net increase of 545,832 bytes. The 80 district views peaked at 698,799 triangles and 787 batches. The garage centre remained at (−648.114, −624.181) and the crossing retained 4.00663 m minimum clearance over the road in both bands.
