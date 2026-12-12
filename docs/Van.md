# Service van (style 2)

The white shuttle van that runs as Qatar hotel and staff transport on The Pearl. It is an original semi-bonnet commuter van in the spirit of the Hiace / Urvan class, not a copy of any one model. Built in `src/VehiclesVan.inl` (`vanBody`), called from `bodyParts` in `src/Vehicles.cpp` for `Spec::kind == 2`. Every other style takes its old code path unchanged, and their meshes are byte for byte the same (hash checked on all six meshes of styles 0, 1, 3-7).

## Unchanged contract
- Footprint 5.30 x 1.95 m, height 1.98 m, axle 1.05 m from the nose, wheelbase 3.20 m, wheel radius 0.34 m. Same wheel mesh, the same `wheelCentre`, API and Fleet layout.
- The meshes are the same (paint/trim/brake/parked/lod/wheel), paint tint (white vertex paint, black plastics stay black), the LOD switch, the brake overlay and the paint mix (80% white, with no livery).

## Shape
- The loft runs through about 90 stations with one 17-point half profile: a rocker, a vertical flank up to a 1.08 m belt, side glass that leans in 7.5 cm towards the roof, a rounded roof shoulder, and a roof with a slight crown. Corners are swept round in plan at both ends.
- Nose: a bumper face 0.29-0.60 m high, then a grille face leaning back about 20 degrees, then a short bonnet up to 1.11 m at the cowl. The windscreen rises from the cowl to the roof header at about 39 degrees from vertical, inside black gasket bands. The A pillar is body colour.
- Glazing: four separate side panes on each side. Each has a rubber gasket and its glass set in by 26 mm with rounded corners, and the body-colour pillars show between them. The front door glass follows the A-pillar rake. The rear window is one pane in the liftgate.
- Kerb side (+x): a sliding door with shut lines, a vertical grab handle in a dark recess and an entry step. The rail runs along the waist behind the door. Driver side: a fuel flap. Both sides have front door shut lines round the arch, a door pull in a recess, a black floor sill between the arches and mud flaps.
- Front: swept headlamp clusters that are taller at the corner (housing, clear cover, twin reflectors, LED guide, amber corner) and wrap round to amber side lamps. There is a three-bar grille with one bright bar, a lower grille, fogs in black bezels, a bonnet shut line, wipers parked at the foot of the glass, and a Qatar plate.
- Rear: tall tail lamps on the corners (red, amber and reverse) that wrap onto the quarters. It has a liftgate shut outline, a recessed handle, a Qatar plate, a high stop lamp, a body-colour bumper standing 3 cm proud with a black step pad, reflectors, a valance and a tailpipe.
- Mirrors: practical black heads, 0.27 m tall, on stalks, with glass facing aft and a repeater. They stand 0.20 m beyond the body.
- Wheel arches: the opening is 1.22 x the wheel radius, with a body-colour flare and lip. The flare clears the tyre by 6.3 cm.
- Roof: six shallow transverse ribs.

## LOD
626 triangles against 7436 for the body. It keeps the same silhouette (loft with coarse stations) and has four dark panes per side, the rear glass, the tail lamps, the headlamp covers, the grille and dark tyres.

## Budgets (check-vehicles)
- Van: body 7436, trim 3694, brake 26, LOD 626 triangles. Before: 7536 / 5500 / 324 / 1192.
- Fleet: 321k vertices and 284k triangles, below the 400k limits. Before: 324k / 289k.

## Checks (tests/VehiclesTest.cpp, `testVan`)
- The nose stays under 1.13 m and the roof is full height.
- The windscreen rake is between 30 and 50 degrees and the glass runs from the cowl to the header.
- There are exactly four connected side-glass panes per side, framed by black gaskets.
- The sliding-door rail is on the kerb side only and is more than 1.2 m long.
- The headlamps reach the corners and wrap onto the flanks.
- The corner brake lamps are tall and there is a high stop lamp.
- Mirrors are on both sides and stand less than 0.23 m out.
- The arch flare clears the tyre by 5-12 cm, and the tyres touch the road.
- No glass triangle on the sides or windscreen is over 0.25 m².
- The LOD keeps the silhouette and has under a quarter of the body's triangles.

Preview: build a small program on `tests/VehiclesView.hpp` or run `VEH_VIEW_DIR=<dir> bash tests/check-vehicles.sh` (exterior sheets). Metal look still needs a native run by the lead.
