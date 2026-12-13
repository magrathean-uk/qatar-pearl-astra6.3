# Bays: parked-car placement

Owner: parked placement in `src/Motion.cpp` (`buildParked`, `addParked`, `bayFooting`, `surfaceAt`). Audit: `tests/BaysTest.cpp`, run by `tests/check-bays.sh`. No API or header change; `Motion::parked()` still returns static `TrafficCar` poses, now with a real ground height, pitch and roll.

## What was wrong (preview6 Metal renders)
- first4k/k1, canopy/k1: Street 201 west strip (lot 1034551142, perpendicular, 5.5 m deep). Cars could hang 1 m past the mapped outline, so noses sat in the hedge and shrub strip between pavement and lot (the tall white pickup left of the spawn).
- canopy/k8, b1/drainL: cars with tyres on a kerb or pavement band, buried up to 16 cm or floating up to 10 cm; every car sat at y = 0 while Terrain draws car parks at -0.035 m and bare land at -0.105 m.
- canopy/q290..q310 and Fasht Al Heraif: lot cars over lawns and gardens, across mapped footpaths, and 5.3 m cars nose to tail in 5.2 m rows.

## Rules now
- Bay grid: 2.6 m wide bays in 5.6 m rows along the lot's longest edge (painted 2.5 x 5.5 m plus tolerance). 55% fill as before.
- A body may reach 0.3 m past a mapped bay outline (was 1 m). A bay too shallow for the drawn style takes up to two shorter styles.
- Every body sample (corners, mid-sides, centre) stays off a kerb + pavement band (Roads: 0.24 m kerb plus 1.5 / 1.6 / 2.4 m pavement, none on motorways, trunks, aisles, driveways or sidewalk=no), off lawns, gardens, beds and pitches unless inside a car park, and 0.9 m from mapped footways and paths. A bumper may overhang an aisle's bare kerb.
- All four tyre patches (0.8 m in from each end, 0.2 m in from each side) stand on one surface: car-park pavers or land level (within 3 cm) or an aisle's asphalt (deck slope allowed). Pose y is their mean, pitch and roll follow their heights.
- 0.2 m of air between parked bodies. About one car in four reversed in; under 1 degree and +-0.12 m of slack per car.
- Unchanged: lane clearance (aisle lanes + 1 m), walls, buildings and trees (solids), on-street `parking:lane` placement (no real way carries it), collision box = rendered pose.

## Before / after (tests/BaysTest.cpp, assets/pearl.map)
| | before | after |
|---|---|---|
| parked cars | 4890 | 4133 |
| Street 201 west strip | 13 | 14 |
| tyre over 2 cm off its surface | 4887 (all at +3.5 cm or worse; worst +10 / -16 cm) | 1 (-4 cm, Abraj, Motion's road grid vs the audit's) |
| tyre over 5 cm off | 356+ | 0 |
| straddling a kerb | 355 | 0 |
| body over lawn / garden | 117 | 0 |
| across a mapped path | 27 | 0 |
| past bay outline > 0.3 m | 410 | 0 |
| bodies under 0.18 m apart | 795 | 0 |
| Qanat district (120 m round Street 201) | 23 cars, 22 overhanging, 3 kerb | 17 cars, 0 faults, 11 nose-in / 6 tail-in |

Starts (150 m): Qanat 27 -> 15, Porto Arabia 70 -> 61, Medina Centrale 273 -> 288, Corso Venezia 14 -> 16, Marsa Malaz 11 -> 0 (7 overhung, 9 on kerbs), Fasht Al Heraif 40 -> 3 (32 on lawns, 23 on kerbs), Pearl Boulevard 198 -> 172, Abraj and Viva Bahriya 0 -> 0. Init 290 -> 450 ms once; step cost unchanged; output deterministic.

## Residual approximation
- Surface heights mirror Roads and Terrain constants (kerb 0.124 m, pavers -0.035 m, land -0.105 m) rather than querying them; a change there needs the same change here and in the audit.
- Landscape hedges and shrubs are procedural and not known to Motion; the 0.3 m outline limit keeps bodies out of the Street 201 planter strip, but a planter mapped inside a lot outline could still be shared.
- Bay lines are not painted (Roads owns markings); cars hold a 2.6 x 5.6 m grid a marking pass can follow.
- Marsa Malaz and Fasht Al Heraif lots lose their cars because their outlines lie on pavement and lawn; the map, not placement, would have to change to bring them back.

## Street 201, first row

The approach from the south at 04:50 in drive 01 shows a passenger van and a busy row of cars along the west side. Way 1034551142 gets a locally chosen mix in the first thirteen bays, with two left open, and ordinary seeded occupancy elsewhere. These are representative vehicles. The 5.3 m van only fits at the wider end. Test each 5 cm shift against the same footprint, kerb, path, vegetation and tyre support checks before trying a shorter body. The regression includes the van, row occupancy and all existing island-wide clearance limits.

## Qanat basement car parks

Qanat blocks 1039490906, 1040413741 and 1041586102 have parking on layer −1. The overhead survey shows courtyards, commercial terraces and waterfront paths above. Filling each basement polygon at street level put 440 cars among the tables and behind the shopfronts. The surface placement pass now omits underground lots. Explicit outdoor bays still take precedence. The basements themselves are outside the modelled road network.

The full-map test rejected all 440 stray cars before the fix. On the corrected map 3,713 parked cars remain, including the hotel apron and the separate garages with ground-floor openings. A separate wheel-to-triangle survey found all 14,852 tyres above a surface, with 40 differing by more than 20 mm at a kerb or overlapping plot edge. The survey uses rendered triangles and gives a stricter result than the map-based bay check.
