# Short crossing release

Hands-free pilot only. Manual driving and every other vehicle rule are unchanged.

## The lock
Key 6, seed 12345, density 1, full walls (rc23mac, 120 Hz): from 759.4 s to 1320 s the Cruiser stood at (-2501.28, 179.71) on the 3.9 m link 1301 (next 8504) and car 952 stood 1.8 m into its tight right turn 8501 (lane 1302 to 4926).

- At 757.4 s car 952 was turning off the northbound lane while the Cruiser came south on the opposing lane at 8 m/s. The car's lane corridor caught the oncoming Cruiser and the car stopped hard early in the turn, with its tail angled towards the opposing lane.
- The Cruiser rolled on past that tail and stopped with its left flank 0.225 m from the car's rear corner. That is inside the 0.25 m bubble in which `collide()` stuns a car, so the car could not move again.
- The car's corridor (symmetric in length) still held the Cruiser, just behind its tail, as leader at gap 0. The Cruiser's corridor held the car's tail, beside its own rear half, as leader at gap 1.
- No existing release applied. The car's pass past the standing Cruiser needs it alongside or head-on and a 0.3 to 0.35 m sweep. The Cruiser's pass needs a 0.25 to 0.35 m sweep. `brakeForTraffic` keeps 0.55 m for a car that waits on the Cruiser. Neither could back off.

## The release
`src/ShortCrossing.inl` (inside Motion's Impl) and `src/ShortCrossing.hpp` (pure geometry). The Cruiser takes its existing pass (`ap.passId`) past the car only when all of these hold:

- Hands-free pilot running (`pilotSweep` present), Cruiser standing (|u| < 0.05 m/s) for over 4 s and waiting on that car; no other pass held.
- The car is standing for over 4 s on a junction connector, waiting on the Cruiser as its leader, not reversing, not passing, on the same deck, within 8 m.
- Headings within 30 degrees of square.
- The whole car lies beyond the Cruiser's flank on one side, nose pointing away from it (a tail beside the Cruiser).
- The Cruiser's own predicted sweep (`pilotSweep`, 0.25 m footprints, each interval checked at four intermediate poses) starts more than 0.2 m from the car and never comes closer than the present separation less 1 cm, nor within 0.2 m. The 1 cm covers the settling of the predicted heading (measured: 0.225 m now, 0.224 m least).

While the same geometry holds and the car still stands, the release is renewed each decision and `brakeForTraffic` skips that one car. Once any condition fails (normally the car stops waiting on the moving Cruiser) the release ends and the existing rules apply again. Physical contact is still resolved by `collide()`, which counts any hit.

No ids, places, times or seeds. No random draws, no teleport, no reversing, no change to collision or stun margins, no route change, no traffic change.

## Hook (lead applies)
`hook.patch` in the job folder: include the header after `NobiliCourtFit.hpp`, include the `.inl` before `brakeForTraffic`, skip the released car at the top of the `brakeForTraffic` loop, and call `shortCrossingPilot(o)` right after the Cruiser's existing pass keep, re-evaluating `o` when it grants.

## Checks
`tests/check-shortcrossing.sh`: the recorded pose pair, the floor, contact, drift towards the tail, approach from behind, opposing, following, nose-in, ahead and straddling cases.
