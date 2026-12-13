# Driving onto the St Regis apron

The fitted upper circle opens onto paving at Y 12.45 m. A driver can leave
the loop, stop under the canopy, cross it along either axis and reverse out.
The centre at X −614.44, Z 90.41 used to return ground level. The road,
hotel, paving and vehicles all use world metres, with north along negative Z.

## Footprint and contact

`ArrivalParking.hpp` supplies private geometry to Motion. It requires the
fitted Regis drive, all fourteen upper loop nodes, the lower ring anchors
and six surveyed points on the closed 33-point hotel way 876258916.
Initialising another map discards these contacts and bays.

The main apron and the narrow return beside the service road follow the
podium cut points on `regis::edges()`. The two flush arcs use the same 60
and three chords at R 16.5 m as the road. The surface includes the coloured
stone fillets, recessed doors and the paving behind the piers. A 1 mm edge
tolerance covers clipped vertices. Keep these cuts and the two outer
outlines aligned with `RegisPodium.hpp` if the architecture moves.

`regis::sample` has first call on every height query, including the sloping
lower circle and both service branches. Only the remaining points inside
the paving outlines receive the landing height. The apron supplies normal
driving grip. Occupied parking spaces remain outside the carriageway for
`onRoad` while retaining the same solid surface under all four tyres.

The player's existing collision response handles the following contacts.
An 8 m spatial grid and deck checks limit the work to nearby objects.

* The falcon and fountain islands stop the body at the inner kerb radii
  of 7.50 m above and 6.40 m below. Both kerbs are treated as non-mountable.
* The four rotated 1.55 m canopy bases, gallery buttresses, column feet,
  thirteen urn rims and raised bed use simple solid footprints. The lobby
  glass and arcade backs stop a bumper inside the reveals. The arcade
  depth is an approximation across the different shop fittings.
* The exposed edge and the retained returns stop a car leaving the deck.
  Along the service road the backing reaches down to the graded kerb.
  There is no barrier across a flush arc, gallery crossing or road mouth.

These are player contacts. Replacing the ordinary fixtures or road barriers
leaves them intact. Traffic paths, lane choices and spawn points are unchanged.

## Valet layout

The rows are inferred from video 01, especially Q_5292, Q_5296, Q_5302,
Q_5308, Q_5316, Q_5328 and Q_5340. The moving camera constrains the
positions of the walls and piers more closely than individual parked cars.
The bays leave the lobby doors and the centre of the portico clear.

| Position | Cars |
| --- | --- |
| North gallery return | One silver LC300 |
| North arcade | One dark saloon and one white LC300 |
| East wing north of the sign | Two LC300s, one dark saloon and one dark SUV |
| East wing south of the sign | Two LC300s, one silver saloon and one dark SUV |
| South return | Two angled saloons beside the canopy |

Motion appends the thirteen cars after the normal placement pass. The same
parked body dimensions, collision grid and poses feed the player contacts
and `buildParked`. Small offsets within the bays select the existing
position-based paint for both detail levels. No extra random draws, vehicle
styles, scene hooks or public interfaces are required.

## Focused Linux check

Run `bash tests/check-arrivalparking.sh` with the map. It tests the loaded
site against missing and moved landmarks, compares every prior parked pose,
builds the actual vehicles and checks tyre positions, paint, separation,
kerbs and masonry. With the separate `RegisPodium.hpp` present it also
checks the paving triangles and projected body clearance against the
podium, planting and urns. The expanded car envelopes add 16 cm per side.

The driving cases apply throttle, brakes and reverse through Motion.
They cross the flush edge, drive both canopy axes and test all four piers,
the doors, a buttress, an urn, the outer edge, the lower side of a retaining
wall, every parked bumper and eight headings into each island. The existing
motion and Regis drive checks cover the rest of the route.
