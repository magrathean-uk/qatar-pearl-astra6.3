# Street 201 opening: verge palms, sapling and lanterns

The opening view on Street 201 (key 1, camera at -382.65, -770.0, northbound) now matches the approved mock and video 01 frames Q_0870 to Q_0894 on the park (east) side. The earlier register put a dense row of small pruned trees on the verge where the four tall Washingtonia stems actually stand, and moved the palms behind the footpath. That row, the verge beds and tufts and the seven back palms are gone.

## What is placed (src/Landscape.cpp placeKey1, constants in src/VergeTrees.hpp)

Coordinates are world metres (+x east, +z south). lat is the offset east of the Street 201 centreline (half width 3.10 m). y is the instance foot.

| Item | x | z | lat | y | Notes |
| --- | ---: | ---: | ---: | ---: | --- |
| Fan palm 1 (nearest) | -372.98 | -785.25 | 6.91 | 0.09 | variant 2, crown top 8.85 m, junction about 7.3 m, reach 2.56 m |
| Fan palm 2 (behind beacon) | -369.51 | -798.03 | 6.03 | 0.22 | variant 3, slender, top 7.95 m |
| Fan palm 3 (pale base) | -366.77 | -807.22 | 5.16 | 0.63 | variant 6, limewashed foot about 1.0 m, top 8.20 m |
| Fan palm 4 (far trunk) | -361.98 | -820.27 | 5.25 | 1.30 | variant 3, top 9.30 m (height not measured; obscured) |
| Sapling | -375.11 | -776.63 | 7.16 | 0.06 | family 13 at 0.62 |
| Street lantern | -372.66 | -794.43 | 4.44 | 0.12 | single street lantern; rhythm continues every 18 m on lat 4.44 |
| Path lantern | -364.57 | -794.50 | 11.93 | -0.01 | park lantern beside walk 771916787 |
| Rhythm lanterns | -359.96 / -356.89 | -828.05 / -835.53 | 4.44 | crest | the s+18 m one falls in the private drive 771916795 mouth and is skipped; the last clamps to the chain end |
| Large spreading tree | -366.22 | -779.91 | 14.85 | 0.04 | family 9, frames the top right of the opening |
| Medium trees beyond walk | -360.88, -350.82, -347.71 | -793.18, -819.35, -828.65 | 15.5-16.2 | 0.04 | families 12, 2, 11 |
| Far border | 7 trees | -777.9 to -829.1 | 21.4-24.4 | 0.04 | families 9, 10, 6, 2, 12, 0, 3 |
| Bench | -358.09 | -802.84 | 14.85 | -0.04 | unchanged |

Heights: the template crown top is measured from the LOD0 mesh at build time, so the stems keep the surveyed tops (docs/VergeSurvey.md) whatever the template. Horizontal scale differs per stem (1.01 to 1.204 of the height scale), so trunk thickness and crown spread vary. All four use the existing fan crown (fused blades, split drooping tips).

Feet: y = 0.12 (Roads kerb top) + qanatCrest(z) - 0.03. That reproduces the fitted feet within 0.03-0.24 m (0.15, 0.39, 0.65, 1.08 measured) and follows the paved crest the way the Roads pavement does. Every trunk template starts 0.25 m below its origin, so the foot is embedded on either a raised verge at kerb height or turf a little lower. Instances are written directly with that y; their solids report the same y for Motion.

## For the ground part (Roads/Terrain, next)

- Pavement edge on the east side is at lat 5.74 (3.10 + 0.24 kerb + 2.4 implicit pavement). Palms 3 and 4 (lat 5.16, 5.25) stand on today's red strip, palms 1 and 2 just behind it. When the strip becomes turf, keep its top at kerb height (0.12 m plus the crest grade) or below; anything up to 0.2 m lower still meets the trunks.
- Keep the narrow cross path 771916803 (-378.0, -793.1 to -368.7, -789.1) and the mapped walk 771916787 open. No item stands within 1 m of the walk or 2.5 m of a crossing point.
- The second rose walk (Terrain buildKey1Park, lat about 14.1) can go. No planting depends on it; the big tree and bench sit beside where it runs.
- Chain posts (StreetLife, pavement fraction 0.96, lat about 5.64, z -789 to -761), the beacon (-374.26, -789.39) and the black bin stay clear: the nearest trunk is 1.27 m behind the chain line.

## Keeping the lawn open

After its own placement, placeKey1 reserves discs along lat 8.5 (s -6 to 66, radius 6 m) and three near the big tree (lat 18, radius 4 m). Later generic stages (areas, roadside, mapped nodes) treat them as taken. This stops the generic 14 m palm and extra lamps from appearing in the sightline. Shrubs and grasses moved to the hedge foot at lat about 15.

## Templates and budget

Palm variant 6 (Kit::kPalmV 6 to 7) is the fan stock with its own crown draw and bend, its trunk vertices below 1.45 template metres limewashed (verge::whitewashFoot). It adds 0.3 MB unique mesh data: 33.85 MB of the 35 MB budget, and 63,818 instances (no change).

## Checks (Linux, lane test)

- tests/check-fanrow.sh (tests/VergeTest.cpp): one trunk per surveyed stem, crown tops within 0.3 m and pairwise distinct, fan crowns (no atlas fronds), reach 1.4-2.8 m, feet on the verge model, whitewash only on the third, at least three templates, sapling, surveyed lanterns and no unsurveyed park lamps, no other trunks, beds or tufts on the verge, open lawn, at least 10 varied park trees, a large tree near the approach, clearance from the carriageway and kerb, walk, crossings, chain line and beacon, three LOD bands per stem, determinism. `--list` after the map path prints the placed coordinates.
- tests/LandscapeTest.cpp: the old inferred assertions (at least 8 small trees tight to the verge, no palms within 12 m) became: no small trees on the verge, exactly 4 palm stems within 12 m, at least 8 park trees beyond the walk. All other assertions are unchanged and pass.
- Also passing: check-landscape, check-eastgarden --fixtures, check-motion, check-palms, check-canopy.

Matched native renders of Q_0882 and comparisons from the driver, pedestrian path and junction showed the initial fans were too thin and pale against the sky. The final crowns reach 2.56, 2.51, 2.13 and 2.63 m from their trunks. Thirty-one fronds per close fan spill down in overlapping layers. Each folded blade uses the derivative of its curved centreline for light response. The distant meshes use 18 and 12 broader fronds. The four stems stay put. The rear trees have a fuller canopy like the one beyond the crossing in the film.
