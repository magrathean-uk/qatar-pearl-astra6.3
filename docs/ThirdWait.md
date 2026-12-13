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
- The same cycle is seen again 0.25 s later, after every driver has made a fresh decision, so a stale wait edge never triggers it.
- The Cruiser faces against the exit lane (heading dot below -0.7) and stands at least 2 m across it, the same lateral test traffic bodies get.
- The turn's full swept path from the car's position through the connector, plus its length and 3 m beyond, keeps the 0.4 m pass clearance from the Cruiser's body at 0.125 m steps on the same deck.

Every other check stays: traffic on the exit lane, other bodies standing in the exit, conflicts, exit sweep, crossing and loop rules, car following, pair braking, swept steps and the player's own decisions. The release holds while the same car finishes its approach on the same turn, the Cruiser stays still and the geometry stays clear. No reverse movement, route change, random draw, id, seed, road or coordinate is involved.

## Replay

`bash tests/check-thirdwait.sh` (Linux, after applying the hook) builds one probe four times in scratch copies: with and without the hook, against the current BrakeWatch and against the capture's (the box test removed). The probe restores the 11 captured drivers and the Cruiser at 230.0 s, finds the paths by measured endpoints, then checks decisions and runs 40 s at 120 Hz, measuring full rectangles at both ends and the midpoint of every step.

Decisions: the room is released in the proven cycle only after confirmation. It stays closed for a short hold, a moving Cruiser, a Cruiser facing along the exit, a Cruiser in the exit lane, a Cruiser 0.8 m closer to the swept turn, an open wait, a moving car not yet released, a fresh stop, a withdrawal, another route and a car standing in the exit. A reordered fleet gives the same release.

| Build | 268 out | 244 out | Cruiser 6 m | Min gap | 268/244/229 to Cruiser | Step | Hits |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Capture, no hook | never | never | never | 1.008 m | 2.195 m | 0.106 m | 0 |
| Capture, hook | 2.742 s | 7.300 s | 7.717 s | 0.670 m | 1.180 m | 0.094 m | 0 |
| Current, no hook | 10.325 s | 3.017 s | 3.167 s | 0.677 m | 2.195 m | 0.102 m | 0 |
| Current, hook | 10.325 s | 3.017 s | 3.167 s | 0.677 m | 2.195 m | 0.102 m | 0 |

No withdrawal in any run. Peak braking is 9.5 m/s^2 in all four, from car 281 captured at -9.5. With the current BrakeWatch this standstill no longer forms; 244 leaves first and the hook changes nothing. The hook removes the remaining false edge, the Cruiser in the opposing lane, wherever it closes a stopped cycle.
