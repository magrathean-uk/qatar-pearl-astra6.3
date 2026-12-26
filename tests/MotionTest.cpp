// Motion tests: synthetic city, deterministic. Build: see tests/check-motion.sh
#include "../src/Motion.hpp"
#include <chrono>
#include <unordered_map>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <functional>
using namespace pearl;
static int fails = 0, checks = 0;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { fails++; std::printf("FAIL %s:%d %s | ", __FILE__, __LINE__, #cond); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static int64_t nid = 1;
static Way mk(std::vector<Vec3> pts, std::initializer_list<std::pair<const char*, const char*>> tags, bool closed = false) {
  Way w; w.id = nid++; w.pts = std::move(pts); w.closed = closed; for (auto& t : tags) w.tags[t.first] = t.second; return w;
}
static Vec3 P(float x, float z) { return {x, 0, z}; }
static void rect(MapData& m, float x0, float z0, float x1, float z1, const char* key, const char* val) {
  m.ways.push_back(mk({P(x0, z0), P(x1, z0), P(x1, z1), P(x0, z1)}, {{key, val}}, true));
}
// grid x in {-300..300 step 150}, z in {0,150,300}; primary z=150; roundabout at (450,300) r=20; bridge x=-300 z 0..300; long straight z=1000
static MapData city() {
  MapData m;
  std::vector<float> xs{-300, -150, 0, 150, 300}, zs{0, 150, 300};
  for (float z : zs) {
    std::vector<Vec3> pts; for (float x : xs) pts.push_back(P(x, z));
    if (z == 300) pts.push_back(P(430, 300));
    if (z == 150) m.ways.push_back(mk(pts, {{"highway", "primary"}, {"lanes", "4"}}));
    else m.ways.push_back(mk(pts, {{"highway", "residential"}}));
  }
  for (float x : {-150.f, 0.f, 150.f, 300.f}) {
    std::vector<Vec3> pts; for (float z : zs) pts.push_back(P(x, z));
    if (x == 150) m.ways.push_back(mk(pts, {{"highway", "residential"}, {"parking:lane:right", "parallel"}}));
    else m.ways.push_back(mk(pts, {{"highway", "residential"}}));
  }
  m.ways.push_back(mk({P(-300, 0), P(-300, 100), P(-300, 200), P(-300, 300)}, {{"highway", "secondary"}, {"bridge", "yes"}, {"layer", "1"}}));  // roundabout (north-up clockwise in the data on purpose: motion must fix it)
  std::vector<Vec3> ring;
  for (int k = 0; k < 16; k++) { float a = -2 * 3.14159265f * k / 16 + 3.14159265f; ring.push_back(P(450 + 20 * std::cos(a), 300 + 20 * std::sin(a))); }
  m.ways.push_back(mk(ring, {{"highway", "residential"}, {"junction", "roundabout"}}, true));
  m.ways.push_back(mk({P(430, 300), P(450 + 0, 300)}, {{"highway", "residential"}}));  // dummy stub (shares ring vertex 430,300)
  m.ways.back().pts = {P(430, 300), P(430, 300)}; m.ways.pop_back();
  m.ways.push_back(mk({P(450, 280), P(450, 200), P(450, 100)}, {{"highway", "residential"}}));
  m.ways.push_back(mk({P(470, 300), P(560, 300)}, {{"highway", "residential"}}));
  m.ways.push_back(mk({P(450, 320), P(450, 420)}, {{"highway", "residential"}}));
  // spur to a lagoon (dead end at the water)
  m.ways.push_back(mk({P(0, 300), P(0, 380), P(0, 440)}, {{"highway", "residential"}}));
  rect(m, -60, 450, 60, 560, "natural", "water");
  rect(m, -20, 335, 20, 335 + 0.1f, "barrier", "wall");
  // buildings in blocks
  rect(m, 20, 20, 130, 130, "building", "yes");
  rect(m, 170, 20, 280, 130, "building", "yes");
  rect(m, -130, 170, -20, 280, "building", "yes");
  rect(m, 20, 170, 130, 280, "building", "yes");
  // an arch: building spanning the road z=150 between x=-100..-60 would drop edges inside the carriageway
  rect(m, -100, 130, -60, 170, "building", "yes");
  rect(m, 600, 280, 660, 320, "amenity", "parking");
  // long dyno straight
  m.ways.push_back(mk({P(-2000, 1000), P(0, 1000), P(3000, 1000)}, {{"highway", "primary"}, {"lanes", "4"}}));
  // L-shaped single way with a hard 90 degree interior vertex (corner rounding test)
  m.ways.push_back(mk({P(-200, 3000), P(0, 3000), P(0, 3200)}, {{"highway", "residential"}}));
  m.ways.push_back(mk({P(-2000, 1200), P(3000, 1200)}, {{"highway", "primary"}, {"lanes", "4"}}));
  rect(m, 500, 1190, 560, 1195, "building", "yes");  // wall-ish building beside the second straight? keeps car off
  rect(m, 1500, 1190 - 60, 1600, 1170, "building", "yes");
  rect(m, -340, 5, -280, 13, "natural", "water");  // canal under the low end of the bridge x=-300; long edges cross the deck off-centre (added last: keeps way ids)
  return m;
}
// One-way circuit with a side road that lands between the two lanes of the main road at the origin: the junction shape
// whose merge holds are timed by the traffic clock (src/MergeGrid.inl).
static MapData mergeCircuit() {
  MapData m;
  m.ways.push_back(mk({P(-200, 0), P(0, 0)}, {{"highway", "primary"}, {"lanes", "2"}, {"oneway", "yes"}}));
  m.ways.push_back(mk({P(0, 0), P(200, 0)}, {{"highway", "primary"}, {"lanes", "2"}, {"oneway", "yes"}}));
  m.ways.push_back(mk({P(200, 0), P(200, 160), P(-160, 160), P(-200, 160), P(-200, 0)}, {{"highway", "primary"}, {"lanes", "2"}, {"oneway", "yes"}}));
  m.ways.push_back(mk({P(-160, 160), P(-160, 64), P(0, 0)}, {{"highway", "residential"}, {"oneway", "yes"}}));
  return m;
}
struct Sim {
  Motion mo; MapData map;
  explicit Sim(bool traffic = false) { map = city(); mo.init(map); mo.setTrafficDensity(traffic ? 1.0f : 0.0f); }
  void run(float secs, const std::function<Controls(const Motion&)>& f, float dt = 1.0f / 60) {
    for (float t = 0; t < secs; t += dt) mo.step(dt, f(mo));
  }
};
// Gap between two bodies as full-sized oriented rectangles, negative when they overlap (as in QueueRecoveryTest.cpp).
static float separation(const Pose& a, CarDims ad, const Pose& b, CarDims bd) {
  Vec3 af = forward(a.yaw), ar = right(a.yaw), bf = forward(b.yaw), br = right(b.yaw);
  if (length(b.p - a.p) > 12) return 100;  // longer than any two bodies reach
  float gap = -100;
  for (Vec3 axis : {af, ar, bf, br}) {
    float spanA = ad.length * std::fabs(dot(axis, af)) + ad.width * std::fabs(dot(axis, ar));
    float spanB = bd.length * std::fabs(dot(axis, bf)) + bd.width * std::fabs(dot(axis, br));
    gap = std::max(gap, std::fabs(dot(b.p - a.p, axis)) - (spanA + spanB) * 0.5f);
  }
  return gap;
}
// Traffic counts as overlapping when the drawn bodies meet by more than this, in metres.
constexpr float overlapTolerance = 0;
// A blind drive into traffic presses the bodies together before the contact is resolved. Deeper than this is a body
// inside another, and that may last for fewer than maxPressed steps of the app (0.13 s).
constexpr float pressTolerance = 0.2f;
constexpr size_t maxPressed = 16;
constexpr CarDims cruiser{4.95f, 1.98f};
// The app always steps at 1/120 s and traffic takes the whole step, so every case with traffic or the autopilot runs at
// that rate. The player's vehicle is substepped, so the manual cases may use a longer step.
constexpr float appStep = 1.0f / 120;
struct Overlaps {  // over all pairs of traffic cars
  size_t samples = 0; float closest = 100;
  void add(const std::vector<TrafficCar>& tr, float t) {
    for (size_t i = 0; i < tr.size(); i++) for (size_t j = i + 1; j < tr.size(); j++) {
      const float gap = separation(tr[i].pose, carDims(tr[i].style), tr[j].pose, carDims(tr[j].style));
      closest = std::min(closest, gap);
      if (gap < -overlapTolerance && samples++ < 4)
        std::printf("  overlap %.3f m t=%.1f A(%.1f,%.1f yaw %.2f v %.1f) B(%.1f,%.1f yaw %.2f v %.1f)\n", -gap, t, tr[i].pose.p.x, tr[i].pose.p.z, tr[i].pose.yaw, tr[i].pose.speed, tr[j].pose.p.x, tr[j].pose.p.z, tr[j].pose.yaw, tr[j].pose.speed);
    }
  }
};

int main() {
  // 1. acceleration, braking, top speed on the dyno straight
  {
    Sim s; s.mo.reset(P(-1500, 1005.5f), 3.14159265f / 2);
    float t100 = -1; float t = 0; int maxGear = 0, shifts = 0, lastGear = 1;
    for (; t < 40; t += 1.0f / 60) {
      Controls c; c.throttle = 1; s.mo.step(1.0f / 60, c);
      if (t100 < 0 && s.mo.player().speed * 3.6f >= 100) t100 = t;
      maxGear = std::max(maxGear, s.mo.telemetry().gear);
      if (t100 < 0 && s.mo.telemetry().gear != lastGear) { shifts++; lastGear = s.mo.telemetry().gear; }
    }
    float v = s.mo.player().speed;
    std::printf("0-100 %.2fs, top after 40s %.1f km/h gear %d\n", t100, v * 3.6f, maxGear);
    CHECK(t100 > 6.0f && t100 < 10.5f, "0-100 %.2f", t100);
    CHECK(v * 3.6f > 190 && v * 3.6f < 215, "top %.1f", v * 3.6f);
    CHECK(maxGear >= 8, "gear %d", maxGear);
    CHECK(shifts >= 3 && shifts <= 12, "shifts %d", shifts);
    // brake 100 -> 0
    s.mo.reset(P(-1500, 1005.5f), 3.14159265f / 2);
    for (t = 0; t < 30 && s.mo.player().speed < 27.7f; t += 1.0f / 60) { Controls c; c.throttle = 1; s.mo.step(1.0f / 60, c); }
    for (int i = 0; i < 60; i++) { Controls c; c.throttle = 0.25f; s.mo.step(1.0f / 60, c); }  // settle near 100
    Vec3 pb = s.mo.player().p; float vb = s.mo.player().speed;
    for (t = 0; t < 10 && s.mo.player().speed > 0.01f; t += 1.0f / 60) { Controls c; c.brake = 1; s.mo.step(1.0f / 60, c); }
    float dist = s.mo.player().p.x - pb.x;
    std::printf("brake from %.1f km/h: %.1f m in %.2fs\n", vb * 3.6f, dist, t);
    float scaled = dist * (27.78f * 27.78f) / (vb * vb);
    CHECK(scaled > 34 && scaled < 50, "100-0 distance %.1f", scaled);
    CHECK(std::fabs(s.mo.player().speed) < 0.1f, "stopped");
    // hold on stop, no drift
    float xs = s.mo.player().p.x; for (int i = 0; i < 120; i++) { Controls c; c.brake = 0.3f; s.mo.step(1.0f / 60, c); }
    CHECK(std::fabs(s.mo.player().p.x - xs) < 0.05f, "held");
    // reverse
    s.mo.reset(P(-1500, 1005.5f), 3.14159265f / 2);
    for (t = 0; t < 4; t += 1.0f / 60) { Controls c; c.throttle = 1; c.reverse = true; s.mo.step(1.0f / 60, c); }
    std::printf("reverse speed after 4s %.2f m/s\n", s.mo.player().speed);
    CHECK(s.mo.player().speed < -3.0f && s.mo.player().p.x < -1500, "reverse");
  }
  // 2. steering
  {
    Sim s; s.mo.reset(P(-1500, 1005.5f), 3.14159265f / 2);
    for (float t = 0; t < 12; t += 1.0f / 60) { Controls c; c.throttle = s.mo.player().speed < 15 ? 0.6f : 0.12f; s.mo.step(1.0f / 60, c); }
    float yaw0 = s.mo.player().yaw; float lg = 0;
    for (float t = 0; t < 3; t += 1.0f / 60) { Controls c; c.turn = 1; c.throttle = 0.12f; s.mo.step(1.0f / 60, c); lg = std::max(lg, std::fabs(s.mo.telemetry().latG)); }
    float dyaw = s.mo.player().yaw - yaw0;
    std::printf("15 m/s full right 3s: yaw %.2f rad, peak lat %.2f g, roll %.3f\n", dyaw, lg, s.mo.player().roll);
    CHECK(dyaw > 0.2f && dyaw < 2.5f, "yaw right %.2f", dyaw);
    CHECK(lg > 0.2f && lg < 1.0f, "lat g %.2f", lg);
    CHECK(s.mo.player().roll < 0, "rolls to the outside (left) in a right turn: %.3f", s.mo.player().roll);
    for (float t = 0; t < 4; t += 1.0f / 60) { Controls c; c.throttle = 0.1f; s.mo.step(1.0f / 60, c); }
    CHECK(std::fabs(s.mo.player().steer) < 0.01f, "steering returns to centre");
    // turning circle at walking speed
    s.mo.reset(P(-1500, 1005.5f), 3.14159265f / 2);
    float minX = 1e9, maxX = -1e9, minZ = 1e9, maxZ = -1e9;
    for (float t = 0; t < 18; t += 1.0f / 60) {
      Controls c; c.turn = 1; c.throttle = s.mo.player().speed < 2.8f ? 0.2f : 0; c.brake = s.mo.player().speed > 3.2f ? 0.2f : 0; s.mo.step(1.0f / 60, c);
      if (t > 6) { Vec3 p = s.mo.player().p; minX = std::min(minX, p.x); maxX = std::max(maxX, p.x); minZ = std::min(minZ, p.z); maxZ = std::max(maxZ, p.z); }
    }
    std::printf("turning circle diameter %.1f x %.1f m\n", maxX - minX, maxZ - minZ);
    CHECK(maxX - minX > 9.5f && maxX - minX < 17.0f, "circle %.1f", maxX - minX);
    // handbrake slide at speed produces slip but stays finite
    s.mo.reset(P(-1500, 1005.5f), 3.14159265f / 2);
    for (float t = 0; t < 8; t += 1.0f / 60) { Controls c; c.throttle = 0.8f; s.mo.step(1.0f / 60, c); }
    for (float t = 0; t < 3; t += 1.0f / 60) { Controls c; c.turn = 0.8f; c.handbrake = true; s.mo.step(1.0f / 60, c); }
    Pose pp = s.mo.player(); CHECK(std::isfinite(pp.p.x) && std::isfinite(pp.yaw), "finite after handbrake");
  }
  // 3. collisions: building, water, parked car, barrier
  {
    Sim s;
    s.mo.reset(P(75, 140), 0);  // free ground just south of the building, facing north
    int hits0 = s.mo.telemetry().hits;
    for (float t = 0; t < 6; t += 1.0f / 60) { Controls c; c.throttle = 0.7f; s.mo.step(1.0f / 60, c); }
    Pose p = s.mo.player();
    std::printf("building: z=%.2f speed=%.2f hits=%d\n", p.p.z, p.speed, s.mo.telemetry().hits);
    CHECK(s.mo.telemetry().hits > hits0, "hit building");
    CHECK(p.p.z > 130.0f, "stayed outside building z=%.2f", p.p.z);
    // water: dead-end spur heading south at x=0
    s.mo.reset(P(0, 380), 3.14159265f);
    for (float t = 0; t < 14; t += 1.0f / 60) { Controls c; c.throttle = 0.8f; s.mo.step(1.0f / 60, c); }
    Pose q = s.mo.player(); std::printf("water: z=%.2f\n", q.p.z);
    CHECK(q.p.z < 450.5f, "stopped at water edge z=%.2f", q.p.z);
    // the arch: building straddling the primary road must not block it
    s.mo.reset(P(-130, 156), 3.14159265f / 2);
    for (float t = 0; t < 12; t += 1.0f / 60) { Controls c; c.throttle = s.mo.player().speed < 8 ? 0.4f : 0.1f; c.turn = 0; s.mo.step(1.0f / 60, c); }
    std::printf("arch: x=%.1f\n", s.mo.player().p.x);
    CHECK(s.mo.player().p.x > -55, "drove through the arch x=%.1f", s.mo.player().p.x);
  }
  // 4. parked cars exist, collide, and are beside the road
  {
    Sim s; const auto& pk = s.mo.parked();
    std::printf("parked cars: %zu\n", pk.size());
    CHECK(pk.size() >= 20, "parked %zu", pk.size());
    int onr = 0; for (auto& c : pk) if (s.mo.onRoad(c.pose.p)) onr++;
    CHECK(onr == 0, "parked cars on carriageway: %d", onr);
    // drive into one head-on along x=150 parking lane (right side of southbound travel is west... use first parked car)
    // way ids come from a counter shared by every Sim, so pick a car with a clear 16 m run-up rather than the first one
    Pose c0; bool found = false;
    for (auto& c : pk) {
      if (std::fabs(c.pose.p.x - 150) >= 6 || c.pose.p.z <= 20 || c.pose.p.z >= 140) continue;
      bool clear = true;
      for (auto& o : pk) if (&o != &c && std::fabs(o.pose.p.x - c.pose.p.x) < 3 && o.pose.p.z < c.pose.p.z && o.pose.p.z > c.pose.p.z - 17) clear = false;
      if (clear) { c0 = c.pose; found = true; break; }
    }
    CHECK(found, "parked car on x=150");
    if (found) {
      Vec3 start = {c0.p.x, 0, c0.p.z - 12}; s.mo.reset(start, 0);
      // face the car: yaw so car is ahead
      float yaw = std::atan2(c0.p.x - start.x, -(c0.p.z - start.z)); s.mo.reset(start, yaw);
      for (float t = 0; t < 8; t += 1.0f / 60) { Controls c; c.throttle = 0.5f; s.mo.step(1.0f / 60, c); }
      std::printf("parked collision hits=%d dist=%.2f\n", s.mo.telemetry().hits, std::hypot(s.mo.player().p.x - c0.p.x, s.mo.player().p.z - c0.p.z));
      CHECK(s.mo.telemetry().hits >= 1, "hit parked car");
      CHECK(std::hypot(s.mo.player().p.x - c0.p.x, s.mo.player().p.z - c0.p.z) > 3.0f, "not inside parked car");
    }
  }
  // 5. spawnNear lane compliance, onRoad, bridge height
  {
    Sim s; Pose e = s.mo.spawnNear(P(75, 3), 3.14159265f / 2);   // residential z=0 heading east: right lane is south (+z)
    std::printf("spawn east: z=%.2f yaw=%.2f\n", e.p.z, e.yaw);
    CHECK(e.p.z > 0.8f && e.p.z < 2.2f, "right-hand lane z=%.2f", e.p.z);
    Pose w = s.mo.spawnNear(P(75, 3), -3.14159265f / 2);
    CHECK(w.p.z < -0.8f && w.p.z > -2.2f, "west-bound lane z=%.2f", w.p.z);
    CHECK(s.mo.onRoad(P(75, 0)) && !s.mo.onRoad(P(75, 20)), "onRoad");
    float hb = s.mo.groundHeight(P(-300, 120), 0);
    std::printf("bridge deck height %.2f\n", hb);
    CHECK(hb > 4.0f, "bridge height %.2f", hb);
    s.mo.reset(P(-300, 120), 0); s.mo.step(0.05f, Controls{});
    CHECK(s.mo.player().p.y > 4.0f, "player on deck y=%.2f", s.mo.player().p.y);
    CHECK(s.mo.groundHeight(P(-300, 2), 0) < 1.0f, "ramp start low");
  }
  // 5b. a canal polygon whose edges cross the bridge deck must not wall it off
  {
    Sim s; s.mo.reset(P(-298.5f, 1.5f), 3.14159265f);
    for (float t = 0; t < 8; t += 1.0f / 60) { Controls c; c.throttle = s.mo.player().speed < 8 ? 0.4f : 0.1f; s.mo.step(1.0f / 60, c); }
    std::printf("bridge over canal: z=%.1f hits=%d\n", s.mo.player().p.z, s.mo.telemetry().hits);
    CHECK(s.mo.player().p.z > 40 && s.mo.telemetry().hits == 0, "crossed canal on bridge z=%.1f hits=%d", s.mo.player().p.z, s.mo.telemetry().hits);
  }
  // 6. traffic: population, lanes, no overlaps, no running through a stationary player
  {
    Sim s(true); Pose sp = s.mo.spawnNear(P(75, 150), 3.14159265f / 2); s.mo.reset(sp.p, sp.yaw);
    auto t0 = std::chrono::steady_clock::now();
    size_t maxN = 0, off = 0, samples = 0; Overlaps overlaps, player; float vsum = 0; size_t vn = 0;
    float minDistPlayer = 1e9;
    for (float t = 0; t < 180; t += appStep) {
      s.mo.step(appStep, Controls{});  // player stays put in his lane, brake off but speed 0 (rolling resistance holds)
      auto& tr = s.mo.traffic(); maxN = std::max(maxN, tr.size()); overlaps.add(tr, t);
      for (size_t i = 0; i < tr.size(); i++) {
        samples++; if (!s.mo.onRoad(tr[i].pose.p)) off++;
        vsum += tr[i].pose.speed; vn++;
        const float gap = separation(tr[i].pose, carDims(tr[i].style), s.mo.player(), cruiser);
        player.closest = std::min(player.closest, gap); if (gap < -overlapTolerance) player.samples++;
        minDistPlayer = std::min(minDistPlayer, std::hypot(tr[i].pose.p.x - s.mo.player().p.x, tr[i].pose.p.z - s.mo.player().p.z));
      }
    }
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / (180 * 120);
    std::printf("step cost with traffic + checks %.3f ms\n", ms);
    std::printf("traffic: max %zu cars, off-road %zu/%zu, avg speed %.2f, car-car overlaps %zu (closest %.3f m), player overlaps %zu (closest %.3f m), min dist %.2f\n", maxN, off, samples, vn ? vsum / vn : 0, overlaps.samples, overlaps.closest, player.samples, player.closest, minDistPlayer);
    CHECK(maxN >= 6, "population %zu", maxN);
    CHECK(off * 100 <= samples, "traffic off road %zu/%zu", off, samples);
    CHECK(overlaps.samples == 0, "car-car overlaps %zu, deepest %.3f m", overlaps.samples, -overlaps.closest);
    CHECK(player.samples == 0, "traffic ran into the player %zu, deepest %.3f m", player.samples, -player.closest);
    CHECK(vn && vsum / vn > 1.5f, "traffic flows");
  }
  // 7. autopilot drives the route, with traffic, through junctions
  {
    Sim s(true); Pose sp = s.mo.spawnNear(P(-140, 3), 3.14159265f / 2); s.mo.reset(sp.p, sp.yaw);
    Pose p0 = s.mo.player(); size_t on = 0, n = 0; float maxLat = 0, dist = 0, maxSpeed = 0; Vec3 prev = p0.p; float yawAcc = 0, yprev = p0.yaw;
    for (float t = 0; t < 150; t += appStep) {
      Controls c = s.mo.autopilot(); s.mo.step(appStep, c);
      Pose p = s.mo.player(); n++; if (s.mo.onRoad(p.p)) on++;
      if (s.mo.telemetry().collided) { double nd = 1e9; for (auto& q : s.mo.traffic()) nd = std::min(nd, (double)std::hypot(q.pose.p.x - p.p.x, q.pose.p.z - p.p.z)); std::printf("  autopilot hit t=%.1f at (%.1f,%.1f) yaw %.2f v %.1f impact %.2f nearest traffic %.1f\n", t, p.p.x, p.p.z, p.yaw, p.speed, s.mo.telemetry().impact, nd); }
      maxLat = std::max(maxLat, std::fabs(s.mo.telemetry().latG)); maxSpeed = std::max(maxSpeed, p.speed);
      dist += std::hypot(p.p.x - prev.x, p.p.z - prev.z); prev = p.p;
      float dy = p.yaw - yprev; while (dy > 3.14159f) dy -= 6.28318f; while (dy < -3.14159f) dy += 6.28318f; yawAcc += std::fabs(dy); yprev = p.yaw;
    }
    std::printf("autopilot 150s: %.0f m, on-road %.1f%%, max lat %.2f g, max speed %.1f, total yaw change %.2f rad, hits %d\n", dist, 100.0 * on / n, maxLat, maxSpeed, yawAcc, s.mo.telemetry().hits);
    CHECK(dist > 400, "distance %.0f", dist);
    CHECK(on * 100 >= n * 98, "on-road %.1f%%", 100.0 * on / n);
    CHECK(s.mo.telemetry().hits == 0, "autopilot collided %d times", s.mo.telemetry().hits);
    CHECK(maxLat < 0.8f, "lat g %.2f", maxLat);
    CHECK(maxSpeed > 5.0f, "speed");
  }
  // 6b. the player drives blindly into oncoming traffic: contacts are resolved, nobody passes through
  {
    Sim s(true); s.mo.reset(P(-280, 146), 3.14159265f / 2);   // eastbound in the westbound lane of the primary road
    size_t pen = 0; int hits = 0; float deepest = 100;
    for (float tt = 0; tt < 90; tt += appStep) {
      Controls c; c.throttle = s.mo.player().speed < 12 ? 0.5f : 0.1f; s.mo.step(appStep, c);
      for (auto& q : s.mo.traffic()) {
        const float gap = separation(q.pose, carDims(q.style), s.mo.player(), cruiser);
        deepest = std::min(deepest, gap); if (gap < -pressTolerance) pen++;
      }
    }
    hits = s.mo.telemetry().hits;
    std::printf("head-on run: hits %d, %zu samples pressed deeper than %.2f m, closest %.3f m, x=%.0f\n", hits, pen, pressTolerance, deepest, s.mo.player().p.x);
    CHECK(pen < maxPressed, "player more than %.2f m inside traffic for %zu steps", pressTolerance, pen);
    CHECK(hits >= 1, "no contact: the oncoming lane was empty");
  }
  // 7b. free flow with the player out of the way
  {
    Sim s(true); s.mo.reset(P(-75, 75), 0);
    size_t n = 0, slow = 0, maxN = 0; Overlaps overlaps; float vs = 0;
    for (float tt = 0; tt < 240; tt += appStep) {
      s.mo.step(appStep, Controls{});
      auto& tr = s.mo.traffic(); maxN = std::max(maxN, tr.size());
      if (tt <= 30) continue;
      overlaps.add(tr, tt);
      for (size_t i = 0; i < tr.size(); i++) {
        n++; vs += tr[i].pose.speed; if (tr[i].pose.speed < 0.3f) slow++;
      }
    }
    if (slow * 100 >= n * 35) std::printf("%s", s.mo.debugState().c_str());
    std::printf("free flow: max %zu cars, mean speed %.2f m/s, stationary %.1f%%, overlaps %zu (closest %.3f m)\n", maxN, vs / std::max<size_t>(n, 1), 100.0 * slow / std::max<size_t>(n, 1), overlaps.samples, overlaps.closest);
    CHECK(vs / std::max<size_t>(n, 1) > 4.0f, "free flow speed");
    CHECK(slow * 100 < n * 35, "too many stationary cars (gridlock?)");
    CHECK(overlaps.samples == 0, "free flow overlaps %zu, deepest %.3f m", overlaps.samples, -overlaps.closest);
  }
  // 8. autopilot through the roundabout
  {
    Sim s(true); Pose sp = s.mo.spawnNear(P(340, 300), 3.14159265f / 2); s.mo.reset(sp.p, sp.yaw);
    float minC = 1e9; size_t on = 0, n = 0; bool passed = false;
    for (float t = 0; t < 120; t += appStep) {
      Controls c = s.mo.autopilot(); s.mo.step(appStep, c);
      Pose p = s.mo.player(); float d = std::hypot(p.p.x - 450, p.p.z - 300); minC = std::min(minC, d); if (minC < 24 && d > 60) passed = true; n++; if (s.mo.onRoad(p.p)) on++;
    }
    std::printf("roundabout: min dist to centre %.1f, passed through %d, on-road %.1f%%, hits %d\n", minC, int(passed), 100.0 * on / n, s.mo.telemetry().hits);
    CHECK(minC < 26, "reached the ring %.1f", minC);
    CHECK(passed, "left the roundabout");
    CHECK(on * 100 >= n * 97, "roundabout on-road");
    CHECK(s.mo.telemetry().hits == 0, "roundabout hits");
  }
  // 8b. roundabout traffic with the player parked on the central island
  {
    Sim s(true); s.mo.reset(P(450, 300), 0);
    size_t ringCars = 0, maxN = 0; Overlaps overlaps; std::vector<float> ang;
    for (float tt = 0; tt < 240; tt += appStep) {
      s.mo.step(appStep, Controls{});
      auto& tr = s.mo.traffic(); maxN = std::max(maxN, tr.size()); overlaps.add(tr, tt);
      for (size_t i = 0; i < tr.size(); i++) {
        float d = std::hypot(tr[i].pose.p.x - 450, tr[i].pose.p.z - 300);
        if (d > 15 && d < 25 && tr[i].pose.speed > 0.5f) ringCars++;
      }
    }
    std::printf("roundabout traffic: max %zu cars, %.1f car seconds in the ring, overlaps %zu (closest %.3f m)\n", maxN, ringCars * appStep, overlaps.samples, overlaps.closest);
    CHECK(ringCars * appStep > 50 / 30.0f, "cars use the roundabout: %.1f car seconds", ringCars * appStep);
    CHECK(overlaps.samples == 0, "roundabout overlaps %zu, deepest %.3f m", overlaps.samples, -overlaps.closest);
  }
  // 6c. a car parked in the lane: traffic queues, then goes round it without touching it
  {
    Sim s(true); Pose sp = s.mo.spawnNear(P(0, 1002), 3.14159265f / 2); s.mo.reset(sp.p, sp.yaw);
    std::unordered_map<uint32_t, float> side; size_t passed = 0, pen = 0; float closest = 100;
    for (float tt = 0; tt < 300; tt += appStep) {
      s.mo.step(appStep, Controls{});
      const auto& tr = s.mo.traffic(); const auto& ids = s.mo.trafficIds();
      for (size_t i = 0; i < tr.size(); i++) {
        const float gap = separation(tr[i].pose, carDims(tr[i].style), s.mo.player(), cruiser);
        closest = std::min(closest, gap); if (gap < -overlapTolerance) pen++;
        float dx = tr[i].pose.p.x - s.mo.player().p.x; if (std::fabs(tr[i].pose.p.z - s.mo.player().p.z) > 6) continue;
        auto it = side.find(ids[i]);
        if (it == side.end()) side[ids[i]] = dx;
        else if (it->second < -8 && dx > 8 && tr[i].pose.yaw > 1.0f && tr[i].pose.yaw < 2.2f) { passed++; it->second = dx; }
        else if (std::fabs(dx) > 8) it->second = dx;
      }
    }
    std::printf("blocked lane: %zu cars went round the player, overlaps %zu (closest %.3f m)\n", passed, pen, closest);
    CHECK(pen == 0, "traffic touched the blocker %zu, deepest %.3f m", pen, -closest);
    CHECK(passed >= 1, "nobody got past the blocker");
  }
  // 8c. autopilot through a hard bend inside one way
  {
    Sim s; Pose sp = s.mo.spawnNear(P(-190, 3000), 3.14159265f / 2); s.mo.reset(sp.p, sp.yaw);
    size_t on = 0, n = 0; float maxLat = 0;
    for (float tt = 0; tt < 40; tt += appStep) {
      Controls c = s.mo.autopilot(); s.mo.step(appStep, c); n++; if (s.mo.onRoad(s.mo.player().p)) on++; maxLat = std::max(maxLat, std::fabs(s.mo.telemetry().latG));
    }
    Pose p = s.mo.player();
    std::printf("bend: end (%.1f,%.1f) on-road %.1f%% max lat %.2f g\n", p.p.x, p.p.z, 100.0 * on / n, maxLat);
    CHECK(p.p.z > 3060 && std::fabs(p.p.x) < 6, "took the bend (%.1f,%.1f)", p.p.x, p.p.z);
    CHECK(on == n, "stayed on road");
    CHECK(maxLat < 0.6f, "bend lat g %.2f", maxLat);
  }
  // 9. determinism
  {
    Sim a(true), b(true); Pose sp = a.mo.spawnNear(P(75, 150), 3.14159265f / 2); a.mo.reset(sp.p, sp.yaw); b.mo.reset(sp.p, sp.yaw);
    for (int i = 0; i < 1800; i++) { Controls c; c.throttle = (i / 240) % 2 ? 0.5f : 0.0f; c.turn = std::sin(i * 0.005f); a.mo.step(appStep, c); b.mo.step(appStep, c); }
    bool same = a.mo.player().p.x == b.mo.player().p.x && a.mo.player().yaw == b.mo.player().yaw && a.mo.traffic().size() == b.mo.traffic().size();
    for (size_t i = 0; same && i < a.mo.traffic().size(); i++) same = a.mo.traffic()[i].pose.p.x == b.mo.traffic()[i].pose.p.x && a.mo.traffic()[i].pose.p.z == b.mo.traffic()[i].pose.p.z;
    CHECK(same, "deterministic");
    // A reset after a drive gives the same run as a fresh instance: nothing of the earlier drive survives it.
    Motion fresh; fresh.init(a.map); fresh.setTrafficDensity(1.0f); fresh.reset(sp.p, sp.yaw); a.mo.reset(sp.p, sp.yaw);
    int diff = -1;
    for (int i = 0; i < 1800 && diff < 0; i++) {
      Controls c; c.throttle = (i / 240) % 2 ? 0.5f : 0.0f; c.turn = std::sin(i * 0.005f); a.mo.step(appStep, c); fresh.step(appStep, c);
      auto equal = [](const Pose& p, const Pose& q) { return p.p.x == q.p.x && p.p.y == q.p.y && p.p.z == q.p.z && p.yaw == q.yaw && p.speed == q.speed; };
      const auto &ta = a.mo.traffic(), &tf = fresh.traffic();
      bool ok = equal(a.mo.player(), fresh.player()) && a.mo.trafficIds() == fresh.trafficIds() && ta.size() == tf.size();
      for (size_t k = 0; ok && k < ta.size(); k++) ok = equal(ta[k].pose, tf[k].pose);
      if (!ok) diff = i;
    }
    CHECK(diff < 0, "a reset after a drive differs from a fresh instance at step %d", diff);
    CHECK(!fresh.traffic().empty(), "the comparison has traffic");
  }
  // 9b. scale: 40x40 street grid, 6400 buildings
  {
    MapData big; int N = 40; float S = 60;
    for (int i = 0; i < N; i++) {
      std::vector<Vec3> h, v; for (int k = 0; k < N; k++) { h.push_back(P(k * S, i * S)); v.push_back(P(i * S, k * S)); }
      big.ways.push_back(mk(h, {{"highway", i % 5 == 0 ? "secondary" : "residential"}})); big.ways.push_back(mk(v, {{"highway", i % 5 == 0 ? "secondary" : "residential"}}));
    }
    for (int i = 0; i < N - 1; i++) for (int k = 0; k < N - 1; k++) rect(big, i * S + 12, k * S + 12, i * S + 48, k * S + 48, "building", "yes");
    auto t0 = std::chrono::steady_clock::now();
    Motion m; m.init(big); m.setTrafficDensity(1.0f);
    double initMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    Pose sp = m.spawnNear(P(1200, 1200), 0); m.reset(sp.p, sp.yaw);
    t0 = std::chrono::steady_clock::now(); size_t maxN = 0;
    for (int i = 0; i < 120 * 30; i++) { Controls c = m.autopilot(); m.step(appStep, c); maxN = std::max(maxN, m.traffic().size()); }
    double stepMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / (120 * 30);
    std::printf("scale: init %.0f ms (%zu road segments), step+autopilot %.3f ms avg, %zu cars, hits %d\n", initMs, m.roadSegmentCount(), stepMs, maxN, m.telemetry().hits);
    CHECK(initMs < 5000, "init %.0f ms", initMs);
    CHECK(stepMs < 2.0, "step %.3f ms", stepMs);
    CHECK(maxN >= 20, "cars %zu", maxN);
    CHECK(m.telemetry().hits == 0, "autopilot hits at scale %d", m.telemetry().hits);
  }
  // 9b. hands-free route choice looks past the junction (real island: Qanat far side, way 772666896). From the south
  // the car meets J (0,-200): straight on is a 12 m public stub into a private road; left is a public block loop.
  // The old heading-only score went straight and parked at the end of the private dead end.
  for (bool privateLoops : {false, true}) {
    MapData m;
    m.ways.push_back(mk({P(0, 0), P(0, -100), P(0, -200)}, {{"highway", "residential"}}));
    m.ways.push_back(mk({P(0, -200), P(-150, -200), P(-150, 0), P(0, 0)}, {{"highway", "residential"}}));
    m.ways.push_back(mk({P(0, -200), P(0, -212)}, {{"highway", "residential"}}));
    if (privateLoops) m.ways.push_back(mk({P(0, -212), P(0, -260), P(-150, -260), P(-150, -200)}, {{"highway", "residential"}, {"access", "private"}}));
    else m.ways.push_back(mk({P(0, -212), P(0, -290)}, {{"highway", "residential"}, {"access", "private"}}));
    Motion mo; mo.init(m); mo.setTrafficDensity(0.0f);
    mo.reset(P(1.6f, -120), 0.0f);
    float minZ = 0;
    for (int i = 0; i < 60 * 120; i++) { mo.step(appStep, mo.autopilot()); minZ = std::min(minZ, mo.player().p.z); }
    std::printf("route choice (%s): odometer %.0f m, furthest north z %.1f, hits %d\n", privateLoops ? "private loop" : "private dead end",
                mo.telemetry().odometer, minZ, mo.telemetry().hits);
    CHECK(minZ > -214.0f, "autopilot entered the private branch (z %.1f)", minZ);
    CHECK(mo.telemetry().odometer > 300.0f, "autopilot stalled: %.0f m", mo.telemetry().odometer);
    CHECK(mo.telemetry().hits == 0, "route choice hits %d", mo.telemetry().hits);
  }
  // 10. robustness: empty map, huge dt
  {
    Motion m; MapData e; m.init(e); m.reset(P(0, 0), 0); for (int i = 0; i < 100; i++) { Controls c; c.throttle = 1; m.step(0.5f, c); }
    CHECK(std::isfinite(m.player().p.x) && m.traffic().empty(), "empty map");
    Controls ap = m.autopilot(); (void)ap;
    Pose sp = m.spawnNear(P(10, 10), 1.0f); CHECK(sp.p.x == 10, "spawn fallback");
  }
  // 11. clearance (impact critic 20261212-145906, ranks 1-3)
  {
    // 11a. a lot cut by a two-way parking aisle: no bay car may lie across the aisle, and the lot still fills
    int across = 0, inLane = 0, lotCars = 0;
    for (float za = 16.0f; za <= 21.01f; za += 0.5f) {
      MapData m; m.ways.push_back(mk({P(0, 0), P(80, 0), P(80, 40), P(0, 40)}, {{"amenity", "parking"}}, true));
      m.ways.push_back(mk({P(-20, za), P(100, za)}, {{"highway", "service"}, {"service", "parking_aisle"}}));
      Motion mo; mo.init(m);
      for (auto& c : mo.parked()) {
        float hl = carDims(c.style).length * 0.5f, fz = -std::cos(c.pose.yaw) * hl;
        float z0 = c.pose.p.z - za + fz, z1 = c.pose.p.z - za - fz;
        if (c.pose.p.x < -1 || c.pose.p.x > 81) continue;
        lotCars++; if (z0 * z1 < 0) across++; if (mo.onRoad(c.pose.p)) inLane++;
      }
    }
    std::printf("lot aisle: %d bay cars over 11 offsets, %d across the aisle, %d centres on it\n", lotCars, across, inLane);
    CHECK(across == 0 && inLane == 0, "bay cars across aisle %d, centres on it %d", across, inLane);
    CHECK(lotCars >= 11 * 12, "lot too empty: %d", lotCars);
    // 11b. a canal crossing a bridge ramp at any offset and angle leaves no stub in either lane; the canal still walls the bank
    int stubHits = 0, runs = 0, bankHits = 0;
    for (int kind = 0; kind < 2; kind++) for (float ang : {0.0f, 15.0f, 30.0f}) for (float dx = 0; dx < 0.95f; dx += 0.1f) {
      MapData m; m.ways.push_back(mk({P(0, -100), P(0, 0)}, {{"highway", "secondary"}}));  // kind 1: a building arch over a street
      if (kind) m.ways.push_back(mk({P(0, 0), P(0, 150), P(0, 300)}, {{"highway", "secondary"}}));
      else m.ways.push_back(mk({P(0, 0), P(0, 150), P(0, 300)}, {{"highway", "secondary"}, {"bridge", "yes"}, {"layer", "1"}}));
      float a = ang * 3.14159265f / 180, ca = std::cos(a), sa = std::sin(a); std::vector<Vec3> poly;
      for (auto [u, v] : {std::pair{-30.f, -4.f}, {30.f, -4.f}, {30.f, 4.f}, {-30.f, 4.f}}) poly.push_back(P(dx + u * ca - v * sa, 9 + u * sa + v * ca));
      m.ways.push_back(mk(poly, {{kind ? "building" : "natural", kind ? "yes" : "water"}}, true));
      Motion mo; mo.init(m); mo.setTrafficDensity(0.0f);
      for (int dir = 0; dir < 2; dir++) for (float lat : {-0.3f, 0.0f, 0.3f}) {
        Pose sp = mo.spawnNear(P(0, dir ? 60.f : -40.f), dir ? 0.0f : 3.14159265f);
        float side = dir ? -1.0f : 1.0f; mo.reset({sp.p.x + side * lat, 0, sp.p.z}, sp.yaw);
        for (int i = 0; i < 8 * 60; i++) { Controls c; c.throttle = mo.player().speed < 8 ? 0.4f : 0.1f; mo.step(1.0f / 60, c); }
        runs++; if (mo.telemetry().hits) { if (stubHits++ < 6) std::printf("  stub: kind %d ang %.0f dx %.1f dir %d lat %.1f hits %d z %.1f\n", kind, ang, dx, dir, lat, mo.telemetry().hits, mo.player().p.z); }
      }
      if (dx == 0) { mo.reset(P(14, -10), 3.14159265f); for (int i = 0; i < 6 * 60; i++) { Controls c; c.throttle = 0.4f; mo.step(1.0f / 60, c); }
        if (mo.telemetry().hits > 0 && mo.player().p.z < 9 + 14 * sa / ca) bankHits++; }
    }
    std::printf("bridge stubs: %d of %d crossings hit, side walls held %d of 6\n", stubHits, runs, bankHits);
    CHECK(stubHits == 0 && bankHits == 6, "stub hits %d, side walls %d", stubHits, bankHits);
    // 11c. a building over a deep tunnel stays solid to a car leaving the parallel surface street
    MapData m; m.ways.push_back(mk({P(-150, 0), P(0, 0), P(150, 0)}, {{"highway", "service"}, {"tunnel", "yes"}, {"layer", "-1"}}));
    m.ways.push_back(mk({P(-150, 7.5f), P(150, 7.5f)}, {{"highway", "residential"}}));
    rect(m, -20, -12, 20, 2.0f, "building", "yes");
    Motion mo; mo.init(m); mo.setTrafficDensity(0.0f); mo.reset(P(0, 8.5f), 0.0f);
    for (int i = 0; i < 5 * 60; i++) { Controls c; c.throttle = 0.4f; mo.step(1.0f / 60, c); }
    std::printf("tunnel under building: z %.2f y %.2f hits %d\n", mo.player().p.z, mo.player().p.y, mo.telemetry().hits);
    CHECK(mo.telemetry().hits > 0 && mo.player().p.z > 2.0f, "drove into building over tunnel z=%.2f", mo.player().p.z);
  }
  {  // 12. the closed Marina Drive lift gate (node 9476461845): no lane leads through it and its boom stops a driven car
    MapData m; m.ways.push_back(mk({P(0, 0), P(0, -60), P(0, -120)}, {{"highway", "residential"}}));
    m.ways.push_back(mk({P(0, -60)}, {{"barrier", "lift_gate"}})); m.ways.back().id = 9476461845LL;
    for (int ap = 0; ap < 2; ap++) {
      Motion mo; mo.init(m); mo.setTrafficDensity(0.0f); Pose s = mo.spawnNear(P(0, -5), 0.0f); mo.reset(s.p, s.yaw);
      float minZ = 1e9f;
      for (int i = 0; i < 12 * 120; i++) { Controls c; if (ap) c = mo.autopilot(); else c.throttle = 0.6f; mo.step(appStep, c); minZ = std::min(minZ, mo.player().p.z); }
      std::printf("lift gate %s: min z %.2f hits %d\n", ap ? "autopilot" : "manual", minZ, mo.telemetry().hits);
      CHECK(minZ > -60.0f + 2.0f, "%s car passed the closed gate (z %.2f)", ap ? "autopilot" : "manual", minZ);
      CHECK(ap ? mo.telemetry().hits == 0 : mo.telemetry().hits > 0, "gate hits %d", mo.telemetry().hits);
    }
  }
  // 13. Tower 121 (way 539858476): the car touches the drawn foot, not the mapped lot 9 to 15 m in front of it beside
  // the drop-off ring. The same outline under any other id stays solid along its mapped edge.
  for (bool drawn : {true, false}) {
    MapData m; m.ways.push_back(mk({P(-1730, -420), P(-1730, -200)}, {{"highway", "residential"}}));
    m.ways.push_back(mk({P(-1705.98f, -319.14f), P(-1705.82f, -286.64f), P(-1696.38f, -276.72f), P(-1665.88f, -276.74f),
                         P(-1670.41f, -308.66f), P(-1671.27f, -322.1f), P(-1686.93f, -323.72f)}, {{"building", "office"}, {"pearl", "building"}}, true));
    if (drawn) m.ways.back().id = 539858476;
    Motion mo; mo.init(m); mo.setTrafficDensity(0.0f);
    auto touch = [&](Vec3 from, float yaw) {  // centre of the car at its first contact
      mo.reset(from, yaw); int hits0 = mo.telemetry().hits;
      for (int i = 0; i < 12 * 60 && mo.telemetry().hits == hits0; i++) { Controls c; c.throttle = 0.6f; mo.step(1.0f / 60, c); }
      CHECK(mo.telemetry().hits > hits0, "tower (drawn %d) not solid from (%.0f,%.0f)", int(drawn), from.x, from.z);
      return mo.player().p;
    };
    float west = touch(P(-1716, -298), 3.14159265f / 2).x, north = touch(P(-1680, -336), 3.14159265f).z, south = touch(P(-1676, -262), 0.0f).z;
    std::printf("tower 121 (%s): west x %.2f, north z %.2f, south z %.2f\n", drawn ? "drawn foot" : "mapped lot", west, north, south);
    CHECK(drawn ? west > -1694.0f && west < -1691.5f : west > -1709.5f && west < -1707.5f, "west contact x %.2f", west);
    CHECK(drawn ? north > -322.0f && north < -319.0f : north > -327.0f && north < -324.5f, "north contact z %.2f", north);
    CHECK(south > -275.5f && south < -273.0f, "south contact z %.2f", south);
  }
  // 14. a reset restarts the drive exactly: the same start and seed give the same traffic after an earlier drive
  {
    MapData m = mergeCircuit(); Motion mo; mo.init(m); mo.setTrafficDensity(2.0f);
    auto drive = [&] {
      std::vector<float> trace; mo.reset(P(0, -30), 0);
      for (int i = 0; i < 180 * 120; i++) {
        mo.step(appStep, Controls{});
        for (const TrafficCar& c : mo.traffic()) trace.insert(trace.end(), {float(c.id), c.pose.p.x, c.pose.p.z, c.pose.speed});
      }
      return trace;
    };
    const std::vector<float> first = drive(), again = drive();
    size_t same = 0; while (same < first.size() && same < again.size() && first[same] == again[same]) same++;
    std::printf("reset replay: %zu car samples, identical for %zu\n", first.size() / 4, same / 4);
    CHECK(!first.empty(), "no traffic on the merge circuit");
    CHECK(first == again, "drive after a reset differs from car sample %zu of %zu", same / 4, first.size() / 4);
  }
  // Street 200, ways 255187768 and 771867682. A diagonal canal has two
  // long parallel banks. The Cruiser is entirely outside, over 15 m clear of
  // the nearer bank, still inside the far bank's axis-aligned bounding box.
  // Test both directions plus a real impact normal to the same bank.
  {
    MapData m;
    m.ways.push_back(mk({P(-168,-424),P(-149,-424)},{{"highway","residential"}}));
    m.ways.push_back(mk({P(-198.72f,-407.27f),P(-146.76f,-472.06f),
                         P(-152.9f,-489.76f),P(-211.51f,-417.63f)},{{"natural","water"}},true));
    Motion mo; mo.init(m); mo.setTrafficDensity(0.f);
    for(float dir:{-1.f,1.f}) {
      mo.reset(P(-160.5f,-424.f),dir*1.57079633f);
      for(int i=0;i<120;++i) mo.step(1.f/120,{.60f});
      auto p=mo.player().p;
      CHECK(std::fabs(p.z+424.f)<.05f && (p.x+160.5f)*dir>.5f && mo.telemetry().hits==0,
            "clear of both banks dir %.0f x %.2f z %.2f hits %d",dir,p.x,p.z,mo.telemetry().hits);
    }
    mo.reset(P(-160.5f,-424.f),-.89f);
    for(int i=0;i<720;++i) mo.step(1.f/120,{.6f});
    auto p=mo.player().p;
    CHECK(mo.telemetry().hits>0 && (p.x+198.72f)*64.79f+(p.z+407.27f)*51.96f>0,
          "near bank held at %.2f %.2f",p.x,p.z);
  }
  std::printf("%d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
