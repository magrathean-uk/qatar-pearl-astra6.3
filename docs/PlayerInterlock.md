# Player interlock: Cruiser and one traffic car

Two-party stand-off between the standing Cruiser (autopilot) and one traffic car, each waiting on the other for good.
Code: `src/PlayerInterlock.inl` (members of `Motion::Impl`), wired into `backRoom` and `unlockBack` in
`src/Motion.cpp` by a three-hunk hook. Check: `tests/check-playerinterlock.sh` (Linux, needs the hook applied).

## Case
Key 6, seed 12345, frozen trunk a09f697: from t939 to 1860 the Cruiser stood on its lane next to a car on a kinked
turn connector, 921 s standing, 6658.4 m.

First incorrect decision (120 Hz trace): at t938.28 the Cruiser lost the turning car as its leader (the car's body had
left the lane corridor while its rear was still to swing across) and moved up 1.3 m. The car's next connector starts
60 degrees off the previous one; as it rotated onto it, its rear corner came to rest 0.246 m from the Cruiser's nose.
From then on:

- the car is inside the Cruiser's 0.25 m contact bubble (`collide`, stun) and its own corridor holds the Cruiser;
- the Cruiser holds the car as leader at gap 0;
- the pass (`sideLockCheck`) needs the car's sweep to clear by 0.3 m, and the car is already closer;
- the checked withdrawal (`unlockBack` -> `backRoom`) inflates every reverse pose by 0.3 m, so the first 0.25 m
  step is refused, although backing along the car's own path opens the real gap (0.246, 0.246, 0.92, 1.33 m).

## Change
1. `openingBackStep`: in `backRoom` with the Cruiser as partner, a reverse step may overlap the 0.3 m cushion
   around the Cruiser only when the Cruiser stands and waits on this car, the car waits on the Cruiser and stands,
   the real bodies are more than 0.05 m apart, the step is within the first 0.5 m, and the real gap sampled every
   0.125 m along the car's own reverse path never drops below the present gap. Every other car keeps the full
   cushion. The runtime per-step reverse check (0.1 m), `sweptBlocker` and the Cruiser's contact stop are unchanged.
2. `openedEnough`: a withdrawal that began inside the cushion continues until the car also clears the Cruiser's
   planned path by 0.8 m laterally (pure pursuit drifts off the sampled path; with only 0.3 m the Cruiser crept
   forward and closed on the car's swung rear again). Withdrawals starting at 0.3 m or more are unchanged.
3. `holdForCruiser`: such a withdrawal arms the existing hold (`giveWay` 4 s after the car stands, `yieldTo` the
   Cruiser), because the car's wait edge can drop while it reverses. The Cruiser goes past only while its own sweep
   clears the car by 0.4 m (`sideLock`).

No despawn, teleport, timeout, contact suppression or route choice. The car moves only by its own 1 m/s reverse creep
on its own lane. Car-to-car withdrawals (`k >= 0`) are untouched. Manual driving is unaffected.

## Result (Hostman Linux, -O3, full scenery and fixtures, endurance.sh)
| drive | baseline | with hook |
|---|---|---|
| 6-1-12345 | 6658.4 m, 921.0 s stand to end | 13384.1 m, 0 impacts, longest stop 11.0 s (released t950) |
| 6-1-3201 | 13148.7 m | 13148.7 m (identical) |
| G-1-3201 | 15573.1 m | 15573.1 m (identical) |
| G-1-12345 | 11078.0 m, 525.6 s stand | 11078.0 m (identical; a different issue) |
| 9-1-3201, 9-1-12345 | 14621.0, 14685.4 m | identical |
| 7-1-3201, 7-1-12345 | 13222.3, 13296.0 m | identical |

0 fixture contacts and 0 off-road throughout.
