// Dead-end stubs too short to take a car (docs/LaneSupply.md). Pure decision checks; the full-geometry drive is in
// tests/check-lanesupply.sh.
#include "LaneSupply.hpp"
#include <cstdio>
#include <vector>

namespace {
using pearl::lanesupply::Exit;
int failures = 0;
void expect(bool ok, const char* what) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) ++failures;
}
// The observed fork: lane 22.0 m, car at s 12.6 with a 4.2 m body (standing room 6.7 m). Straight on (-0.05 rad,
// connector 10835) reaches a 3.7 m dead end with 0.8 m trim; the right turn (1.37 rad, 10834) reaches a 41 m lane
// that leads on.
constexpr float kStanding = 2 * 2.1f + 2.5f;
Exit stub() { return {10835, false, false, -0.05f, 22.0f - 0.8f - 12.6f, true, 3.7f - 0.8f}; }
Exit onward() { return {10834, false, false, 1.37f, 22.0f - 0.8f - 12.6f, false, 41.0f - 0.8f}; }
}  // namespace

int main() {
  using pearl::lanesupply::cannotHold;
  using pearl::lanesupply::replace;
  expect(cannotHold(stub(), kStanding), "a 2.9 m stub cannot hold a 4.2 m car even when empty");
  expect(replace({stub(), onward()}, 10835, kStanding) == 10834, "observed fork: the right turn replaces the stub");

  // Controls: every other wait stays exactly as before.
  Exit garage = stub(); garage.room = 24.0f - 0.8f;
  expect(!cannotHold(garage, kStanding), "a dead end with standing room is a real destination");
  expect(replace({garage, onward()}, 10835, kStanding) == -1, "a full but adequate dead end keeps the existing wait");
  Exit lane = stub(); lane.deadEnd = false;
  expect(replace({lane, onward()}, 10835, kStanding) == -1, "a short lane with a way on is never replaced");
  expect(replace({onward(), stub()}, 10834, kStanding) == -1, "a car already heading away keeps its choice");
  expect(replace({stub()}, 10835, kStanding) == -1, "no other exit: the hold stays");
  Exit passed = onward(); passed.approach = 0.1f;
  expect(replace({stub(), passed}, 10835, kStanding) == -1, "never a connector the car has reached");
  Exit uturn = onward(); uturn.back = true;
  expect(replace({stub(), uturn}, 10835, kStanding) == -1, "never back onto the same lane");
  Exit stub2 = stub(); stub2.conn = 7; stub2.turn = 1.2f;
  expect(replace({stub(), stub2}, 10835, kStanding) == -1, "never another stub that cannot hold the car");
  Exit roomy = stub2; roomy.room = 10.0f;
  expect(replace({stub(), roomy}, 10835, kStanding) == 7, "a dead end with room is an acceptable alternative");
  expect(replace({stub(), stub2, onward()}, 10835, kStanding) == 10834, "short stubs are skipped among alternatives");

  // Ranking: straightest first, tight bend only as the last resort.
  Exit left = onward(); left.conn = 11; left.turn = -0.4f;
  expect(replace({stub(), onward(), left}, 10835, kStanding) == 11, "straightest alternative wins");
  Exit hairpin = left; hairpin.tight = true; hairpin.turn = -0.1f;
  expect(replace({stub(), hairpin, onward()}, 10835, kStanding) == 10834, "a tight bend loses to a gentle turn");
  expect(replace({stub(), hairpin}, 10835, kStanding) == 11, "a tight bend is still a way out when it is the only one");
  // A longer car needs more room: the same 5 m stub holds a 2.0 m-half-length car but not a 2.6 m one.
  Exit mid = stub(); mid.room = 6.6f;
  expect(!cannotHold(mid, 2 * 2.0f + 2.5f) && cannotHold(mid, 2 * 2.6f + 2.5f), "room is judged per car length");
  std::printf("%s lanesupply %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
  return failures ? 1 : 0;
}
