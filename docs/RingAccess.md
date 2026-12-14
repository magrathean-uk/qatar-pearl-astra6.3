# Sealed roundabout lanes

## The failure

At Al Safliya, by the Pearl entrance clock (centre about -1170, -107), the mapped two-lane roundabout gives its inside lane no diverging connector. Inside lanes 185, 187, 189, 4562, 4564, 4566, 4568 and 4570 and ring connectors 5998, 6001, 6004, 6009, 8308, 6184, 12364 and 6133 form a strongly connected set with no successor outside it. Three approach lanes feed it and nothing else: 254 (way 901, via 6000), 3504 (via 6007) and 3509 (via 12366). Their outside twins (255, 3505, 3510) feed the outside lane, which has all the exits.

The pilot leaves the inside lane by its travel transfer (docs/CircleFlow.md). Traffic has no transfer. Every traffic car that turns into the inside lane circulates until it is more than 300 m from the player. With the player waiting at the entry nearby, that never happens. Once the loop holds the entry's capacity (ringCap of 6000 is 5), each arrival on lane 254 waits on `ringFull` (why 3) or on the occupied ring connector 5998 (why 105998). This is the Mac report: cars 45, 179, 202 and 173 lapping 5998 to 4570 and back eight or more times while the Cruiser stood at lane 254, s 106, next 6000.

`mainNet` does not catch it: the sealed set has exactly 16 paths, which is the seed size `reachNet` treats as part of the town network.

## The guard (src/RingAccess.inl)

At first use, a Tarjan pass over the lane graph marks:

- sealed: a cycle made only of ring lanes and ring connectors with no successor outside it;
- trapped: a sealed path, or any path from which every route ends in a sealed set. Paths that can reach a dead end or any unsealed cycle stay open, so dead-end spurs, turning loops and every other existing outcome are unchanged.

Traffic then uses that set in two places only:

1. `chooseRandom`: at a fork that offers both a trapped and an open turn, the trapped turns get no weight. The draw is the same single `rng.f()` with the same weights for the open turns. Forks without a trapped option run the original code.
2. `trySpawn`: a spawn draw landing on a trapped path is skipped like any other unusable draw.

The pilot, `pickNext`, `mainNet`, ring capacity, give-way and safety checks are untouched. Cars already on a sealed lane are not moved, sped up or removed.

Map scope (pearl.map): 13,780 paths, 40 sealed in three sets (Al Safliya, one at about -1195, 80 and one at about -2155, -1120), 62 trapped (1,280 m of lanes), 4 forks gated: lanes 249 and 250 at -1295, -132 (into 254), lane 612 at -1083, -270 (into 266, then 3509) and lane 225 at -1093, 394 (into 284).

## Hook points in src/Motion.cpp

The lead integrates these three lines (patch in the job result, `hook.patch`):

```
#include "RingAccess.inl"                                  // after MedinaCycle.inl
if (ringAccessFork(path)) return chooseOpenRandom(path);   // chooseRandom, after the empty check
if (ringTrapped(r.path)) continue;                         // trySpawn, after the segment draw
```

## Regression

Run `bash tests/check-ringaccess.sh` on Linux with the hooks in place (about 1 minute). It checks:

- the graph: the Al Safliya inside lane is sealed, its outside lane, exits and lane 255 are open, lane 254 stays in mainNet for the pilot, and no sealed path has an exit;
- the replay of the reported state: the Cruiser on lane 254 at s 106 with seven cars on the inside lane. Baseline and guarded both hold the Cruiser for the whole 150 s and all seven cars are still circulating. This is the failing case, and it shows the guard does not touch existing cars;
- the fork draws: at the end of lanes 249 and 250 (the exit of the small ring west of the clock), 512 pinned RNG states per lane through the real `chooseRandom`. Unguarded, 514 of 1,024 turn into 254 (both turns weigh 6); guarded, none;
- the encounter, the witness of the fault: no natural traffic (density 0), the Cruiser waits 40 s on lane 246 while 12 cars join lanes 249 and 250 ahead of it, one every 2.5 s. Each makes its turn at the fork through `chooseRandom` with an RNG state pinned to a draw the unguarded choice sends into 254; the same states are used guarded. Then the pilot drives 150 s. Baseline: all 12 turn into 254, 6 end on the sealed lane, the rest queue on 254, the Cruiser stands 124.7 s and never gets past the clock. Guarded: no car turns in, the Cruiser passes the clock at 54.7 s, no hits. Run under seeds 17 and 3201 with identical results, so the outcome does not depend on a seed's traffic. `bash tests/check-ringaccess.sh encounter` runs only the draws and the encounter (about 30 s);
- the natural drive from spawn row 10 (key 0, as tools/measure/drive.cpp), 240 s at density 1, both ways, seeds 3201 and 17. Which draw jams shifts with unrelated traffic changes, so the jam is reported, not asserted. At 3c998bb on Linux: 3201 baseline, 7 cars turn into the sealed lane and 2 spawn there, the pilot crawls to 1,256 m and never passes the clock, 9 cars on the sealed lane at the end; 17 baseline, 5 entries and 2 spawns, the pilot passes at 137.3 s. Asserted as the negative control: in at least one baseline draw a car is seen arriving on a sealed path during the drive (an entry, or a spawn after the reset; cars the reset populated there do not count) and one of those cars drives at least one full Al Safliya sealed loop (127.2 m) on it, so it was caught circulating with no way out. Whether such a car is still there at 240 s depends on when the pilot leaves it 300 m behind (it despawns), so the end count is reported, not asserted; the end occupancy is asserted in the fixed encounter above (at least 5 of 12 still on the sealed lane). At f2c3e40 on Linux: 3201 baseline 6 entries and 2 spawns, all 8 witnessed, up to 6 at once, 651 car-seconds, longest 412 m; 17 baseline 5 and 2, 7 witnessed, up to 6, 528 car-seconds, 486 m; both baselines pass the clock (183.2 s, 160.9 s) and end with 0 on the sealed lane, which is what broke the old end-of-drive check. Guarded, each seed: no car enters or spawns on a sealed lane, the pilot passes the clock (125.1 s and 123.8 s), no hits, and the fill stays within 5 percent of its baseline (0.970 against 0.989, 0.971 against 0.973).

The two natural draws swapped roles between eb6232a and 3c998bb (17 used to jam, 3201 passed). That is the same fault under different arrival timing, not a separate issue: seed 17 still lets 7 cars into the sealed lane, they just do not fill the entry before the Cruiser gets there.

`bash tests/check-ringaccess.sh sweep 240 <seed>...` prints the same drive for key 0 and key 1 (Qanat Quartier start), both ways.

Sweep, seeds 3201, 451, 17, 902 and 5150, 240 s each: key 0 baseline 35 sealed entries and 9 sealed spawns, guarded 0 and 0; the clock was passed in every guarded drive (122 to 189 s) and in four of five baseline drives. Mean fill 0.981 baseline, 0.970 guarded; part of the baseline figure is trapped cars that never despawn near the player. Key 1 baseline still reaches a sealed lane 8 times; guarded 0, with the same hits (0) and fill within 0.002.

Limitation: the 1,754 s hold itself needs the Mac build with world fixtures to recur from seed 3201. Cars already on a sealed lane (for example in the replay) keep circulating; the guard only stops new ones arriving.
