# The two St Regis islands

Include `RegisMonuments.hpp` in `Landmarks.cpp` and call
`regismonuments::build(scene,map)` once in `pearl::buildLandmarks`, alongside
the arrival podium. The islands use world metres. Keep the call outside the
hotel loop and its footprint transform. An incomplete map or an unfitted
court fails the same `regis::matches` check as the drive.

## Placement

| | Upper court | Lower landing |
| --- | --- | --- |
| Centre X, Y, Z in metres | −607.50, 12.45, 68.40 | −725.30, 1.20, 39.60 |
| Inner road radius | 7.50 m | 6.40 m |
| Planting limit | 7.14 m | 6.04 m |
| Focal point | Falcon crown at Y 22.32 m | Pearl at −724.84, 3.84, 38.04 |

Roads builds both kerbs. Each bed follows the actual inner vertices of
`regis::edges()`, 13 mm below the lip. The lower bed slopes with the landing.
Plant roots interpolate from the centre to the grade sampled just outside the
kerb. The water is level. The low walk to the spill bowls shares the same
triangles as the bed.

The former ground-level circles, false bird, flat entrance apron, portico and
their overlapping planting have been removed from `LandmarksRegis.hpp`.
The horse bank and lettered marker moved together by (+2.15, −0.20) m in the
hotel's local X, Z frame to clear the flared kerb. The edge of one bed and
four existing tree positions also moved clear. The beach clubs, pool terraces
and landing keep their existing transforms.

## Falcon

The front of the tapered limestone plinth runs from (−605.20, 14.94, 63.37)
to (−607.36, 14.94, 69.68). The top extends 2.94 m back towards the east.
The casting occupies one end of the stone. Its crown is 9.87 m above the
road. Only the high swept tips cross the planting limit, reaching a radius
of 8.15 m above Y 18 m.

The section coordinates in `RegisMonuments.hpp` describe a side elevation
with X forward, Y at survey height and Z towards the approach. Swept cubic
sections form the head, bill and individual curled plates. The two sockets,
cheeks and brows share a mirrored profile. The back collar follows the
lean of the throat. A turn towards the south-south-west sets the beak
bearing. The glints on the bronze and eyes come from scene lighting.
The gap beneath the hook and the fork in the long nape feathers are open.

The crown, eyes, beak and plinth use the supplied Marsa court solve from
video 01. The plate depths on the less visible side and the shapes of the
branches are modelled by eye. Q5281 gives the profile, Q5286 and Q5291
separate the layers, and Q5296 shows the umbrella crowns during the turn.
The flowering tree stays within the island. The large roadside pot and the
hotel signage belong to the surrounding court.

## Lower garden

Q5193, Q5196 and Q5200 locate the pearl on its tiled pier. P0906 and P0907
show the returning view through the opening in the garden. Four shallow
bowls share a mesh, with separate falling streams scaled to the water line.
The supporting piers, bubbling jets and overflow are static geometry.
The elevated basin uses the glossy paint material to keep it independent
of sea reflections. The bowl sizes, small palms and distribution of
hibiscus, agaves and clipped shrubs are visual estimates.

## Rendering and checks

Both islands share 12 meshes across 255 placements, including the two
distance bands. Vertex and index data total 2,818,440 bytes. The falcon
uses 47,848 triangles near the court and 6,108 beyond 86 m. Both versions
use the same section endpoints and bounds. The existing leaf atlas and
clipped hedge material supply the foliage detail. No video frames, cloud
points, new textures or survey files are loaded at runtime.

Run `bash tests/check-regismonuments.sh` in a Linux test stage with
`assets/pearl.map`. The test checks the site guard, winding, normals,
materials, mesh reuse, distance bands, footprint, kerb joins and survey
controls. It casts rays through selected pixels using the calibrated
1280 × 720 camera axes and radial distortion.

| Frame | What the rays check |
| --- | --- |
| Q5196 | Pearl and distant falcon on approach |
| Q5276 | Crest and long swept tip |
| Q5281 | Brow, eye, hook, open space and front of plinth |
| Q5288 | Close silhouette and opening below the beak |
| Q5296 | Outer canopy, low hedge and open view of the hotel |

The ray tests check geometry. Inspect the final lighting and leaf cutouts
in the native renderer. The combined lane checks are in
`tests/check-landmarks.sh` once the entry point is wired in.
