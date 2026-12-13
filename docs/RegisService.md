# St Regis drop-off

The inscription on the front of the square canopy reads **وما بكم من نعمة فمن الله**.
This completes the detail left out of the earlier [arrival court](RegisArrival.md).
The crest and two lines on the separate lobby wall are unchanged.

## Fascia

`RegisService.hpp` draws the connected outlines and marks from the complete
`quote19` view. The 4K drive around Q_5296 and `calligraphy18` resolve the thin
returns, the edges of the bowls and the five openings through to the marble.
The drawing uses cubic curves and straight nib cuts, corrected against the
uprights and courses. It uses no font, image, new texture or runtime data.

The first span of `arrival::canopy` faces the falcon. Local X runs to the
driver's right and local Z points out towards the drive. The stone face is
6.130 m forward of the canopy centre. The amber sides start 1 mm inside it
and the gilded fronts stand 34 mm proud, clear of the scored joints. The
5.064 m inscription spans heights 5.446 to 6.914 m above the landing. The
lower sweep sits just above the central cusp and the upper marks clear the cap.
The metal faces receive the existing [canopy wash](RegisGlow.md).

## Pier feet

Q_5296 and Q_5304 show the stepped silver posts, rope and flowering pot.
Arrival photos 6 and 8 show the arrangement inside the two front piers.
Each pot has a panelled bronze bowl, ring handles, low feet and a trained
flowering tree. The opposite planting reuses the same mesh turned towards
the opening. The outer [podium](RegisPodium.md) pots remain separate.

| Feature | World X, Z in metres |
| --- | --- |
| Surveyed pillar pot | −608.54, 87.77 |
| Opposite inner pot, fitted to the other pier | −616.54, 84.30 |
| Rope feet in the film | −611.44, 85.10 and −612.65, 84.74 |
| Rope feet in the simulator | −610.08, 88.83 and −611.29, 88.47 |

The filmed pair straddles the playable centreline. Both feet move together
along the approach sightline onto the left marble return. This keeps the
1.262 m span and angle and leaves both ways under the canopy open. Three
strands twist along a hanging curve between the metal end fittings. Both
stone returns rise 43 mm from the existing Y 12.45 paving. The original
annex pot and roadside posts would conflict with traffic. The references
did not clearly show a luggage trolley. These items are omitted.

## Integration and checks

`buildLandmarks` calls the private `landmarks::service::build(scene,map)` once.
It requires the fitted drive, both circles and the registered hotel. Five
meshes supply seven placements. The fittings are visual details with no new
collision shapes. The two existing through routes remain clear. The cord
uses the ordinary cloth material and the catches use chrome. Both rely on
general lighting while the metal shafts and inscription receive the local wash.

Run `bash tests/check-regisservice.sh` on Linux. It checks the map gate, mesh
budget, connected faces, counters, fitting heights, clasp reach, support on
the actual paving and lips, drive and parking clearance and three rasterised
views. Set `REGIS_SERVICE_VIEW` to an existing output directory for PPMs of
the fascia, Q_5296, the seated approach, the whole canopy and the left pier
foot. These CPU views include the court and podium. They show opaque leaf
cards and omit traffic, the foreground island and the vehicle interior.
The seated view approximates the head turn at the default 50 degree vertical
field of view. On the default J run, Q_5296 comes at about 112 seconds,
the canopy at 118 seconds and the stop at 128 seconds.
