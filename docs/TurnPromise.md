# Turn promise

Key 0, seed 3201, density 1, Linux `--world` drive (`pearl-drive.tCqx1oNg/0-1-3201.log`, same events at a509aff and
57b11b9): the Cruiser stood 892.5 s at about -1914,-303 behind two cars locked nose to side, 0 hits.

## What happened (40 Hz state rows, t 315..395)
- 347 on lane 300 (bound for 6237) and 479 on the parallel lane 298 (bound for 6235) stop at their lines, each across
  the other's turn, each waiting on the other.
- 337.575 s: 479 (the higher id) backs out 2.23 m (unlockBack), a retreat planned so that 347's turn clears it.
- 337.925 s, still reversing: the lower-id pass rule in sideLockCheck hands 479 the pass over 347 (347's sweep is still
  blocked by the very retreat that is clearing it, 479's limited-reach sweep looks clear).
- 339.6 s: the retreat opens 347's corridor; 347 creeps 0.14 m into 6237, nose swung 12 degrees, and stops on 479.
- 344.775 s: 479 turns on its pass into 347's nose; the pass drops at 345.05 s; both stand 2.19 m apart for good.

## Geometry (real map, whole remaining turn, 0.125 m body poses, road-plane SAT clearance)
| Turn | Against | Clearance |
|---|---|---|
| 479 on 6235 | 347 standing at its line | 0.039 m (below the 0.15 m least pass margin: cannot pass) |
| 347 on 6237 | 479 standing at its line | -0.118 m (cannot pass) |
| 347 on 6237 | 479 after its 2.23 m retreat | 0.468 m (clear) |

The pass went to the car that cannot use it, taken from the car the retreat was made for. Holding 347 at its line
does not help (tried: 479's turn still meets 347 and its pass drops at 341.6 s, same lock).

## Rule (src/TurnPromise.inl)
A reversing car takes no pass over a car that waits on it (the retreat's partner, the same notion BackingPeer uses).
`turnPromiseKeep(c)` runs once per decision right after the pass rules (sideLockCheck, bendMeetPass) and withdraws
only such a pass. It grants nothing, moves nothing and changes no sweep, spacing, signal, brake, threshold or timer;
once the retreat ends the stock pass rules apply unchanged. Cost: one early-out test per decision
(`backLeft > 0 && passId`), then one scan of the cars. No ids, coordinates, seeds, priorities or random draws.

## Hook (src/Motion.cpp, see hook.patch in the job result)
- after `#include "BackingPeer.inl"`: `#include "TurnPromise.inl"`
- after `bendMeetPass(c, o);` in the traffic decision: `turnPromiseKeep(c);`

## Evidence (Linux, `tests/check-turnpromise.sh`, real `assets/pearl.map`)
The replay places every logged car at 337.400 s (pose error 0.000 m) and each later logged arrival at its first
logged row (26 cars, random spawning off), the Cruiser at its logged pose under the autopilot; 90 s, 120 Hz.

| Case | 479 pass while reversing | 347 turns | 479 turns | Cruiser moved | Longest stand | Min gap | Hits |
|---|---|---|---|---|---|---|---|
| off (stock) | 337.91 s | never | never | 0.0 m | 90 s | 0.496 m | 0 |
| on | never | 358.16 s | 362.62 s | 464.9 m | 15.1 s | 0.296 m | 0 |

Unit cases on the logged arrangement: pass withdrawn only with the seam on; kept when the retreat has finished, when
the passed car waits on someone else, with no pass and with a player pass. `check-passhold`, `check-backingpeer` and
`check-passcreep` still pass with the hook.

Caveat: with the hook 347 takes its own pass at 342.65 s, which the keep rule drops at 343.36 s mid-turn (479 no longer
beside, sweep still clear by 0.4 m); 347 then stands about 14 s before the stock rules let it finish. Not a lock, but
a separate candidate (a pass kept while the remaining sweep stays clear).
