# Blossom spacing: the flower divider's mounds

Slip-side planting of the Pearl Boulevard west slip divider (src/BoulevardBloom.hpp, docs/BoulevardGarden.md "Bed
planting"). Compared against the drive 23 crops in Gateway-flowers.jpg, boulevardRoll22 lampFit22 Q_7998..Q_8040 and
the native petalRun23 frames: the film's beds read as continuous, interlocking mounds with short alternating red and
white bunches and a solid yellow bank round the fifth pole; the build showed widely spaced, stretched kit beds and a
bare mulch patch between the yellow bed's tree (s 252) and pole (s 254.3).

## What changed
Only the layout of the existing kit flower-bed instances (`bloom::clumps()`). No new mesh, vertex, kit stock, tint,
light, edging, hedge, topiary, tree, pole or disc change; the raised edging ribbons (`edges()`) and the clipped green
are untouched.

- Same mound count per flowering run as before (47 in all; layout 0 is computed and used as the budget).
- Front row (the first metre behind the raised edging) gets 1.5 times the mounds per metre of the back row and tucks
  0.18 m under the edging; the back row takes the remaining 60% of the depth to the hedge foot, stretched across no
  more than 2.3 times the kit (2 x 1 m).
- A mound that meets a pole (0.58 m clear, unchanged), the speed disc, a topiary or a bed trunk slides along and across
  the bed and shortens before it is given up; the given-up mounds and one or two reserved ones fill the largest open
  patches of their run, down to about half kit scale. Bed trunk clearance 0.55 to 0.42 m (trees unmoved).
- Red and white change in short bunches of one or two mounds per row, rows out of step (was 4.3 m bands by row).
- Yellow mounds are 17% taller. Both front rows start in white. The petal kit stays the same.

## Metric (tests/BlossomSpacingTest.cpp, tests/check-blossomspacing.sh)
Top-down on a 5 cm grid, from the edging's back to the hedge foot, keep-outs left out. Petal footprint of a mound is
its kit bracts' ellipse (0.96 sx by 0.46 sz half axes); bracts/m2 sums 80 bracts over that ellipse.

| zone | petal cover 0 / 1 | front cover 0 / 1 | front bracts/m2 0 / 1 | largest bare patch 0 / 1 | bare run 0 / 1 |
|---|---|---|---|---|---|
| red-white Q_8001 | 89.5 / 93.5% | 87.3 / 93.5% | 23.1 / 33.2 | 3.32 / 1.17 m2 | 1.25 / 0.00 m |
| yellow Q_8022 | 80.7 / 83.1% | 75.5 / 88.1% | 23.0 / 28.5 | 7.19 / 3.58 m2 | 2.60 / 0.95 m |
| red-white Q_8040 | 93.3 / 93.7% | 89.5 / 89.1% | 31.7 / 32.8 | 1.25 / 1.27 m2 | 0.00 / 0.15 m |

Limit: with the same 47 mounds the total petal count is fixed, so density can only move to where it is seen (behind the
edging) and out of the open patches. The film's fullness (yellow about 18k px against 11k in the native crops) needs
more mounds of the same kit. Each mound is two distance-band instances, and tests/BoulevardGardenTest.cpp caps the site
at +420 instances (the default uses +404), so nine more mounds would already need a higher cap.

## The earlier layout for comparison
Compile with `-DPEARL_BLOSSOM_SPACING=<n>` (default 1). Numbers from the metric above.

| n | what | mounds | front bracts/m2 (Q_8001 / Q_8022 / Q_8040) | yellow bare patch |
|---|---|---|---|---|
| 0 | earlier layout, exactly | 47 | 23.1 / 23.0 / 31.7 | 7.19 m2 |
| 1 | default | 47 | 33.2 / 28.5 / 32.8 | 3.58 m2 |

`tests/BlossomSpacingTest.cpp dump <s0> <s1> [n]` prints the mounds and keep-outs of a stretch.

## Driver's eye (check-boulevardbloom, slip view 4-30 m, layout 0 / 1)
yellow Q_8022: yellow 13.6 / 14.9%, soil 6.7 / 4.3%. red-white Q_8040: white 7.8 / 15.0%, red 14.2 / 8.3%, soil
7.8 / 7.3%. red-white Q_8001: soil 5.5 / 4.7%. Top-down bare mulch falls in all three flowering zones; the longest
stretch without planting across the bed 1.00 m at s 211.5 / 0.

## Checks
`bash tests/check-blossomspacing.sh` on Linux: the metric for both layouts, then check-boulevardbloom,
check-boulevardgarden and check-landscape with the default. `BLOSSOM_QUICK=1` runs the metric only.
