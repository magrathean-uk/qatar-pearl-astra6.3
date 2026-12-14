// Turn promise (docs/TurnPromise.md), included inside Motion::Impl after BackingPeer.inl.
// A reversing car (unlockBack, easeBack) backs out of a nose-to-side lock to make room for the car waiting on it: the
// retreat is planned so that partner's swept turn clears the reversed pose. The pass rules in sideLockCheck do not
// look at the reversing car's own manoeuvre, so while it is still backing the lower-id rule (the partner's sweep is
// still blocked by the retreat that is clearing it) can hand the pass over that very partner to the reversing car.
// Both then hold right of way across each other's turns: the partner, its corridor cleared by the retreat, creeps
// into its turn; the reversing car turns into it on the pass, its pass drops mid-turn and both stand nose to side for
// good (key 0, seed 3201, ~-1914,-303: 479 on 298 backed 2.23 m for 347 on 300 from 337.575 s, took the pass over 347
// at 337.925 s; 347 crept 0.14 m into 6237; 479 turned at 344.775 s, the pass dropped at 345.05 s, 2.19 m apart, the
// Cruiser held 892 s). On the real map 479's whole turn 6235 cannot clear 347 even where 347 stood at its line, while
// 347's turn 6237 clears 479's reversed pose: the pass went to the car that cannot use it.
// The promise: while a car is reversing, it takes no pass over a car that waits on it (the retreat's partner, the same
// notion as BackingPeer). turnPromiseKeep runs after the decision's pass rules and withdraws only such a pass; nothing
// is granted, no motion is added, every sweep, spacing, signal and brake check stays as it is. Once the retreat ends the
// stock pass rules apply again unchanged. No ids, coordinates, seeds, timers or random draws.
bool turnPromiseOn = true;  // test seam: false gives the stock behaviour exactly

// True when car c, still reversing, holds a pass over the car its retreat is making room for.
bool promiseBroken(const Car& c) const {
  if (c.backLeft <= 0 || !c.passId) return false;
  for (const Car& q : cars)
    if (q.id == c.passId) return q.waitingFor == c.id;
  return false;
}
void turnPromiseKeep(Car& c) {
  if (turnPromiseOn && promiseBroken(c)) c.passId = 0;
}
