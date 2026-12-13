# Parked tyre and body clearance

The first [bay pass](Bays.md) reserves the usual occupants. A second pass checks each mapped booking using the front overhang, wheelbase and track of its model. The four original inset samples remain as an additional limit. Motion can link without Vehicles, so the private offsets in `ParkingSupport.hpp` are checked against all 32 wheel centres in the mesh builder.

## Which edges matter

* The driving line rounds bends. Roads follows the survey and joins service arms with kerb returns. The parking pass covers the outside of rounded aisle bends and builds local quadratic returns from the adjoining widths, shared cuts and approach bearings. A pavement tapers to meet the next arm.
* A tyre close to the plot boundary can miss the pavers even when all four original samples fit. The actual patch must agree with the candidate height within 20 mm. At the Hilton, Terrain also draws 30 cm of raised coping along the mapped pool edge at ground level. The pool interior still has a usable garage slab.
* On Street 201 the west parapet projects 32 cm past the footway. Inside garage 155286893 the ground floor of Porto Arabia Tower 31 (1053404362) has 1.76 m deep reveals. Check the full vehicle rectangle against those strips with 1 cm clearance. The rest of the deck under the tower remains available at −35 mm.

All added geometry is temporary and computed from the map. The renderer and the driving graph have no new work. Candidate selection keeps the original yaw and tries the original model first, then successively shorter models. It searches in 5 cm steps by distance, within the original longitudinal allowance and 2.6 m bay width. The other bookings, including the hotel apron, stay reserved throughout. Every alternative passes the original lane, outline, path, planting, solid, neighbour and footing checks. The parked collision grid follows the accepted poses.

## Full-map regression

Run `bash tests/check-parkingsupport.sh` with the source tree and `assets/pearl.map`. Only the test builds near-detail Terrain, Roads, Landmarks and Districts, one layer at a time. It projects the actual wheel contacts onto the highest eligible triangles below the 55 cm probe height. Two inset boxes per car test the lower body and cabin against triangles using separating axes. Local count floors protect the garage and outdoor rows. These boxes test substantial intrusions and do not represent mirrors or every trim surface.

| Measurement | Before | After |
| --- | ---: | ---: |
| Parked cars | 3,713 | 3,710 |
| Supported tyres | 14,852 | 14,840 |
| Tyres over 20 mm from surface | 40 | 0 |
| Worst absolute difference | 174.437 mm | 17.000 mm |
| Intersecting inset boxes | 12 | 0 |
| Cars across 14 garages | 2,243 | 2,242 |
| Cars inside Tower 31 outline | 74 | 73 |
| Hilton garage cars | 141 | 141 |

The tyre faults comprised 18 kerb, one pavement, one asphalt, four lot boundary, nine tower and seven pool coping contacts. The 12 box hits were one at the parapet and 11 at the tower. Together they affected 37 cars. The search retained 34 of them, with three shorter models. One further booking moved 5 cm clear of a marginal kerb. The other 3,675 placements stayed identical.

Three isolated spaces have no acceptable fit on this grid.

| Plot | Original centre X, Z in metres | Limiting geometry |
| --- | --- | --- |
| 1034551143 | −339.54, −895.80 | The shortest hatch cannot clear the west parapet and the parallel drive together. |
| 1035355875 | −2588.07, −464.45 | The outer corner of the aisle still reaches a tyre at the edge of the search. |
| 155286893 | −662.18, 688.32 | The wall runs along the bay. More than a metre of lateral clearance is missing even for the hatch. |

Recheck after changes to Road or District geometry, Terrain coping, the map or vehicle dimensions. The local edge model approximates the mesh. The triangle survey is the independent check.
