# Pickup (style 6)

Contemporary mid-size crew-cab 4x4 pickup, brand-neutral, built by `pickupBody` in `src/VehiclesPickup.inl` (dispatched
from `bodyParts` for `Spec::kind == 4`). Spec, footprint, axles, wheels, movement and paint mix are unchanged; every other
style keeps the same mesh structure and dimensions as its reference in `tests/VehicleShapes.hpp`.

## Shape (car space, nose -z, L 5.20, W 2.00, H 1.85, axles z -1.6 / +1.6)
- Fascia: upright 0.42 m grille (0.62-1.04 m) in a dark frame with two satin bars and a neutral oval badge, slim inset
  headlamps with DRL light guides (`tbHeadlamp`), body-colour upper bumper carrying the plate, dark valance with a
  meshed intake and fog pods, satin skid plate.
- Bonnet: leading edge 1.09 m, climbing to 1.19 m at the cowl, raised wing crests and a centre power dome.
- Cab: crew cab, windscreen base z -1.30 to header z -0.65; front and rear door glass on the tumbled side plane with black
  run-channel gaskets and a gloss-black B-pillar applique; body-colour A and C pillars; cab back at z 0.46 with a
  three-pane sliding backlight and a high stop lamp. Glass planes stay inside the traffic cabin table (row 6).
- Bed: open, 0.37 m deep, liner floor at 0.80 m with ribs, inner walls, front wall, tailgate skin, wheel tubs, rail caps,
  tie-downs. Tailgate seams, handle and camera, split vertical lamp clusters on the bed posts with wrap lenses.
- Sides: door shut lines and cab-bed gap following the skin, body-colour pull handles in recessed cups, fuel door
  (left), black tubular side steps, sail-mounted mirrors on stalks, black overfenders, satin step bumper, hitch,
  exhaust, frame rails, rear axle and an under-slung spare.
- Wheel houses: the loft opens every quad inside the arch circle or within 3 cm of the tread; liner edge, inner wall at
  |x| 0.50 and tunnel close the opening. Closest body or trim point to a tyre swept through +-0.5 rad steer: 11 mm.
- Wipers: parked on the screen base, blades 2 mm off the glass, arms up to 47 mm.

## Budgets (measured)
| mesh | before | now |
|---|---|---|
| body | 7540 | 6016 |
| trim | 6028 | 8354 |
| brake | 324 | 36 |
| far LOD | 880 | 880 (one coarse loft with an open-bed liner, cab, bumpers, mirrors, steps, lamps, tyres) |
| near car (body+trim+brake+4 wheels) | 19396 (TrafficBody base) | 21622 (+2226, limit +8000) |

The old far LOD had no bed at all; the new one keeps the full silhouette at the same 880 triangles, so the
`check-trafficbody` "far LOD unchanged" count still holds.

## Checks
`tests/check-pickup.sh` (Linux lane): footprint, nose and grille heights, open-bed floor and depth by ray cast, wheel
tub, backlight and bed front wall positions, side glass area, steering-lock clearance, wipers on the glass, trim
envelope, budgets, LOD silhouette, no tags on the LOD, other styles untouched. `PICKUP_VIEW_DIR=<dir>` writes CPU
raster stills (approach, front 3/4, nose, rear 3/4, side, bed, full lock, LOD).
