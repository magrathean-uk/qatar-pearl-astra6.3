# Palm, hedge and periwinkle study (wave 9a)

Scope: the landscape templates only (src/LandscapePlants.cpp, src/LandscapeSmall.cpp). No placement, shader, texture or road change.

## Evidence compared
- Render rc8mac survey e3204 and e3212 (Abraj median) against footage frames abraj-photogrammetry Q_12816 and Q_12848; Qanat render against qanat-photogrammetry Q_0870.
- Date palms in Q_12848 (right kerb, Porto Arabia side): dense, dark olive, relaxed crowns; the outer fronds arch well past horizontal so the crown reads as a near-round mass with many overlapping frond shadows; the young fronds stand up but never as a bare stalk; the upper trunk carries cut leaf bases that blend into the crown shaft.
- Fan palms (Washingtonia, Q_0870 and Q_12848 background): round fan blades of mid olive green on short petioles, segment tips split and droop, only a short trimmed skirt.
- Abraj median (Q_12816, Q_12848): continuous dark clipped box with a fine leaf texture and a sunlit top a shade lighter; dark clipped cones; along the kerb a mulch strip with loose clumps of small white and wine/red/pink periwinkles and bare mulch between them.
- Renders before: lime date and fan crowns on sticks with obvious radial repeats; spiky star-like fan blades and a brown spiky skirt; bright lime cutout lumps standing off a dark hedge slab and above its top line; light-speckled cones; bright red and cream boxes in a continuous row.

## Leaves shader behaviour that drives the choices
- Atlas Leaves: final albedo = vertex tint x atlas texel (rgb / alpha), then a 12.5% desaturation, an added warm indirect (.397,.317,.157) x albedo and, on the side away from the sun, a yellow-green transmission term (1.175,1.145,.36) x albedo. A near-white tint over the light green frond texel therefore ends lime, and the backlight pushes it further. The tint is the only lever here (no texture or shader change), so date fronds now carry desaturated olive tints (luminance about .64 against about 1.0 before) and the hedge sprigs are tinted so tint x texel lands on the solid hedge body tone.
- Cutouts thin out down the mip chain (alpha coverage drops with distance), which made far crowns sparse. Date palms now carry a dark solid core inside the crown that grows with LOD, and far chunk palms get a 6-vertex solid bipyramid core.
- Solid Leaves (u in [0,1]) are untextured; the fan blades, hedge bodies, cones and blooms use that path, so their vertex colour is the albedo.

## What changed
Date palm (makePalm, date branch)
- One LOD-independent frond layout from its own generator; LOD1 and LOD2 take an even stride of it with widened fronds, so all levels show the same crown (silhouette and mean tint checked within 10-40% and 10-12%).
- Three crown varieties by seed: full round, groomed (skirt removed, mid fronds lifted), heavy old crown (more and droopier fronds). Per-palm asymmetry: one side fuller and lower. Azimuth jitter doubled, frond roll +/-0.45 rad so fronds never share one plane, deeper V fold, inner third of every frond shaded.
- Groups: young upright, mid, outer arching (droop 1.25-1.9 rad), old low greyer fronds, brown spent fronds (none on groomed palms).
- No pole: the bright heart bud is gone; a fibrous crown shaft wraps the frond bases. Nothing solid rises more than 0.6 m above the trunk top.
- Trunk boot: a diamond lattice of old bases in the top ~2.6 m of the trunk radius (LOD0) and 2-4 rings of cut leaf-base stubs (LOD0, LOD1), fading down the trunk.

Fan palm (fanCrown): fused inner blade plate, split drooping tips, 115-145 degree fans instead of near-full rosettes, pleat shading, mid olive green, shorter trimmed skirt; LOD1/LOD2 have more and wider blades so the far crowns keep their mass.

Far chunk palm (appendFarPalm): five arching fronds at irregular azimuths, olive tint, solid core; the capped lathe trunk became an open 4-sided taper, so a far palm is 46 vertices (about 64 before), which pays for the core and cuts chunk memory.

Hedges, cones, beds and shrubs (LandscapeSmall.cpp)
- makeBoxHedge, makeConeTopiary and makeFlowerRibbon moved here from LandscapeFurniture.cpp unchanged in signature. The makeAbraj* templates later replaced them, and they were removed on 27 December 2026. The points on the box hedge, the cone topiary and the flower ribbon below describe those old templates.
- Box hedge: 84 small flush sprigs (was 54 larger lime ones) tinted to the body, top a shade lighter, flank base slightly darker; nothing above the clipped top.
- Generic hedge: one body tone across LODs (far body was much brighter), flush flank sprigs that never pass the top line, top sprigs lying flat (they used to stand as fins), a few small fresh shoots and two thin regrowth leaders per segment instead of bright yellow tufts. The leaders also keep the 0.52-scaled Street 201 hedges inside the height class tests/LandscapeTest.cpp uses for its key 1 count (it was reading the old standing tufts).
- Cone topiary: sprigs lie along the flank towards the tip, toned to the body.
- Flower ribbon: loose one-colour clumps at irregular spacing with bare mulch between, small five-lobed periwinkle blooms (radius about 2.8 cm) with a coloured eye; clumps alternate white with wine/red (ribbon 0), pink (ribbon 1) or pink/wine (ribbon 2).
- Shrub, topiary, bougainvillea and bed sprays: tints pulled from lime towards olive.

## Budgets (Hostman, tests/check-landscape.sh)
- Landscape unique mesh data 32.0 MB (34.1 MB before; budget 35 MB), 579k vertices (626k), 480k triangles (478k).
- Templates LOD0: date palm 2376-3276 triangles (2130-2838), fan palm unchanged (3952, 4336), box hedge 424 (304, budget 700), cone 500, ribbon 297 (410).

## Tests
- tests/check-palms.sh (tests/PalmTest.cpp): date frond tint olive and LOD-consistent, crown silhouette density and LOD agreement, no pole, boot stubs, crown varieties, fan blade tone, far palm size and core, flush and toned hedge sprigs, nothing above the clipped tops, far hedge tone.
- tests/check-landscape.sh and tests/check-canopy.sh unchanged and passing.

## Remaining trade-offs
- No in-engine capture was taken in this slice (native app not run); the next capture pass at e3204/e3212 and q-series should confirm the tone with the shader's backlight.
- The frond atlas quadrant is a broad single feather; true Phoenix pinnae stick out in a sharp V and would want a dedicated narrow-pinnae texture (texture change, out of scope).
- The far hedge body is a uniform tone; at very long range it may read slightly flat compared with the textured near faces.
- AbrajLandscape.hpp comment still says the Abraj templates live in LandscapeFurniture.cpp (shared header, not edited).
