# Three drivers waiting in one junction

On the full Linux Pearl Boulevard drive at density 1 and seed 12345, the Cruiser stopped behind three committed turns at 1,334.4 s. It was outside the cycle. The original 1,860 s run ended at 11,078.0 m after a 525.6 s wait.

| Driver | Holds a pass on | Waits for |
| --- | --- | --- |
| A (1826) | B | C |
| B (1838) | C | A |
| C (1859) | None | B |

B took a pass on C before A reached the junction. A then took a pass on B. C repeatedly backed up far enough to clear the Cruiser's projected path, but still obstructed A. B had space to finish past both cars. Each time B reconsidered, the pass on C returned it from `sideLockCheck` before the existing transfer rule. The queue ahead of the Cruiser stayed closed.

## Decision

`TripleYield.inl` runs inside `Motion::Impl` as the pass holder considers keeping its current pass. The lead's hook includes it beside `ForkHold.inl` and calls `transferTriplePass(self, k, q)` before `stalePassBehind`. Here `self` is B, `k` is the current leader A and `q` is the previously passed C.

The three actual wait edges must close on three distinct connectors of one node. All three cars must be stationary with settled lateral positions and no pending acceleration, withdrawal or junction yield. The existing stopped-cycle check and B's ordinary idle threshold still apply. A's sweep must meet C's body. B must be alongside A and clear both vehicles, including the fork check against A. The check uses the 0.25 m lateral corridor allowance around B when passing A and the existing 0.4 m clearance for C, at 0.125 m intervals.

A gives up its pass and holds the gap for the existing four-second courtesy period. B exchanges its old pass for one on A. C is immediately subject to normal following checks again. No vehicle gains a second pass. Pair braking and swept step checks remain active. The rule adds no reverse movement, route decision, random draw or player control change.

## Replay

Run `bash tests/check-tripleyield.sh` after applying the hook. The probe reconstructs the three turns and two queued approaches on the real map. It checks the handover after reordering traffic and changing identifiers, and rejects open waits, moving or reversing neighbours, a blocked corner and an unobstructed first passer. It then follows all five identities at 120 Hz, measuring full body rectangles between samples as well as at their endpoints. All three turning cars must leave their original connectors and move at least six metres within 30 seconds.

Against the frozen Linux build, both handover checks failed and the stand lasted the full 30 seconds. With the hook, all three left in 13.858 s. The closest sampled gap was 0.3025 m, the largest step was 0.1103 m and peak braking was 9.5 m/s².

In the full 1,860 s drive the player covered 15,138.5 m with a longest stop of 28.0 s, no impacts, no time off road and no fixture contacts. The printed track matched through 1,359 s. G and 9 with seed 3201 and G with seed 13 were unchanged. G with seed 7 also matched its original trace, including a separate two-car wait after 528.3 m.
