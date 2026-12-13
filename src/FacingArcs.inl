// Facing pass void (docs/FacingArcs.md), included inside Motion's Impl.
// A pass lets a driver ignore one stationary car whose body its own swept
// path clears. For two cars facing each other the pass is kept while they
// stay head-on, so it can outlive the turn it was granted for: after a short
// link the passer's next connector can sweep straight into the car it still
// ignores. It then drives up to bare contact (sweptBlocker), where neither
// driver can go on and the waiting car may not withdraw from a passer. Keep a
// facing pass only while the passer's actual sweep still clears that car's
// body. Without it the passer brakes for the car again and the ordinary
// nose-to-nose withdrawal (unlockBack, easeBack) applies. Same-direction
// passes, merges and the Cruiser's own passes are not touched.
bool facingPassVoid(int self, const Car& q) const {
  const Car& c = cars[self];
  if (dot(fwd2(c.yaw), fwd2(q.yaw)) >= -0.5f || q.speed > 0.05f || q.backLeft > 0) return false;
  const int turn = paths[c.path].conn ? c.path : c.nextConn;
  if (turn < 0 || !paths[turn].conn || !paths[q.path].conn) return false;
  return !sweepClear(self, q, 0.0f);
}
