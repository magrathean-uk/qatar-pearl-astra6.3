# Route clearance (hands-free driver geometry)

Owner files: src/Motion.cpp (lane fit, connector shape, autopilot speed), src/RouteClearance.hpp (private helpers),
tests/RouteClearanceTest.cpp, tests/check-clearance.sh. No API, map, collision, traffic-decision, density, seed, start,
camera, onRoad or test-threshold change. Evidence on Linux Hostman, 12 December 2026, base 7d8b4a2.

## Findings
1. Steering saturation on tight loops. The autopilot planned bend speed from lateral grip alone (sqrt(2.4/k)). On the
   8 m Abraj drop-off ring (618352037) that is 15.8 km/h, where the bend needs 95% of the Land Cruiser's speed-dependent
   steering limit (0.5 rad / (1 + (u/7)^2)); the car ran at full lock, went wide and stuck its nose into tower
   539858476 (key 1 quiet: 64 hits, stuck 819 s). Same on the 10 m Gewan service loop 548147990 (keys 3, 6, 7: 2.7 s
   with the centre off the road).
2. Full chassis on the outside of a bend. The autopilot steers the rear axle along the lane (pure pursuit from the
   rear axle), so the body runs from 1.0 m behind to 3.9 m ahead of the lane point on the tangent and the nose swings
   outside the lane (about 0.9 m on the 8 m ring). The ring runs 0.8 m from the tower wall; the wall pieces left after
   buildSolids trims them to the carriageway edge are within that swing (end of (-1705.98,-319.14)-(-1705.86,-294.03),
   and the diagonal (-1705.48,-286.29)-(-1696.38,-276.72) at the ring entry).
3. Connector shape at sharp turns between narrow ways. The default Bezier handles (0.4 of the chord) cut the inside
   of the corner (Hir Bil'arouq into Darb Al Andalus at 87,185; Al Safliya into the Gewan service road at -2043,422).
4. onRoad versus real pavement. Motion::onRoad is the way capsule (half width + 0.25 m); it does not include the
   junction corner fillets the Roads layer paves (radius 1.8-9 m). Every remaining "shoulder" instant on quiet roads
   is on that fillet asphalt (RoadFootprint::onCarriageway), none on kerb, pavement or bare ground, and no body corner
   leaves the paved surface. onRoad was unchanged then; check-clearance reports both.
   Since 23 December 2026 the app hands the drawn carriageway to Motion (setRoadSurface), so that asphalt counts as
   road for grip, kerb and sound (`bash tests/check-roadsurface.sh`). Without it, as here, the capsule rule stands.
5. bayFooting: h/ai were only read on the branches surfaceAt sets them; now initialised (and *h = 0 in surfaceAt).

## Repairs (src/Motion.cpp)
- Steering reserve: the autopilot plans no faster into a bend than leaves 15% of the steering limit for correction
  (kSteerShare 0.85), curvature over a 3 m window so polygonal ring corners count, braking 2.2 m/s2 from the front
  axle; a bend tighter than the reserve allows at any speed is taken at 2 m/s. Player autopilot only.
- Lane clearance fit: after buildSolids, every lane is checked at 1 m steps with the rear-axle body model against
  ground-level solids (body side + 0.3 m). It moves sideways within its own carriageway (one-way: either side with the
  body on the paving; two-way: body + 0.25 m clear of the centre line), tapered over 10 m. 133 lanes move.
- Connector shape: connectors are laid after the fit. Where the default centreline falls within 0.5 m of a carriageway
  edge or the swept body (rear axle on the centreline) meets a solid, handles 0.25-1.0 of the chord are tried and the
  clear, deepest one kept, never tighter than 3 m radius or than the default where that was drivable. 1777 reshaped.
- debugState adds any ground solid touching the player's body and the player's current route element.

## Evidence (tools/measure/endurance.sh 1200 12345 "0 1" 20)
| quiet roads (density 0), ten starts | base 7d8b4a2 | this change |
|-------------------------------------|--------------|-------------|
| impacts                             | 64 (key 1)   | 0           |
| drives stuck (longest stop > 8 s)   | 1 (819 s)    | 0 (all 0.2 s) |
| centre outside onRoad               | 842.4 s      | 7.0 s, all on fillet asphalt |
| body corner off paving              | n/a          | 0           |
| distance                            | 68.8 km      | 65.4 km     |

Per key, quiet: impacts 0 for all ten; off-road s base/now k1 824.2/1.26, k3 3.53/0.57, k4 7.20/4.06, k5 0.14/0,
k6 3.53/0.57, k7 3.80/0.57, k8 0.10/0. Distance falls on keys with tight loops (k5 6049 to 4679 m, k8 5802 to 4249 m,
k9 6870 to 5960 m): the car now takes 8-10 m loops at 12-18 km/h instead of 16-30 km/h at full lock.
check-clearance 1200 (no world fixtures): same distances, 0 hits, 0 s bare ground, 0 s body corner off paving.

Targeted checks: check-motion 76/76, check-tour passed, check-drive 75 exit 0 (key 7 470.2 m against the 450 m floor;
was exit 12 at 422.1 m), check-clearance ok.

## Open (traffic, density 1)
Density 1 drives 46.3 km (base 36.0 km) with 76 impacts (base 12). An A/B over this change's parts (speed reserve only:
66; fits only: 79) shows the count follows which drives reach two spots, not one repair, as QueueFlow.md found for
single-seed comparisons. Both are oncoming traffic standing in a narrow two-way bend while yielding to the player:
- Gewan service loop 548147990 at -2022,446 (keys 3, 7; key 6 at -2044,430 on base): car 844 stands on 4699 at its
  bend, yielding to the player (why=5), body across the player's swept path.
- 618352038 at -1568,-249 (key 1): car 362 stands on 4941 yielding (why=5) 0.9 m lateral from the player turning in.
The fix belongs to the yield/stop-line decision (stand clear of a crossing sweep), the queue follow-up's scope.
Stalls at density 1 (keys 0, 1, 3, 5, 6, 8 stand over 180 s) are queue locks, as on base (keys 0, 1, 3, 5, 6, 7, 8).
