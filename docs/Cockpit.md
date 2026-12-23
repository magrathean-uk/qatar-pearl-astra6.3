# Cockpit (src/VehiclesCockpit.inl)

LC300 VXR cabin for the driver's view: `buildCockpit()` (Fleet.cabin, tinted by the player paint) and `buildSteeringWheel()` (Fleet.steering). Included inside `pearl::vehicles` by Vehicles.cpp; no interface, steering or physics change. `kHub` and `kWheelTilt` are unchanged.

## What is modelled
- Bonnet: one smooth paint sheet (116 x 20 grid, finite-difference normals for stable reflections). Five creases (centre spine, inset edges, outer feature lines), raised bulges either side of the centre inset, darkened shut lines near the wing crests, wings rolling down into the sides. Lip 0.969 m at z -1.92, unchanged calibration.
- Dash: windscreen foot curves back and up to the A-pillar feet (z -1.02 to -0.70, y 1.20 to 1.35), so the visible dash reads as a curved dark band under a narrower bonnet band. Earthy black top with a slotted defroster grille and satin-rimmed tweeter grilles, coal leather brow with two stitch lines, walnut strip and cream glovebox on the passenger face, outer vents with satin surrounds.
- Binnacle: stitched brow over two dials (satin rings, dim lit ticks) and a centre display, in a recess of the dash face.
- Centre stack: floating display with a dim map (land blocks, roads, blue route, position marker, two ring dials; no text or large UI) with the speed readout strip on its upper edge, walnut strip, twin vents, climate knobs and buttons, console with shifter, drive mode dial and cup holders.
- Steering wheel: contoured oval rim with thicker grips, walnut lower quarter with satin joins, crest stitching, two leather spokes with satin-framed button pads, slim twin lower spoke, paddles, domed hub with a three-ellipse chrome emblem.
- Column shroud, both stalks, start button. A-pillars: flattened section, light fabric face with dark seal edges, feet in the dash corners, tops into the roof rail. Header, sun visors, rear-view mirror, door mirrors with rounded shells.
- Door cards (front and rear): cream pads, coal armrests with stitching, walnut strips, satin pulls, switch packs, speakers, window seal; kick panels to z -0.95. Seats with stitched panel joins and headrest posts.

## Measured sight lines (tests/CabinTest.cpp, software render from kEye)
| vfov | hood band rows | hood columns | dash edge | wheel crest |
|---|---|---|---|---|
| 54 | 0.822-0.883 | 0.344-0.891 | 0.883 | 0.933 (crest just above the lower edge) |
| 50 | 0.850-0.917 | 0.328-0.931 | - | 0.972 |
Nothing above the 17.5 degree line except the left A-pillar wedge, at both fovs. Cabin coverage 17.2% at 54 degrees. Depressed (pitch -0.45), left, right and rear views are rendered and checked.

## Speed readout
The view has no HUD, so the car shows its own speed. A strip 15 cm wide on the driver's side of the centre display carries the direction (P, R or D), the speed in km/h and the unit. `drawVehicles` adds the letter, one to three digits and the needle of the speed dial to `Frame::dynamic`, in the cockpit only, after the cabin and the steering wheel. All of it follows from `Pose::speed`: rounded to whole km/h, without a sign, 999 at most. A car that shows 0 shows P, one moving backwards shows R.

The digits are Lamp on a matt Interior face. They stay readable in sunlight, no sky reflection lies over them, and their level is below the one where the night view adds glare.

Sight lines from kEye, calculated at 16:9 looking straight ahead:
| vfov | digit cell at 1920 x 1080 | rows | columns, letter to units | top of the strip | windscreen foot |
|---|---|---|---|---|---|
| 50 (default) | 26 x 49 px | 0.938-0.984 | 0.704-0.783 | 0.926 | 0.924 |
| 54 | 24 x 45 px | 0.901-0.943 | 0.686-0.759 | 0.889 | 0.888 |

The strip covers dashboard only. The wheel rim and the binnacle brow end left of it, so neither hides a digit.

The needle on the right dial runs from 0 to 240 km/h over three quarters of a turn, 60 km/h per long tick. That dial is partly in view when the driver looks down. The left dial has no needle, because the pose carries nothing for it to show.

## Mirror faces (docs/CONTRACT.md)
Only the reflective face triangles are Chrome with U in [2048,2049] left door, [2050,2051] right door, [2052,2053] rear view, V 0 at the top to 1 at the bottom, U growing to the seat's right. Each face is a gently convex rounded grid (elliptic blend of square and disc, sag 2.5-4 mm), normal on the half-vector between the eye and the rear. The test checks tags, ranges, sides, facing, U direction (correlation 1.0), V direction and the rounded silhouette (UV area 0.77-0.89 of the square). Shells and arms keep ordinary UVs.

## Budget
Cabin 32.3k triangles, wheel 5.5k, one draw each. The readout adds three to five draws of 2 to 14 triangles. Fleet within the check-vehicles budget.

## Checks
`bash tests/check-cabin.sh` (lane test). `CABIN_VIEW_DIR=<dir>` writes PPM previews: front54, front50, down, left, right, right-up, rear, mirror. The check also draws the readout at 54 and 50 degrees and fails if any part of a digit is hidden, outside the picture or above the dashboard. `bash tests/check-vehicles.sh` checks the digits, the letter and the needle against the speed.
