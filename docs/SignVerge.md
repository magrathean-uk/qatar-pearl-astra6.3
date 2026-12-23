# SignVerge: right verge on the Floresta approach

Pearl Boulevard eastbound, right-hand verge from the s 2627 joint to the Floresta circle approach sign (FashtPanel arch at
s 2717.6, d 9.9..14.7). Drive 23 isolaBend32 Q_9162..Q_9192, point survey `vergeCloud33` and `treeBed33`: the real
trees on the right are small (4..6 m) and stand at d 18..21; the views show no palms in the grass fringe and nothing
in front of the cobalt sign. The generic Landscape kit had planted palms on the new pavers (d 7.5..7.8 at s 2639,
2684, 2697, 2721, 2731) and one in the fringe (s 2665, d 14.3), plus kit beds and shrubs on the flower and cycle band.

Source: `src/SignVerge.hpp` (data half portable C++23; placement half in `src/Landscape.cpp` under
`PEARL_SIGNVERGE_PLACE`, run after `fashtpalms_place::place`). No new mesh or instance.

## Station frame and registration
Stations run from s 2259.4 at the first node of way 151530016 to its end (s 2688.4), then along way 1293795419 from the
shared node. d is signed, right of travel positive. The pass registers only when each of 151530016, 1293795419 and park
path 911504874 is present exactly once, open, with its node count, the FNV-1a of its ordered signed centimetre x,z, the
FNV-1a of its sorted tag set (name and alt_name keys left out: they do not move the kerb, and the ParkDates and
EastDates test controls rename the road) and y = 0, and the two road ways share the node. Anything else turns the pass off.

## Reach (kMargin 0.3 m on every edge, plus the footprint radius: stems 0.45, low plants 0.6, standards 0.3)
| zone | stations | d |
|---|---|---|
| Walk: kerb walk and pavers | 2627..2734 | 3.4..7.96 |
| Lane: flower and cycle band | 2627..2690 | 7.96..10.85 |
| Lane: bend onto park path 911504874 and round the arch | 2690..2730 | EastWalk end-section formula (copied from the in-flight EastWalk/WalkEnd): 10 m smoothstep from the band to a 2.8 m lane centred on the path, pushed to d 15.3..18.1 within 3 m of the arch, 7 m blend |
| Fringe (palms only, by foot) | 2638..2734 | 3.3..16.1 |

The reach starts at s 2627 rather than 2638 because the ParkDates clearance stops where the old lane run ended
(s 2628.5) and tapered the pavers to 2638; the extended walk is full width there, and two kit beds at s 2629..2632 sat
on the new band. Every footprint that `parkdates::inClearance` (a pure station and offset test on the same axis)
already covers is left to ParkDates, so no footprint is cleared by both passes and each pass's control stays exact.

## What changes
* Kit palms (every LOD) in any zone go, with their PalmTrunk solids.
* Kit broadleaf trees, hedges, shrubs, beds and tufts (every LOD) on the walk or lane go, with Trunk solids; any stem
  solid left on the walk or lane goes too. Low trees off the walk (6 in the s 2600..2760 window) stay.
* Kit standards stay. The kerb standards at d 4.35 (s 2643.5, 2674.9, 2734.4) are already in the pavers by the kerb and
  are untouched. A standard on the band or lane steps to just outside it (1 m beyond the lane edge, nearer side
  first, 1 m further if needed), clear of every other solid by 1 m plus its radius and of the arch feet; its solid
  moves with it. On the shipped map one park standard moves, s 2723.2 from d 16.28 to d 15.91.
* Median, sign, buildings, other passes' lamps and plants, the Floresta island and everything outside the reach are
  not touched. Landscape stats are decremented per removed LOD0.

## Test (`tests/SignVergeTest.cpp`, script `check-signverge.sh`)
36 registration perturbations (1 and 2 cm node moves, reversal, dropped node, duplicate, removal, tag changed, tag
added, closed, shifted, raised, `pearl` tag removed) on each of the three ways must refuse. The shipped map is built
against a control map whose park path carries an extra `note` tag that no other layer reads, so only this pass
differs. The test then checks: instances and solids outside the reach identical and in order (lockstep), removal counts
recomputed from the control scene equal the pass's stats, every standard that touched the band or lane moved and pairs
with its control instance, moved solids follow, no kit vertex below 2.4 m on the walk or lane (standards: lane only) on
the placed mesh geometry, no stem solid on either, no kit palm in the fringe, every LOD0 palm, tree and standard in the
window matched by its solid and back, and low trees off the walk all kept.

Result on the shipped map: 44 instances removed (6 palms, 13 low LOD0), 6 stem solids, 1 standard moved with its solid.
