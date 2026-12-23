# Tyre gap measurement

Question: do the white Cruiser's tyres (and traffic tyres) visibly hover over or sink into the road, especially on steep streets?
Tool: `tools/measure/tyre_gap.sh` (portable C++20, Linux, about 3.5 min). It measures the seated wheels that the app draws ("shipped") and, as a comparison, wheels held rigid with the body ("rigid") from the same frames.

## Method
- Real `Motion` (init on assets/pearl.map, road barriers from `buildRoads`), fixed 120 Hz step, autopilot steering.
- Real `drawVehicles` output (exterior player, cockpit=false): each emitted wheel instance is transformed with its own yaw/spin and the lowest vertex of the real wheel mesh gives the tyre bottom.
- Residual r = tyre bottom minus ground under the wheel centre; r > 0 hovers, r < 0 sinks. Two grounds:
  - `motion`: `Motion::groundHeight` (the C++ query physics uses), hint = car's own ground y.
  - `mesh`: CPU vertical ray against the Terrain + Roads triangles (topmost surface not above tyre + 0.6 m). Not a GPU depth read.
- `mesh-motion`: the two grounds compared under the player wheels. `pitch*hb`: body pitch minus the ground plane through the axles, times half the wheelbase (1.425 m), the rigid-wheel pitch share.
- Traffic: wheels of moving cars within 40 m. "First passing": first car that enters 40 m after the start.
- Runs: V and G app starts (40 s autopilot), Street 201 north onto the Qanat deck from spawn row 1 (cruise 50 km/h), full throttle to 90 km/h then full brake on Pearl Boulevard (spawn row 9), cruise 50 km/h on Al Safliya (spawn row 10, max grade 1.2 %).

## Findings with rigid wheels (13 December 2026)
These figures are why the wheels are seated. They describe the comparison path, not what the app draws.
- Steady state is fine: median residual is 0.000 m for player and traffic in every run.
- Player wheels are rigid with the body, so suspension pitch moves the tyres: braking from 90 km/h pitches the nose -0.061 rad and the front tyres sink / rears hover up to 0.103 m (p95 0.070, 2.5 s). Launch from rest: +0.035 rad, up to 0.054 m, 2.4 s.
- Grade changes: body pitch lags the axle-plane fit by up to about 0.01 rad, 0.07 to 0.09 m for under 1 s at crests and sags (V t 9.15, G t 31.06).
- Street 201 Qanat deck foot (x -366, z -819.5): `groundHeight` steps 0.91 to 1.23 m in one 0.05 s; the rendered deck is up to 0.31 m above the query there; the tyres sink 0.30 m (query) / 0.37 m (mesh) for about 0.1 s.
- Corso Venezia (V start) bridge: rendered deck and `groundHeight` disagree by up to 0.061 m, 13.5 % of samples.
- Traffic pitch has no grade term (Motion.cpp traffic update: pitch follows acceleration only), so without seating the uphill front tyre sinks and the rear hovers by grade x 1.4 m: p95 0.088 to 0.094 m, max 0.133 m (query) / 0.185 m (mesh), sustained up to 10 s on the Qanat ramp.

Visibility (inference): chase camera at 8.7 m, 54 degree vertical FOV, 1080 rows gives about 8 mm per pixel, so 0.10 m is about 12 px. Own tyres are not visible from the cockpit.

Full numbers and positions: job result `result.md` for the tyregap worker.

## Seated path (pearl/tyreseat, 13 December 2026)
This is what the app draws, in every camera: `vehicles::drawVehicles(frame, fleet, player, traffic, cockpit, vehicles::groundOf(motion))` (src/Vehicles.hpp). The callback and its context live for that one call; no global. A null callback (`vehicles::WheelGround{}`) keeps the wheels rigid. Only the comparison here and tests that look at something else use it.
- Exterior player: body pose (pitch, roll, trim, brake, lights, camera) unchanged; each wheel's y = `groundHeight(wheel, pose y)` + tyre radius, clamped to +/-0.12 m of its rigid (sprung) position. Spin, steer and x/z unchanged.
- Full-detail traffic within 60 m of the camera (and never past the LOD start): body pitch = Motion's acceleration pitch + atan2(front axle ground - rear axle ground, wheelbase), clamped to 0.35 rad; roll kept; wheels seated as above. Night drive lights follow the graded pitch. LOD and far bands make no queries.
- Rejected per wheel (stays rigid): non-finite height, |rigid contact - ground| >= 0.5 m (other bridge tier). Player stays rigid when its centre is over 0.15 m above ground (airborne). Hidden player and cockpit make no queries. Static parked cars are untouched.
- Caveat: if Motion later adds grade to traffic pitch, drop `gradeBody` or it double counts.

Linux run (3 min 24 s, both paths side by side), |r| p95 / max in metres against `groundHeight`:
| run | player rigid | player shipped | traffic rigid | traffic shipped |
|---|---|---|---|---|
| V start | 0.034 / 0.071 | 0.000 / 0.001 | 0.065 / 0.117 | 0.002 / 0.004 |
| G start | 0.031 / 0.088 | 0.000 / 0.001 | 0.093 / 0.133 | 0.002 / 0.003 |
| Street 201 Qanat deck | 0.058 / 0.296 | 0.000 / 0.176 | 0.088 / 0.099 | 0.001 / 0.010 |
| Brake from 90 Pearl Blvd | 0.070 / 0.103 | 0.000 / 0.001 | 0.039 / 0.085 | 0.001 / 0.002 |
| Flat Al Safliya | 0.030 / 0.054 | 0.000 / 0.001 | 0.068 / 0.083 | 0.001 / 0.002 |

Against the rendered mesh, seated player p95 is 0.000-0.007 m except V start 0.043 (Corso Venezia bridge, where the deck and `groundHeight` disagree); the Street 201 seated max (-0.176 query, -0.312 mesh, 0.1 s at x -366 z -820) is the deck-foot step clamped by the 0.12 m travel. Both are the deck discrepancy, left to the Roads/Motion owner. Traffic "p*hb" after seating still shows the kept acceleration pitch (p95 0.025-0.053 m), by design; the wheels stay on the ground.
Tests: `tests/check-tyreseat.sh` (rigid wheels from a null callback, braking, 8 % grade, NaN, upper tier, air, travel clamp, far car, hidden and cockpit query counts).
