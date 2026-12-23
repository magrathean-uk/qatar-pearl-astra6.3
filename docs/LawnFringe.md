# Street 201 lawn fringe

In Drive 01 (Q_0871 to Q_0879) the two kerbed grass tips either side of park entrance 771916794 do not read as a flat lawn. Close to the kerb the turf has a close cropped, irregular edge: short moss and olive blades with dark feet and a few small fallen ochre petals. The game laid the irrigation on a perfectly level sheet. This adds that fringe as a small amount of real geometry. No texture, material, lawn layer, kerb, road or collision changes.

## Where it goes

`src/LawnFringe.hpp` holds ten point strings measured on the final rendered ground in the 4 cm survey grid (`wetGrid27.npz`, worldX = (col - 350) * 0.04 - 378, worldZ = (row - 480) * 0.04 - 767). For each grass cell the nearest kerb, asphalt or concrete cell was found; cells nearer the walk paving were dropped. Contours of that kerb distance at 0.22, 0.50, 0.85, 1.25 and 1.62 m were cut to the two tips west of the walk (south bank z > -780.5, island z < -759), resampled every 0.65 to 0.7 m and given the surveyed turf height. That is 189 points, five strings per tip.

Clumps are placed along each string with a seeded generator: spacing 5.5 cm at the kerb, thinning with inset, a slow two-wave patch pattern that leaves bare gaps, and 9 cm either side of the string. Each clump is two or three Grass blades, 2 to 6 cm tall, leaning, with a dark shared foot sunk 20 mm into the turf. Tips facing the sun are slightly lighter. About one in 22 places is a single flat ochre petal (Paint, 6 to 10 mm) instead. Normals point up so the blades light like the lawn and do not sparkle. Nothing goes within 14 cm of a sprinkler head (`LawnHeads.hpp`) or 17 cm of the six chain posts and the bin on these banks.

The south bank and the island are separate meshes, each one instance with nearD 0 and farD 48 m. The hook is one line in `buildTerrainStats` after `vivawall::build`.

The map guard hashes the ordered centimetre coordinates of Street 201 (256499053) and both east drives (771916793, 771916794). Any change emits nothing; recapture the strings from a new survey grid if the map changes.

## Linux check

`tests/check-lawnfringe.sh` builds Terrain, Roads and StreetLife on the shipped map and measures the emitted fringe against the highest static ground face:

- 2 chunks through the Terrain hook, near band only, deterministic.
- 882 clumps, 42 petals, 2,333 triangles, 363,948 bytes (budget 3,600 and 0.45 MB).
- Every blade foot on Grass, 1.3 to 32.5 mm below the turf (none floating), with Grass 7 cm out on all four diagonals (no kerb, road or path overlap).
- Every blade tip on Grass, at most 67 mm above the turf. A few tips on the bank fall toward the walk stand only 4 to 8 mm proud because the string height is interpolated across the slope.
- Petals within 9.2 mm of the turf, on Grass.
- Nearest post, bin or head 0.143 m.
- Moving one node of drive 771916794 by 5 cm removes the fringe.

check-farcoast and check-drivewayturf stay green with the hook in.

## Mac visual checks for the lead

- Q_0875 opening frame and `set-full/F0875`, `Front`, `Spray`, `Guide`: fringe along both kerbed tips, no green carpet or hedge line, gaps visible.
- Approach from 60 m to 15 m: the fringe should fade in as texture noise by 48 m with no pop at 20 m. If the 48 m cut is visible, raise kFar toward 60.
- Grazing view along the island kerb at walking height: no blades on the stone, no floating petals.
- Shimmer at 30 to 45 m in motion with TAA. If it sparkles, lower kFar or the tip colour contrast.
- Blades are small faces and enter the sun shadow cascades. The size limit on distant casters tests a whole mesh, and each bank is one mesh far wider than a shadow texel. There is no per-instance shadow switch in the shared interface. Check that no visible shadow speckle appears on the turf.
