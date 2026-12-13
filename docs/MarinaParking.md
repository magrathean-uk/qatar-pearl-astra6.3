# Marina Drive court parking

Sixteen parked cars stand in the 49 measured stalls of the northern Marina Drive residential court. Before this change both rows were bare.

## What is placed

The plan lives in `src/MarinaParking.hpp` and is header only. Each booking names a stall from `pearl::marinacourt::bays(map)` (west north 0-9, west south 10-22, east north 23-33, east south 34-48), a Motion car style, whether the car was backed in, a lateral offset, the gap at the lawn end of the stall and a small heading skew. `placements(map)` turns this into world poses. It returns nothing when the survey guard rejects the map, so a changed or moved court gets no cars.

The registered aerial (`survey/lanes17/marinaCourt21.jpg`) shows the east rows much busier than the west, a cluster at the north end of the east row and a few cars at the south end of the east-south row. The plan follows it: 5 cars west (3 north, a pair in the south row), 11 east (6 north, 5 south). The stalls beside the two link cuts (9, 10, 33, 34) and the four row ends (0, 22, 23, 48) stay empty so the link mouths and the ends of the loop read as open.

Styles: six Land Cruisers, four full-size SUVs, one pickup, one crossover, two saloons, one luxury saloon and one hatch (12 of 16 SUV-type). Four are backed in. Lateral offsets are within 12 cm, skews within 0.7 degrees, and nose-in cars stand 7 to 45 cm short of the lawn kerb. Paint comes from the ordinary Vehicles seed. I picked offsets that give 10 white or pearl, 3 silver, 1 grey, 1 black and 1 navy.

## Motion integration

`Motion::Impl::buildParked` adds the plan through the usual `addParked` call (road clearance, solids, overlap against every other parked body, collision OBB and grid), then sets the pose height to the court's +16 mm plane. No bay footing is used because Motion's generic surface model sees bare land here (-105 mm). The block runs after the ordinary map pass and refit, before the Marsa forecourt Cruiser and the St Regis valet cars. Every pre-existing car keeps its pose, id and order apart from the 16-place shift of those two later sites. Their tests match by position and stay green.

No mesh, shader or Vehicles change. Each car is three ordinary parked instances (body, trim with wheels, far LOD).

## Measured (Linux, `bash tests/check-marinaparking.sh`)

- 16 cars, 3711 to 3727 parked in total. Renumbering the loop or moving one node by 20 cm drops all 16 and leaves every other car identical.
- Stall fit: at least 0.262 m of side margin and 0.070 m of end margin from body corners to the stall edges. Tyre contact patches are at least 0.395 m inside the stall sides. All 128 Vehicles and Motion tyre patches stand on `Ground::Paved` at +16 mm (1 mm tolerance) in the real `TerrainField`.
- Closest gap between bodies is 0.593 m, and no other parked car is nearby. Body corners stay 4.07 m from the carriageway edge of all four court roads. An LC300 footprint swept along every lane centre keeps 4.63 m clear. The nearest hydrant is more than 100 m away (none mapped in the court, StreetLife's two on Street 201).
- Collisions: driving the player along a row into a parked body registers a hit after 0.5-3.5 m in both trials.
- Instances: exactly three per car at the published pose, no extra mesh compared with the city without the court.

## Caveats

`tests/BaysTest.cpp` audits wheels against a map-only surface model with no court plane. Unpatched, it reports the 16 cars as floating 12 cm. It needs the same exemption it already gives the St Regis apron. That patch is in the job result (`BaysTest-court.patch`). With it, `check-bays` passes (3727 cars, 0 off surface).
