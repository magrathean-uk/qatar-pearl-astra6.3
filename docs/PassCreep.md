# Pass creep

Seed 3201, density 1, key 2 (Linux and ARM): the Cruiser stood 845.7 s from about 106 s at the Abraj ramp east end
(-828,-478), where lanes 471 and 472 converge through connectors 6583 and 6584 into one lane.

## Cause

1. Car 221 (on 6583) and car 96 (on 6584) locked nose to nose. At 104.75 s 221 began the existing lock withdrawal
   (`backLeft` 4.4 m) back along its own lane 471, towards the Cruiser following it on 471.
2. The withdrawal ended at 109.25 s with 221's tail 0.203 m from the standing Cruiser's body: clear of the real body,
   but inside the 0.25 m contact bubble of `collide()` ("cars touched by the player stop").
3. That bubble re-arms `stun = 1` on every 5 ms player substep while the bodies stay that close. A stunned car brakes at
   -8 m/s^2 every traffic step, so 221 never moves again; the Cruiser, standing, never moves either, so the bubble
   never lets go.
4. 221 kept its pass over 96 (`passId 96`: 96 stays alongside, so `sideLockCheck` keeps the pass), 96 waits on 221
   (`stoppedFor` grows), and the Cruiser waits on 221 (gap 0.2 m). The pass owner is inert because the stun overrides
   its driver, not because of its pass: `evalDrv` sees no leader (leader -99, gap 1e9, not yielding).
5. With no yield and no leader 221's `idle` stays 0, and with a pass held `unlockBack` and `easeBack` return early,
   so no recovery ever starts and the despawn rule (idle > 60 s) never applies.

## Rule (src/PassCreep.inl)

`passCreepFree(car)` stops the bubble re-arming the stun only when all hold:

- proven stagnation: the autopilot has stood (|u| < 0.3 m/s) at least 4 s (`ap.held`) waiting on this very car;
- the car is ahead of the Cruiser and heading the same way (heading dot > 0.7, its centre more than HL ahead along
  both headings), so driving on opens the gap; never beside, across or facing;
- the bodies do not actually touch (`satObb` on the unpadded boxes); only the 0.25 m bubble is waived;
- the car is not reversing (`backLeft`) or holding (`giveWay`), and is on the Cruiser's deck (1.3 m).

The stun already armed decays as usual (1 s). The car then drives under its ordinary checks: signals, give-ways,
pass sweeps and the swept-body check (`sweptBlocker`). Nothing is skipped, removed, moved or randomised; no place,
key, seed, path or id is special. A human driver never arms `ap.held` (no pilot sweep), so the app's player contact is
unchanged; the rule cannot apply while the Cruiser moves.

## Hook (src/Motion.cpp, lead integrates)

```
-      V2 n; float d; if (satObb(o, mkObb(c.p, c.yaw, c.hl, c.hw), n, d)) c.stun = 1.0f;
+      V2 n; float d; if (satObb(o, mkObb(c.p, c.yaw, c.hl, c.hw), n, d) && !passCreepFree(c)) c.stun = 1.0f;
 #include "CrossWait.inl"
+#include "PassCreep.inl"
```

## Check

`bash tests/check-passcreep.sh` builds tests/PassCreepTest.cpp twice from the 110.000 s snapshot of the instrumented
log (11 cars, lane indices verified against the logged positions, Cruiser at its logged pose and wait):

- before (hook stripped by sed): 221, 96 and the Cruiser stay put 60 s and the stun never lapses;
- after: the stun lapses at 1.33 s, 221 drives 366 m, 96 186 m, the Cruiser 269 m; no hits, no body overlap;
- static gates: refused under 4 s, while the Cruiser rolls or reverses, for a car it is not waiting on, facing,
  across, reversing, holding, in real contact, or behind the Cruiser;
- danger control: a car standing 1.0 m past 221's nose; the stun lapses but 221 stays put, no overlap.

`PASSCREEP_TIMELINE=1` and `PASSCREEP_TRACE=1` print the release timeline and close approaches.

## Limits

- After release the merge resolves through existing mechanisms: 221 is stopped by the swept-body check 0.011 m from 96
  at the merge mouth, 96 withdraws 2.2 m, and the Cruiser stands a further 28.7 s behind 221 before the queue clears.
  That spacing and wait belong to the existing pass at this merge, not to this rule.
- Full 952 s Linux drive, seed 3201, density 1: key 2 now stands 5.7 s here and drives 3719 m (was 1593 m), but stops
  again from 484.5 s at (764,-610) for 467.5 s: a different jam (car 646 standing at a dead end of lane 4155, idle
  54 s, 21 m from the Cruiser so the despawn distance never applies). Keys 0, 4 and 5 are unchanged to the metre.
