# Merge pocket

`src/MergePocket.inl` (included inside Motion's Impl next to `FacingArcs.inl`) releases a stale pass that blocks the lock rules.

## Cause

A pass (`Car::passId`) is kept in `sideLockCheck` while the passed car is within 8 m and not ahead of the passer (`sideBy` with `passing` set). That keeps it after the passer has gone by, on a car that is now behind it. While a pass is held, `sideLockCheck` returns before any other rule runs, and `unlockBack` and `easeBack` stand aside for the holder and its partner (`c.passId`, `q.passId`, `head.passId`). The pilot-cycle release in `sideLockCheck` needs the 0.4 m `clearPass`, which a long body can miss.

Measured on the Mac V drive, seed 12345, density 1, at t1560 near -2366,184: car 1825 (lane 4915) held a pass on 1973 (connector 12141), five metres behind it, and stood head-on with 1994 (connector 12139), each the other's leader. No lock rule ran for either car. 1973, the Cruiser and five more cars queued behind for the remaining 300 s.

## Rule

`stalePassBehind(self, q, k)` drops the held pass on `q` only when all of these hold:

- the passer has stood at least 4 s and is not backing;
- its current leader `k` is a different car, stationary for at least 4 s, not backing and not passing the passer;
- the passed car's centre is behind the passer's tail (`dot(q.p - c.p, fwd) <= -hl`);
- the leader holds the passer as its own leader, or the passer is in a confirmed stopped wait cycle (`cycleLength >= 2`).

The pass is then cleared and the same `sideLockCheck` call goes on to the ordinary rules (lower-id pass with `sweepClear`, skew and merge passes), followed by `unlockBack` and `easeBack`. No sweep, margin or corridor is changed. A car behind the passer's tail cannot be its leader, so dropping the pass does not bring it back as an obstacle.

## Hook

Two lines in `src/Motion.cpp`: `#include "MergePocket.inl"` after `FacingArcs.inl`, and `if (stalePassBehind(self, q, k)) break;` as the first statement of the pass-keep loop in `sideLockCheck`.

## Tests

`tests/check-mergepocket.sh` (Linux, real map) replays the seven stopped cars from the t1605 debug state:

- statics: the measured state drops the pass; controls keep it while the partner moves, before 4 s, without a confirmed wait, with the passed car still alongside, with no leader, and with the passed car as leader; any pass granted afterwards has a clear sweep;
- 120 Hz replay with the Cruiser standing: the stand must clear (1825 and 1973, the two cars it held, each move 4 m; 1994 withdraws or follows), with gap over 0.05 m, braking under 9.6 m/s^2, step under 0.3 m and no hits;
- the same replay for every distinct body size of the passer and its partner (49 runs). The stock rules stand still for good in 14 of them.

`PEARL_MERGEPOCKET_STYLES=a,b,c` runs one size combination; `PEARL_MERGEPOCKET_TRACE=1` prints a per-second trace.
