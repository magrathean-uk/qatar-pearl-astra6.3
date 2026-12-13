# Roadside fixture candidates

Only the player's replaceable roadside fixtures use this point query. The public API, lane filtering, 8 m grid, contact solver, deck checks and statistics are unchanged. The shared grid query still serves the other collision layers.

## Why Key 1 reached 83 tests

The old query searched a square of half-width `HL + fixMaxR + 4 m`. The extra half cell covers gaps between samples along segments. Each fixture is a single point in the index. All IDs in every touched cell were copied, sorted, deduplicated and sent to the circle test, including points beyond the square. An unusually dense neighbouring cell could therefore dominate a pass.

## Completeness and order

For either world axis, the rotated rectangle projects to half-extent
`e = |forward_axis| * halfLength + |right_axis| * halfWidth`.
Any circle meeting the rectangle must have its centre within `e + radius` of the box centre on **both** axes. A corner can reach 2.666 m from the centre, beyond the 2.475 m half-length.

1. Expand the two projected extents by the largest **kept** radius and visit the inclusive floor-cell ranges. Insertion and lookup use the same floor operation, including west and north of zero.
2. Within each visited cell, apply the same inclusive axis bounds with each fixture's own radius. Both stages allow eight float epsilons at the scale of the world position plus the footprint and radius, covering rounding in the world-space corner calculation.
3. Each ID was inserted at one centre. Sort the survivors by ID to preserve first-in-order tie breaking. Two fixtures at the same position still have distinct IDs.
4. Pass every survivor to the existing circle and grade test. Misses count too. The 48 limit belongs to the driving regression test. No cap, density rule or early exit limits physical contacts.

## Reproduction on Linux

Run from a stage with the relevant source, tests, map and spawns. The private test compiles Motion in its own translation unit, following the approach in AbrajSlipTest. No test hooks are built into the application.

```sh
bash tests/check-fixturecandidates.sh
bash tests/check-fixturecandidates.sh --key1
bash tests/check-fixtures.sh
bash tests/check-motion.sh
bash tests/check-wallcontact.sh
```

The default test compares ordered hits with a full scan using the real narrow phase. A separate double-precision projection checks planar coverage including tangency regardless of height. It sweeps every whole-degree heading, all four corners, small and large radii, millimetre offsets, signed cell seams and coincident points. It requires all 96 simultaneous overlaps, excludes 256 nearby decoys and counts both a rounded-corner miss and a wrong-deck miss.

The optional replay checks all kept fixtures at the end of each 120 Hz Key 1 step. It times the old and new queries including their resulting narrow tests on identical poses. The official check independently measures every collision pass, normally two per step.

## Hostman results

On base `44e5e5b`, the sampled Key 1 peak was at x = −312.162 m, z = −922.682 m. The largest retained radius was 1.700 m, making the old search half-width 8.175 m. The nearest of the 83 fixture edges was 4.409 m from the car centre. Every one lay outside the car's corner radius. The point query returned zero there.

| Official 75 s check, 17,408 fixtures kept | Base | Filtered |
| --- | ---: | ---: |
| Key 1 mean tests per pass | 8.15 | 0.04 |
| Key 1 maximum | 83 | 2 |
| Ten starts, 180,000 passes, mean | 3.33 | 0.02 |
| Ten starts, maximum | 83 | 2 |
| Hits and fixture contacts on starts and tour | 0 | 0 |

All ten distances and the 432.7 m tour matched. All five deliberate head-on and corner-clip results matched, as did the grade controls. The synthetic scan found 186,814 ordered contacts among 392,113 pairs across 1,522 poses and retained all 218,332 planar overlaps. Key 1 had zero contacts in 156,672,000 exhaustive comparisons (9,000 step-end poses × 17,408 fixtures).

On these Key 1 samples, median process CPU time for the query plus circle tests fell from 274.3 to 105.2 ns per pose (61.6%). Seven trials per variant alternated run order, each with 20 replays. This measures only fixture work.

Whole-step timings were close. With the unchanged FixturesTest linked against both versions and run in base/fixed, fixed/base, base/fixed order, median wall time per step was 78.5 vs 76.8 µs on Key 1 and 111.1 vs 110.5 µs across ten starts. The ten-start ranges overlapped (109.4 to 111.9 µs and 108.7 to 113.6 µs). These runs do not establish a whole-simulator speed-up.
