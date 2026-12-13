# Facing pass void

Included inside `Motion::Impl` from `src/FacingArcs.inl`; hooked into
`sideLockCheck` by one condition (job hook.patch against cruiseBack25, base 009c793).

## Measured lock

Linux endurance, key 1, seed 12345, density 1 (`1-1-12345.log`): from 1689.75 s to
the end at 1860 s two cars stood nose to nose on facing connectors, the passer on a
tight right turn (s 1.6/6.0, yaw -58) and the oncoming car (s 2.8/8.5, yaw 112). The
passer held a pass on the oncoming car. Neither could move, and the Cruiser,
queued behind the oncoming car's queue, stood 176.8 s.

How it formed (replayed at 120 Hz with fixtures):

1. 1678 s: the passer, on its first turn, met the oncoming car head-on. After 4 s the
   higher id withdrew 0.75 m (unlockBack) and the passer took a pass (its sweep then
   cleared the oncoming car).
2. 1685 s: the passer finished that turn, crossed a 3.0 m link and drew its next turn.
   That turn sweeps straight into the same oncoming car (sweep at 0 m margin blocked).
   The pass was still kept, because pass keeping only asks whether the two cars are
   still head-on within 10 m.
3. 1689.75 s: ignoring that car as a leader, the passer drove its new turn up to bare
   contact, where `sweptBlocker` stopped it. Each now waits on the other. The waiting
   car may not withdraw from a car holding a pass (`unlockBack` requires no pass), and
   the passer does not withdraw while it holds one. No gap, no exit.

## Rule

A facing pass (the two headings more than 120 degrees apart) on a stationary,
non-reversing car that stands on a connector, held by a driver on or about to take a
connector, is kept only while the passer's actual swept path (`sweepClear`, 0 m margin,
the usual meeting step) still clears that car's body. Otherwise the pass ends at the
next decision. The passer brakes for the car again in good time, the pair forms the
ordinary two-car wait cycle and the existing withdrawal (`unlockBack`, or `easeBack`
with its follower line when the Cruiser is in the cycle) makes room. No pass can be
re-granted while the sweep is blocked, because every grant needs a clear sweep.

Not affected: same-direction passes and merges (heading test), passes on moving or
reversing cars, the Cruiser's passes (`kPlayerPass` returns earlier), metering,
TurnStand, route choice, RNG and the public driver. Contact checks are unchanged.
Cost: one sweep per decision only while a car holds a facing pass.

## Evidence

- Same build as the endurance lane, 120 Hz, real collision geometry and 17466 fixtures:
  key 1 seed 12345 1860 s went from 12035.9 m, 176.8 s longest stop ending at 1860 s,
  to 12970.1 m, 14.2 s longest stop. The other seven drives of the baseline matrix
  (seeds 12345 and 3201, keys 0 1 2 5) are byte-identical in the summary. 0 impacts,
  0 fixture contacts.
- `tests/check-facingarcs.sh` (Linux): controls keep a pass whose sweep clears, a
  same-direction pass and a pass on a moving car; the regression drops the carried
  pass and replays both drivers plus a queued follower through the 120 Hz driver until
  the passer finishes its next turn, with no contact. Against the snapshot without the
  hook the regression fails.
