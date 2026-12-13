# Street 100 park edge dates

Pearl Boulevard (Street 100) eastbound after the Viva Bahriya water garden, Drive 23 Q_8976..Q_9149, right-hand edge of park 1033522181. The generic Landscape pass planted a row of random palms, shrubs and hedge pieces and kit lamp standards right where the new kerbside paving goes (walk, pink pavers and the green lane behind the flower runs; Terrain's EastWalk outline). `src/ParkDates.hpp` clears that paving and restores the surveyed run of big dates on the lawn in the break between the flower runs.

## Frame

- Stations on the exit leg 151530016 from s 2259.4, d signed with driver right positive (the EastDates chain frame).
- Registration needs the EastDates frame (all five carriageways), the leg (14 nodes, FNV of centimetre x,z `0xf1fd2b74`, all y = 0, alt_name:en "Street 100") and the park polygon (22 nodes, closed, pearl=area, leisure=park, FNV `0x50b405e9`). Anything else and the pass places nothing.
- Paving outline, copied from EastWalk (not included): walk outer edge e0 = 3.4 + 1.735 - 0.04, pavers to 7.96 over s 2302..2638 with 4 m smoothstep tapers, lane to 10.85 behind the flower runs s 2311..2363, 2485..2510, 2531..2627 (1.5 m lead, 2.5 m quarter-round ends). Clearance: kerb - 0.3 to the widest edge within reach + 0.3, s 2301.7..2638.3. Right side only.

## Pass

Runs right after `vivapalms_place::place`, near the end of `landscape::pack::populate`.

1. Generic kit lamp standards (variants 0..4 only; the slip and Malaz standards are authored and untouched) whose post touches the clearance get a new foot just behind it (0.45 m, then up to 1.5 m further back) on open land, clear of paths (0.5 m), roads, buildings, cars, other solids, the date feet and each other. Both LODs and the Lamp solid move together. Without an open foot the standard is culled.
2. Every other generic kit instance rooted in the clearance (palms and broadleaves with a 0.45 m stem reach, hedges, shrubs, beds and tufts with a 0.6 m spread) is removed at every LOD, with its Motion solid and the layer counters. Any remaining non-bench solid in the clearance goes too. Benches, signage, authored furnishings, skyline chunks and everything outside the clearance stay as built.
3. Seven surveyed dates (kit stocks 4 and 1, tips 9.5..11.6 m, widths 0.96..1.05, seven yaws) on the lawn at s 2376, 2392, 2399.5, 2408.5, 2420, 2435.5, 2442.5 and d +10.6..+13.2, each checked against groundTerrain30 grass (0.6 m from paving). A date is vetoed, not forced, if a path (trunk r + 0.4), a standard (1.2 m + r), a trunk (2 m + r), a bench, a road, a building, a car or the paving clearance is in the way, or the crown would reach a carriageway. Stem seat +0.08 m as EastDates/VivaPalms; generic palm LOD bands 0-52, 46-175, 165-680 m; one PalmTrunk solid of 0.33 x width.

No new mesh; 21 instances at most.

## Linux measurements (`bash tests/check-parkdates.sh`)

| Measurement | Result |
| --- | ---: |
| Dates placed / surveyed | 7 / 7, no vetoes |
| Generic removed from the clearance: instances (palms, broadleaves, standards, low pieces); solids | 154 (21, 0, 6, 40); 27 |
| Standards moved behind the clearance / culled | 4 (s 2302.5, 2335.0, 2471.1, 2503.9) / 6 (4 no path-clear foot, 2 on date feet) |
| Instances added | 21 |
| Landscape instances (cap < 64,700) | 64,445 -> 64,312 |
| Mesh count / bytes (cap 36,700,160) | 577 / 36,680,052 unchanged |
| Crown tips | 9.50 to 11.60 m |
| Stem foot vs Terrain (-0.055 m) | <= -0.108 m (buried); seat +0.135 m |
| Dates: nearest mapped footway / other solid / behind clearance | 1.88 m / 5.49 m / 2.34 m |
| Stocks / yaws | 2 / 7 |

The test also checks: a moved node on the leg or the park fails registration; the control map (leg alt_name:en changed, a tag only this pass reads) changes nothing else; every instance outside the clearance (1 m skirt), the date feet and the new standard feet is identical and in order; the touched difference is exactly ours; no mesh removed from the clearance is still rooted in it; no non-bench solid in the clearance; each moved standard has exactly one Lamp solid and none at its old foot; no solid at any cleared stem; no overlapping solids on the right side s 2282..2658; dates clear of mapped footways by more than 1 m and of other solids by more than 1 m; EastDates (47 dates, 21 standards) and VivaPalms (8 dates) unchanged. `check-eastdates.sh`, `check-vivapalms.sh` and `check-landscape.sh` stay green.

## Limits

- Tips and stocks are read from the stills and the pavementCloud30 crown clusters; crowns there drift 1..2 m right, so d is the lawn-checked offset, not the raw cluster centre.
- The far skyline chunk meshes still hold the removed generic crowns (as EastDates and VivaPalms).
- The clearance follows the EastWalk outline as of this build. If EastWalk's constants change, update `kE0`, `kRuns` and the paver range here.
