# Executive saloon (style 7)

Style 7 ("luxury") now has its own body in `src/VehiclesExecutive.inl`, a brand-neutral full-size Gulf executive saloon.
`bodyParts` in `src/Vehicles.cpp` routes style 7 there, the same way the pickup and the LC300 are routed. Spec 7
(length 4.9, width 1.85, height 1.47, wheelbase 2.95, wheel radius 0.345, clearance 0.15), the wheel mesh, the paint
mix, the parked/LOD bands and the Fleet layout are unchanged. Nothing is loaded at runtime.

## Shape
- Three volumes: a long bonnet crowned along the centre (0.79 m at the nose, 0.89 m at the cowl), a cabin with a raked
  screen and an arched roof peaking at 1.47 m over the B pillar, and a fast backlight onto a short level deck (1.04 m)
  that ends in a squared tail.
- Sections: a flat floor split so the pan opens round the tyres, a rolled sill, a lower crease at 0.52 m, a soft
  shoulder swell and a rolled shoulder, all lofted through `ex::Shape` curves (plan, underside, shoulder top, roof).
- Greenhouse: six-light, body-colour A and C pillars, a gloss-black B pillar and quarter divider, a fine chrome outline
  along the roof rail and down both pillars plus a chrome belt strip. Panes sit 4 mm off the body plane under a 7 mm
  outline so the glass reads recessed. The clear glass follows the traffic cabin table (TrafficGlass.metal.h row 7);
  the front and rear door rows, screen and backlight are tagged, the quarter light is a darker untagged tint.
- Front: slim swept inset headlamps (traffic kit) returning along the wings with a side marker, an upright
  chrome-framed grille with fine bars and a neutral oval badge, the plate in a moulded surround on the bumper, two
  lower intakes with satin blades, bonnet and bumper shut lines, a narrow cowl and low parked blades.
- Rear: wide slim lamps with a ruby return on the quarters (brake overlay on both), a light line across the lid, a
  chrome garnish, the plate in a recess under a body-colour hood, a dark diffuser with integrated exhaust finishers and
  reflectors, a high stop lamp at the top of the backlight, deck and lid shut lines.
- Sides: door shut lines that follow the skin, flush body-colour pulls with a chrome accent, a chrome rocker strip, a
  fuel door on the right rear quarter, door-mounted mirrors on a black sail, an antenna fin.
- Wheel houses: a skin-following dark liner edge and a fine body-colour lip (about 4 cm over the tyre crown), inner
  wall and tunnel 0.40 m in, clear of the tyre at 0.5 rad of lock.

## Far LOD
The same section curves on a coarse grid, a coarse greenhouse, four 8-sided tyres and card lamps, grille and plates.
`check-trafficbody` pins every style's LOD at its previous triangle count, so the LOD is filled to exactly 1140 with a
fan on the grille surround (`ex::kLodTris`).

## Budgets (Linux, lane test)
Body 7056, trim 7850, brake 40, wheel 1756: near car 21970 triangles (old 18260, allowance +8000). LOD 1140.

## Checks
`bash tests/check-executive.sh` builds once and runs ExecutiveTest, TrafficBodyTest, TrafficGlassTest, PickupTest and
VehiclesTest. ExecutiveTest covers spec and footprint, ride height and tyre contact, the three-volume profile, glass on
both sides with four panes, arch gap and steering-lock clearance, wipers on the screen, envelope, readable surfaces
(finite, unit normals, winding, atlas and tag conventions), budgets, LOD profile, and fingerprints of styles 0-6 at the
parent commit. `EXEC_VIEW_DIR=<dir>` writes CPU stills (front and rear three-quarter at road level, side, 20 m
approach, close quarter, behind, LC300 for scale, far LOD beside the near body).

The fingerprints round sin/cos output and match Linux gcc; other compilers may differ (`EXEC_NO_FP=1` skips them).
