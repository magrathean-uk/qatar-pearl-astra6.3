# Three-way standstill beside the Cruiser

Native ARM capture on bd3acef, seed 3201, density 1, start 5 (trace `triplet31/motion-arm/5-3201.log`, 153 to 230 s). From 174.5 s to the end of the run the Cruiser stood on lane 775 at 1296.53,209.89, yaw -29.93 deg, 2.3 m before its line, for 53 s and more:

| Driver | Where | Waits for | Why |
| --- | --- | --- | --- |
| Cruiser | 775 s 19.1, next 7283 | 244 | 244 stands in its path, 1.0 m ahead |
| 244 | right turn 7284 s 5.14 of 8.8 | 268 | BrakeWatch fine corner hit, gap 1.75 m (bodies 3.08 m apart) |
| 268 | 2876 s 44.81 of 55.6, next 7286 | Cruiser | `noRoom`, why 2, room -1 |

Both outer edges are false on measured geometry. 268's left turn 7286 exits into 774. The exit point lies 3.55 m from the Cruiser, so the Cruiser branch of `noRoom` (centre within 4.5 m, no lane or heading test) counts it as the occupant. The Cruiser actually stands 3.11 m across in the opposing lane 775, facing the other way (heading dot -1.00). 268's whole swept turn plus standing room clears the Cruiser's body by 1.135 m and 244's by 0.495 m. 244's wait came from the BrakeWatch envelope corner, which the full box test from commit 4f76541 now rejects.

## Decision

`ThirdWait.inl` runs inside `Motion::Impl`. The hook in `noRoom` (`hook.patch`, Motion.cpp only) asks `thirdWaitRoom(d, conn, es, b)` before the Cruiser counts as the exit's occupant. It answers yes only when all of these hold:

- The turning car stands on its approach lane before the line of that same turn (no ring), not withdrawing or giving way, speed under 0.1 m/s, waiting on the Cruiser for at least 1.5 s.
- The Cruiser has been held for the recovery delay (10 s), is stationary and the car belongs to the Cruiser's stopped wait cycle (`inPilotWaitCycle`).
- The whole proof holds on every ask for 0.25 s, after every driver has made a fresh decision, so a stale wait edge never triggers it.
- The Cruiser faces against the exit lane (heading dot below -0.7) and stands at least 2 m across it, the same lateral test traffic bodies get.
- The turn's full swept path from the car's position through the connector, plus its length and 3 m beyond, keeps the 0.4 m pass clearance from the Cruiser's body at 0.125 m steps on the same deck.

## Episode lifetime

The allowance is one continuous episode (`ThirdWaitEpisode`): one car id, one turn, one Cruiser standstill (same pose, hold time only growing), renewed by an ask at least every 0.2 s (the slowest decision interval is 0.09 s). It ends, and a later ask starts from nothing, when:

- nobody asks for 0.2 s (the Cruiser left the 4.5 m test, the car went quiet, the car was removed; any later ask by any car clears it),
- the car leaves its approach, withdraws, gives way, takes another turn or the swept clearance fails,
- the Cruiser moves, turns or its hold restarts,
- `Motion::reset` runs (`hook.patch` calls `thirdWaitReset()`; ids restart at 1 after a reset, so a reused id on the same turn must prove the cycle again).

The first version kept bare `thirdWaitId`/`thirdWaitSeen` members that only cleared when `noRoom` asked again inside 4.5 m, so after a reset, density change or a short close approach a reused id could skip the proof, or an old first sighting could confirm at once. One episode at a time: a second car does not start one while another runs, which can only hold a car longer.

Every other check stays: traffic on the exit lane, other bodies standing in the exit, conflicts, exit sweep, crossing and loop rules, car following, pair braking, swept steps and the player's own decisions. The release holds while the same car finishes its approach on the same turn, the Cruiser stays still and the geometry stays clear. No reverse movement, route change, random draw, id, seed, road or coordinate is involved.

## Replay

`bash tests/check-thirdwait.sh` (Linux, after applying both hooks; `THIRDWAIT_HOOK=hook.patch` applies the reset hook to scratch copies only) builds one probe four times in scratch copies: with and without the noRoom hook, against the current (scoped) BrakeWatch and against the capture's (the box test removed). Compiles run `HOSTMAN_JOBS` at a time (default 1, at most 4). The probe restores the 11 captured drivers and the Cruiser at 230.0 s, finds the paths by measured endpoints, then checks decisions and runs 40 s at 120 Hz, measuring full rectangles at both ends and the midpoint of every step.

Decisions (asked every 0.05 s, as drivers do): closed at first sighting and through confirmation, open after 0.25 s. Closed for a short hold, a moving Cruiser, a Cruiser facing along the exit, a Cruiser in the exit lane, a Cruiser 0.8 m closer to the swept turn, an open wait, a moving car not yet released, a fresh stop, a withdrawal, another route and a car standing in the exit. A reordered fleet gives the same release.

Stale cases (hook builds): an open episode does not survive 1 s of silence, a re-held Cruiser, a real `Motion::reset` with the same ids rebuilt at once, a withdrawal, a removed car or a switch of turn; an old first sighting gives no instant release; a second car cannot take over a running episode. The stale replay opens 268's episode, runs `Motion::reset`, rebuilds the same ids with the Cruiser held 5 s and steps real traffic: 268 stays put (0.000 m in 4.5 s) until the hold reaches 10 s and a new episode is proved, then escapes as in the capture.

Hostman, Linux, 13 Dec 2026 (scoped BrakeWatch from 6f10a0f):

| Build | 268 out | 244 out | Cruiser 6 m | Min gap | Key to Cruiser | Hits |
| --- | --- | --- | --- | --- | --- | --- |
| Capture, no hook (witness) | never | never | never | 1.008 m | 2.195 m | 0 |
| Capture, hook | 2.742 s | 7.300 s | 7.717 s | 0.670 m | 1.180 m | 0 |
| Capture, hook, stale reset | 7.725 s | 12.300 s | 12.717 s | 0.671 m | 1.181 m | 0 |
| Current, no hook (live) | never | never | never | 1.008 m | 2.195 m | 0 |
| Current, hook | 2.742 s | 7.300 s | 7.717 s | 0.670 m | 1.180 m | 0 |
| Current, hook, stale reset | 7.725 s | 12.300 s | 12.717 s | 0.671 m | 1.181 m | 0 |

No withdrawal, step under 0.11 m and peak braking 9.5 m/s^2 (car 281 captured at -9.5) in every run. Live under current code: BrakeWatch's box confirmation now applies only inside the paired short dogleg scope, which this junction is not, so the capture's lock forms again without the hook (the e72e48d expectation that 244 leaves first no longer holds). The live lock is reported, not required; only the capture-era control must stay locked, as the witness.
