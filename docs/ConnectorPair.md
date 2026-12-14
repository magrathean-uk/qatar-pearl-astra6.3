# Connector pair

Key 1, seed 3201, traffic 1, real map with wall and fixture contacts, 120 Hz (`tools/measure/endurance.sh 1520 3201 1 1 1`):
the Cruiser stood from 1380 s to the end of the 1520 s run at about -1697,-201 on lane 2641, queued behind a two-car lock
at node 1412 (~-1680,-200).

## What happened
- 1616 turns off lane 2641 on connector 11058 (8.55 m, to side road 2521, which starts exactly where lane 2640 ends).
  Its rear swings across the end of lane 2640.
- 1569 stands on lane 2640 at s 216.60 of 217.93, 1.3 m short of its straight connector 11060.
- From about 1371 s each holds the other as leader (evalDrv corridor), 0.0011 m apart. 1577, 1503, 1694, 1734 and the
  Cruiser queue behind on 2641; 2640 behind 1569 is empty.
- unlockBack picks 1569 (1616 cannot back: backRoom 0), but backRoom(1569) is also 0: the first 0.25 m pose is inflated
  by the 0.3 m planning cushion and 1616 already stands inside it, although backing straight down 2640 only opens the
  real gap. The per-step reverse box (0.1 m) refuses the same way. easeBack/PartnerGap do not apply (no pilot wait
  cycle; PartnerGap needs a real gap above 0.1 m).

## Rule (src/ConnectorPair.inl)
`connectorPairStep(self, x, cushion, planned)` allows a reverse pose the stock checks refused, only when:
- self and its partner wait on each other (two-car cycle), both stand, neither backs or passes, both idle >= 4 s;
- exactly one of the two is on a connector (lane/lane is another worker's case; connector/connector, as at the
  Floresta exit weave, keeps stock behaviour, which check-exitweave pins);
- the real gap to the partner grows at every 0.05 m sample up to the pose;
- a planned pose lies within the first 0.5 m;
- every other car and the Cruiser stay outside the full cushion of that check, and the ground height matches.
Same allowance reverseClear already gives the Cruiser. sweptBlocker, every other body's cushion and poses past 0.5 m
are unchanged. `connectorPairOn` is a test seam.

## Hook (src/Motion.cpp, hook.patch in the job result)
- after `#include "ExitWeave.inl"`: `#include "ConnectorPair.inl"`
- backRoom: `&& !(k >= 0 && connectorPairStep(self, x, 0.3f, true))` on the reverseClear refusal
- per-step reverse in stepTraffic: `&& !connectorPairStep(int(i), mv, 0.1f, false)` beside shoulderBackStep

## Evidence (Linux, `tests/check-connectorpair.sh`, full drive from t 0, lock reached with the rule off)
| Case, 1386..1440 s | Released | 1569 backed | Min gap all pairs, every step | Hits | Odometer |
|---|---|---|---|---|---|
| off (stock) | never | 0 | 0.0011 m | 0 | 9361.8 m (standing) |
| on from 1386 s | 1388.075 | 0.492 m | 0.0081 m | 0 | 9847.4 m, Cruiser 7.85 m/s |

Negatives: pose past 0.5 m, seam off, partner not waiting on us, partner idle < 4 s, a third car inside the cushion
behind the pose: all refused. 1616's own opening pose is refused (its gap does not grow).
Peer protections with the hook: check-exitweave, check-partnergap, check-backingpeer pass.

Caveat: run with the rule on from t 0 not measured (a probe variant segfaulted in its own diagnostics before the fix
to the probe; not rerun in the window). Full gates belong to the lead.
