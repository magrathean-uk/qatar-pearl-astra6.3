# Vehicles (src/Vehicles*.cpp, src/Vehicles*.hpp)

Owner: vehicles worker. Portable C++23 (Pearl.hpp, Geo.hpp, Motion.hpp for carDims only). Check: `tests/check-vehicles.sh` (lane test).
World.hpp declares `Fleet`, `buildVehicles` and `buildParked`. `vehicles::drawVehicles` is in Vehicles.hpp.

## Integration
- Call `buildVehicles(scene, fleet)` once (it resets `fleet`), then `buildParked(scene, fleet, motion.parked())` once. A second call adds nothing (cars already in the scene are skipped by mesh and 5 cm position).
- Each frame `vehicles::drawVehicles(frame, fleet, player, motion.traffic(), cockpit, vehicles::groundOf(motion))` appends to `Frame.dynamic`. Call it before `animateStreetLife` as App.mm already does.
- Cockpit (`cockpit=true`): the player is drawn as the cabin mesh, the steering wheel and the speed readout (docs/Cockpit.md) only. The exterior LC300 body and wheels are not drawn, so there is no second player. Third person (`false`): body, trim, four wheels (+ brake lamps).
- A pose with `player.p` far away (the 1e8 hidden pose App.mm uses with a free camera) draws no player and still draws traffic.
- Optional (header Vehicles.hpp, namespace pearl::vehicles): `setPlayerBraking(bool)` lights the player's brake lamps in third person (the contract carries no brake flag for the player); `setPlayerPaint(Color)`; `setViewerDistances(lodStart, farCull)` (defaults 60 m and 450 m for moving cars).
- Eye: `vehicles::kEye = (-0.365, 1.635, 0.08)`, 54 degrees vertical. The camera must be positioned exactly as App.mm already does (eye rotated by the car's roll, pitch, yaw).

## Instance model
Tint multiplies vertex colour for every material in the shader, so paint and the rest are separate meshes:
| mesh | content | tint |
|---|---|---|
| `fleet.body[s]` | paint shell, black plastics, wheel arch trim | paint colour |
| `fleet.extra[kTrim+s]` (0..7) | glass, chrome, lamps, plates, grille, mirrors, tyre-less trim | white |
| `fleet.extra[kBrake+s]` (8..15) | bright brake lamp overlay, drawn only while braking | white |
| `fleet.extra[kParked+s]` (16..23) | trim plus four static wheels (parked cars: 2 instances) | white |
| `fleet.extra[kLod+s]` (24..31) | single low-poly mesh for distance (about 1/5 of the body) | paint colour |
| `fleet.extra[kTaxiSign]` (32) | roof sign | white |
| `fleet.extra[kDigit..kNeedle]` (33..46) | digits 0 to 9, letters P, R and D, needle of the speed dial, drawn in the cockpit only | white |
| `fleet.wheels[s]` | one wheel, axle on x, outer face +x, left wheels drawn with yaw+pi | white |
| `fleet.cabin` | LC300 interior, lowered hood, wings, A-pillars, seats, door cards, mirrors; no glass at all | player paint |
| `fleet.steering` | steering wheel at origin, axis +z towards the driver | white |
Moving cars: within 60 m body + trim + 4 wheels (+ brake + taxi sign), beyond that one LOD instance, beyond 450 m nothing. Wheels: front yaw = car yaw + `steer`, pitch = -spin (right) / +spin (left), position follows the body pose (roll, pitch, yaw). `src/WheelRadius.hpp` holds the tyre radius of every style: the models are built to it and Motion divides the distance driven by it, so the wheels of each style roll without sliding (`bash tests/check-wheelroll.sh`). Parked cars: body+trim within 110 m, LOD 110 to 420 m, partitioned bands so each car draws exactly once.
Body lean: a pose without roll gets `steer * speed * 0.0035` (max 0.04 rad) so traffic leans in turns.
The renderer derives traffic paint and taxi markings from the stable vehicle ID that Motion supplies. Anonymous inputs with zero IDs use a short-lived nearest-position track. This keeps colours consistent on rewinds and independent camera captures.
Paint mix: LC300 70% white/pearl, vans 80% white, other SUV and pickups 55-60% white, sedans 25-30% white with silver, grey, black, blue, maroon and red, luxury mostly black. Style 0 is a Karwa-turquoise taxi with a roof sign about 11% of the time. About 130-170 distinct shades per style.

## Cockpit sightline (measured by `tests/VehiclesTest.cpp` with a software render of the cabin)
- Hood lip (top silhouette) at 0.822 of frame height, dash edge at 0.894 (approved mock 0.82 and 0.88 measured on its top panel). Cabin covers 17% of the frame, nothing opaque above 78% of the height except the left A-pillar wedge in the lowest 17% of columns.
- Hood: lip 0.969 m high at z = -1.92 falling away, so the grazing sight line is 18.2 degrees below the horizon; dash crest 1.372 m at z = -0.60 (21.2 degrees); steering rim top about 1.355 m (24.7 degrees), as measured from the mock.
- The cabin hood is deliberately lower and shorter than the exterior LC300 hood (lip 1.0 m at the nose); the exterior is only drawn in third person.
- Windscreen header at z -0.5, y 1.965 projects above the frame top; the windscreen has no glass (the renderer's Glass is opaque).
- Looking round: left/right door cards, B pillars, seats, console, rear bench, rear wall and headliner are all present; the side and rear windows are open (no glass) so the world is visible.
- Left door mirror and right mirror sit outside the window openings.

## Exterior
Section lofts (`VehiclesLoft.hpp`, PCHIP profiles per style) for the lower body (hood crease, shoulder, cladding) and a greenhouse loft with glass, pillars, roof rails and sunroof. Wheel arches are cut out of the side wall with a wheel-house tunnel, annulus trim and a back wall. LC300: big chrome slatted grille, LED style lamps with projector lenses, bumper vents and fog lamps, skid plate, raised rear spoiler, roof antenna fin, door shut lines, chrome handles, 10 spoke 20 inch wheels. Plates have a maroon strip (Sign material, UV inside [0,1]). About 5,000 triangles per body, 11.6 MB for the whole fleet (65 meshes, 195k triangles).
Styles follow Motion's `carDims` footprints exactly (checked against the mesh extents): 0 sedan, 1 LC300, 2 van, 3 compact crossover, 4 full-size SUV, 5 hatch, 6 pickup (bed built from boxes), 7 luxury sedan.

## Conventions and caveats
- Roll sign: `Pose.roll` (Motion.hpp, right side down) is passed unchanged as `Instance.roll` and as the cockpit roll, exactly as App.mm passes it to `Camera.roll`, so the cabin stays rigid with the camera. The renderer's basis lifts the right side for positive roll, which disagrees with the Motion comment; if that is fixed it is fixed for camera, cabin and wheels together (wheel positions use the same basis as the renderer).
- Wheels ignore body roll for their own orientation (their pitch carries the spin); only their position rolls with the body.
- Materials used: Paint, Glass, Chrome, Lamp, Tyre, Metal, Interior, Cloth, Sign (plates). No Plate material exists in Pearl.hpp.
- Lamp is emissive in the shader: tail lamps are dull red, the brake overlay is bright red, headlamps have a small pale daytime strip.
- `VehiclesView.hpp` and `tests/VehiclesView.cpp` are a CPU preview tool, not game code: `VEH_VIEW_DIR=/some/dir bash tests/check-vehicles.sh` writes cockpit and exterior PPM sheets.
