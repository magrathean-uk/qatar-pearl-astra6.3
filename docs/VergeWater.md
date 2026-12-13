# Street 201 irrigation runoff

The day finish uses the Q_0869–0878 drive, particularly the post reflection
in Q_0875 and the narrow wet stone at the near return in Q_0871. Q_0882
shows the dry approach above the garden. The 40 mm surface survey and the
kerb feet emitted by Roads set the shape. Reprojected post heights do not
set the water level.

## Placement

The origin is the Street 201 junction with 771916794 at (-383.49, -773.20)
in world x,z metres. Local s goes north from 771916793 towards 771916794,
and u runs east into the garden. The inner edge follows the island's
u = 3.10 m kerb, curving into the drives at both ends. A short taper
widens across the drive south of the far black post. The narrower strip
follows the south return. Two lobes of damp aggregate reach a little
further towards the road. The centre lane stays dry.

The opposite bank carries a damp lip and wet turf around the outlets.
Only static, level Asphalt at grade and the 5 mm Concrete gutter decal
can carry a reflective film. The 120 mm stone face darkens more at its
foot. Stone and Grass stay diffuse. RoadMark, paint and iron retain
their own finishes.

## Kerb faces

Q_0871–0878 and the spray27 crops show the vertical stone faces darker
and yellowish beige, with black-green dribbles of uneven length running
down from below the chalky lip, longest at the 1 m joints along the nose
and the rear drive. `kerbFace` adds that to the existing damp stone where
the footprint is wet, on faces only (|n.y| < 0.5). The top strip touching
the lawn and the 14 mm under the lip stay untouched. The along-face
coordinate is the kerb's metre UV, so streaks follow the curve. A warped
comb sets the dribbles; their reach varies with a slow wave, the filtered
pores channel and joint proximity. As the pixel footprint along the face
grows from 6 to 30 mm, the comb and the run ends fade to their means, so
distant faces keep the tone without aliasing. Streaks cap at 0.7 of a
black-green multiply; the face tint is a warm multiply, scaled by damp.
Roughness, normals, the reflective film and the dry path are unchanged.

## Rendering

Include `VergeWater.metal.h` after MarkWear. Apply the material finish
after the paving treatments and call `reflectFilm` in develop for nearby
road pixels. The lead's hook contains all three insertions. Define
`PEARL_VERGE_WATER=0` when compiling Pearl.metal for the dry comparison.

The wet margin reuses mip-filtered texture channels. The clear interior
smooths the underlying relief and takes roughness down to 0.145. Only
local surfaces below 0.49 roughness enter the reflection trace. The
ordinary damp road stays at or above 0.56. Two travelling slopes fade
with pixel footprint. The air-to-water Fresnel term blends the lit road
with the current frame's validated depth hit or a limited sky return in
linear light. Thin posts can disappear from the reflection when occluded,
off screen or rejected by the existing trace. No surrogate silhouettes
are drawn. The finish fades out between 35 and 54 m. The depth, material
code, motion class and lagoon plane are unchanged.

## Checking the fit

Run `bash tests/check-vergewater.sh` on Linux with the map. It checks
the on and off paths, receivers, a reflected sightline, outlet positions,
kerb fit, a 40 mm sweep of the mask and the kerb face streaks (bounds,
lip, joint weighting and the filtered mean). The film area estimate excludes
the modelled bank and precedes occlusion by paint or objects. Compare the
Q_0871 and Q_0875 camera matches, the top view and the night control on
Metal. The test does not predict screen-space hit confidence.
