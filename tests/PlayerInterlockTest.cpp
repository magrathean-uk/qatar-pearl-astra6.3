// Focused check of src/PlayerInterlock.inl (docs/PlayerInterlock.md): the checked opening reverse step for a traffic
// car standing inside the 0.3 m cushion of the standing Cruiser in a two-party wait, its controls, and the hold it
// arms. Uses the real road graph; picks any straight level lane by geometry, never by number.
#include "../src/Motion.cpp"
#include <cmath>
#include <cstdio>

using namespace pearl;
static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { ++failures; std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

int main() {
  auto map = loadMap("assets/pearl.map");
  Motion motion;
  motion.setTrafficDensity(0);
  motion.init(map);
  auto& I = *motion.m;
  using Car = Motion::Impl::Car;
  // A straight lane with room to back 3 m and to stand a car 12 m in.
  int lane = -1;
  for (int i = 0; i < int(I.paths.size()) && lane < 0; ++i) {
    const auto& p = I.paths[i];
    if (p.conn || p.len < 40) continue;
    Smp a = sampleAt(p, 4), b = sampleAt(p, 12), c = sampleAt(p, 20);
    if (dot(a.t, b.t) > 0.9999f && dot(b.t, c.t) > 0.9999f && std::fabs(a.h - c.h) < 0.05f) lane = i;
  }
  CHECK(lane >= 0, "no straight lane");
  if (lane < 0) return 1;
  const Smp at = sampleAt(I.paths[lane], 12);
  auto place = [&](Car& c, uint32_t id, float s) {
    Smp q = sampleAt(I.paths[lane], s);
    c = Car{}; c.id = id; c.path = lane; c.s = s; c.p = q.p; c.yaw = yawOf(q.t); c.h = q.h;
    c.hl = 2.3f; c.hw = 0.9f; c.idle = 6; c.waitingFor = Motion::Impl::kPlayerPass;
  };
  // Stand the Cruiser across the lane, its side 'gap' ahead of the car's nose (or behind its tail), shifted 'along'
  // its own axis. The car waits on the Cruiser and the Cruiser on the car.
  auto scene = [&](float gap, float along, bool ahead) {
    I.cars.assign(1, Car{});
    place(I.cars[0], 77, 12);
    const Car& c = I.cars[0];
    V2 f = fwd2(c.yaw), r = perp(f);
    float side = c.hl + gap + HW;
    I.P.p = c.p + f * (ahead ? side : -side) + r * along;
    I.P.yaw = c.yaw + 1.5707963f; I.P.u = 0; I.P.y = c.h; I.P.slope = 0;
    I.ap.waitingFor = c.id; I.ap.held = 6;
  };
  auto step = [&](float x) { auto [p, yaw, h] = I.backPose(I.cars[0], x); return I.openingBackStep(0, x, p, yaw, h); };
  int accepted = 0, refused = 0;
  for (float gap : {0.08f, 0.15f, 0.246f, 0.29f})
    for (float along : {-1.0f, -0.5f, 0.0f, 0.5f, 1.0f}) {
      scene(gap, along, true);
      // Reversing away from a Cruiser ahead opens the gap: the first half metre may enter the cushion.
      bool ok = step(0.25f) && step(0.5f);
      CHECK(ok, "opening step refused gap=%.3f along=%.1f", gap, along);
      accepted += ok;
      CHECK(!step(0.75f), "accepted beyond half a metre gap=%.3f", gap);
      // Control: the Cruiser behind the car; reversing closes the gap.
      scene(gap, along, false);
      bool closing = step(0.25f);
      CHECK(!closing, "closing step accepted gap=%.3f along=%.1f", gap, along);
      refused += !closing;
    }
  // Controls on the opening case.
  scene(0.2f, 0, true);
  I.P.u = 1.0f;  CHECK(!step(0.25f), "accepted while the Cruiser moves");
  scene(0.2f, 0, true);
  I.ap.waitingFor = 0; CHECK(!step(0.25f), "accepted without the Cruiser waiting on the car");
  scene(0.2f, 0, true);
  I.cars[0].waitingFor = 0; CHECK(!step(0.25f), "accepted without the car waiting on the Cruiser");
  scene(0.2f, 0, true);
  I.cars[0].speed = 0.5f; CHECK(!step(0.25f), "accepted for a moving car");
  scene(0.03f, 0, true);
  CHECK(!step(0.25f), "accepted with the bodies 0.03 m apart");
  scene(0.2f, 0, true);
  { Car q; place(q, 78, 12 - 2 * 2.3f - 0.4f); I.cars.push_back(q); }  // a follower 0.4 m behind: inside its cushion
  CHECK(!step(0.25f), "accepted with a follower inside the reverse cushion");
  // The hold is armed only for a withdrawal from inside the cushion, and never without a planned withdrawal.
  scene(0.2f, 0, true);
  I.cars[0].backLeft = 0; I.holdForCruiser(I.cars[0], -1); CHECK(I.cars[0].giveWay == 0, "hold without withdrawal");
  I.cars[0].backLeft = 1; I.holdForCruiser(I.cars[0], 3); CHECK(I.cars[0].giveWay == 0, "hold for a car partner");
  I.holdForCruiser(I.cars[0], -1);
  CHECK(I.cars[0].giveWay == 4 && I.cars[0].yieldTo == Motion::Impl::kPlayerPass, "hold not armed");
  scene(0.5f, 0, true);
  I.cars[0].backLeft = 1; I.holdForCruiser(I.cars[0], -1); CHECK(I.cars[0].giveWay == 0, "hold armed outside the cushion");
  // Outside the cushion a withdrawal is unchanged by the lateral allowance.
  { std::vector<Motion::Impl::FS> pf{{I.P.p, fwd2(I.P.yaw), 0, 0, lane, at.h}};
    CHECK(I.openedEnough(0, I.cars[0].p, I.cars[0].yaw, I.cars[0].h, pf), "lateral allowance applied outside the cushion");
    scene(0.2f, 0, true);
    pf[0].p = I.P.p; pf[0].t = fwd2(I.P.yaw);
    CHECK(!I.openedEnough(0, I.cars[0].p, I.cars[0].yaw, I.cars[0].h, pf), "lock withdrawal ended inside the allowance"); }
  std::printf("playerinterlock lane=%d accepted=%d refused=%d failures=%d\n", lane, accepted, refused, failures);
  return failures ? 1 : 0;
}
