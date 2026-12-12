// Road wall faces (Motion::setRoadBarriers) against the real Motion fixed steps on a synthetic map. docs/BarrierContact.md
// Build and run: bash tests/check-wallcontact.sh
#include "../src/Motion.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
using namespace pearl;
static int fails = 0, checks = 0;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { fails++; std::printf("FAIL %s:%d %s | ", __FILE__, __LINE__, #cond); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static const float PI = 3.14159265f, HL = 2.475f, HW = 0.99f;
static int64_t nid = 1;
static Way way(std::vector<Vec3> pts, std::initializer_list<std::pair<const char*, const char*>> tags) {
  Way w; w.id = nid++; w.pts = std::move(pts); for (auto& t : tags) w.tags[t.first] = t.second; return w;
}
// Ground primary along z = 0, a deck at 8 m along z = 500 with a street under it at x = 300, a 5% ramp along z = 1000 from 0 to 6 m.
static MapData world() {
  MapData m;
  m.ways.push_back(way({{-600, 0, 0}, {3000, 0, 0}}, {{"highway", "primary"}, {"lanes", "4"}}));
  m.ways.push_back(way({{-600, 8, 500}, {3000, 8, 500}}, {{"highway", "secondary"}, {"bridge", "yes"}, {"layer", "2"}}));
  m.ways.push_back(way({{300, 0, 400}, {300, 0, 600}}, {{"highway", "residential"}}));  // ground street under the deck
  m.ways.push_back(way({{-200, 0.001f, 1000}, {0, 0.001f, 1000}, {120, 6, 1000}, {600, 6, 1000}}, {{"highway", "secondary"}}));
  return m;
}
static RoadBarrier face(float x0, float z0, float x1, float z1, float top0, float top1, float low0, float low1) {
  RoadBarrier b; b.a = {x0, top0, z0}; b.b = {x1, top1, z1}; b.lowA = low0; b.lowB = low1; return b;
}
static RoadBarrier flip(RoadBarrier b) { std::swap(b.a, b.b); std::swap(b.lowA, b.lowB); return b; }
// A straight wall split into pieces of about step metres (a mesh-like polyline of little faces).
static void pieces(std::vector<RoadBarrier>& out, float x0, float x1, float z, float top, float low, float step, bool reversed = false) {
  int n = std::max(1, int(std::ceil((x1 - x0) / step)));
  for (int i = 0; i < n; i++) {
    float a = x0 + (x1 - x0) * i / n, b = x0 + (x1 - x0) * (i + 1) / n;
    RoadBarrier f = face(a, z, b, z, top, top, low, low); out.push_back(reversed ? flip(f) : f);
  }
}
static float maxZ(const Pose& p) { return p.p.z + std::fabs(std::cos(p.yaw)) * HL + std::fabs(std::sin(p.yaw)) * HW; }
static float minZ(const Pose& p) { return p.p.z - std::fabs(std::cos(p.yaw)) * HL - std::fabs(std::sin(p.yaw)) * HW; }
static float maxX(const Pose& p) { return p.p.x + std::fabs(std::sin(p.yaw)) * HL + std::fabs(std::cos(p.yaw)) * HW; }
static bool finite(const Pose& p) { return std::isfinite(p.p.x + p.p.y + p.p.z + p.yaw + p.speed + p.pitch + p.roll); }

struct Run { float maxZ = -1e9f, minZ = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f, firstHitSpeed = -1, endSpeed = 0; int hits = 0; bool ok = true; Pose end; };
static Run drive(Motion& mo, Vec3 at, float yaw, float secs, const std::function<Controls(float, const Motion&)>& ctl) {
  mo.reset(at, yaw); Run r; const float dt = 1.0f / 60;
  for (float t = 0; t < secs; t += dt) {
    float before = mo.player().speed;
    mo.step(dt, ctl(t, mo)); Pose p = mo.player();
    r.maxZ = std::max(r.maxZ, maxZ(p)); r.minZ = std::min(r.minZ, minZ(p)); r.maxX = std::max(r.maxX, maxX(p));
    r.minY = std::min(r.minY, p.p.y); r.maxY = std::max(r.maxY, p.p.y); r.ok = r.ok && finite(p);
    if (mo.telemetry().collided && r.firstHitSpeed < 0) r.firstHitSpeed = std::fabs(before);
  }
  r.hits = mo.telemetry().hits; r.end = mo.player(); r.endSpeed = std::fabs(r.end.speed); return r;
}
static Controls go(float thr = 1, float turn = 0, bool rev = false) { Controls c; c.throttle = thr; c.turn = turn; c.reverse = rev; return c; }
static const float kTol = 0.06f;  // allowed body overlap past a face (one substep of correction)

int main() {
  MapData map = world();
  Motion mo; mo.setTrafficDensity(0); mo.init(map);
  auto straightSouth = [](float, const Motion&) { return go(); };

  // ---- empty and optional ----
  CHECK(mo.setRoadBarriers({}) == 0, "empty set");
  Run open = drive(mo, {100, 0, -60}, PI, 6, straightSouth);
  CHECK(open.maxZ > 20 && open.hits == 0, "control: no walls, the car runs on (maxZ %.2f hits %d)", open.maxZ, open.hits);

  // ---- head-on, fast, both windings, single and paired faces ----
  for (int variant = 0; variant < 4; variant++) {
    std::vector<RoadBarrier> w;
    RoadBarrier f = face(60, 8, 140, 8, 1.1f, 1.1f, 0, 0);
    w.push_back(variant & 1 ? flip(f) : f);
    if (variant & 2) w.push_back(face(60, 8.32f, 140, 8.32f, 1.1f, 1.1f, 0, 0));  // outer face of the same parapet
    CHECK(mo.setRoadBarriers(w) == w.size(), "accepted %zu", w.size());
    Run r = drive(mo, {100, 0, -60}, PI, 8, straightSouth);
    std::printf("head-on v%d: impact %.1f m/s, maxZ %.3f, hits %d, end speed %.2f\n", variant, r.firstHitSpeed, r.maxZ, r.hits, r.endSpeed);
    CHECK(r.ok, "finite");
    CHECK(r.maxZ <= 8 + kTol, "v%d body past the face: maxZ %.3f", variant, r.maxZ);
    CHECK(r.hits >= 1 && r.firstHitSpeed > 15, "v%d fast hit registered (%d, %.1f)", variant, r.hits, r.firstHitSpeed);
    CHECK(r.endSpeed < 1.0f && r.end.p.z > 8 - HL - 3, "v%d arrested at the wall (speed %.2f z %.2f)", variant, r.endSpeed, r.end.p.z);
  }

  // ---- reverse impact ----
  {
    mo.setRoadBarriers({face(150, 6, 250, 6, 1.0f, 1.0f, 0, 0)});
    Run r = drive(mo, {200, 0, -10}, 0, 6, [](float, const Motion&) { return go(1, 0, true); });
    std::printf("reverse: impact %.1f m/s, maxZ %.3f, hits %d\n", r.firstHitSpeed, r.maxZ, r.hits);
    CHECK(r.maxZ <= 6 + kTol && r.hits >= 1, "reverse into the wall: maxZ %.3f hits %d", r.maxZ, r.hits);
    mo.setRoadBarriers({});
    Run c = drive(mo, {200, 0, -10}, 0, 6, [](float, const Motion&) { return go(1, 0, true); });
    CHECK(c.maxZ > 8, "control: reverse runs on without walls (%.2f)", c.maxZ);
  }

  // ---- fast oblique slide along a long face and along 0.5 m pieces, both windings ----
  auto oblique = [](float t, const Motion&) { return t < 9 ? go() : go(1, 1.0f); };
  float slideRef = 0;
  for (int variant = 0; variant < 3; variant++) {
    std::vector<RoadBarrier> w;
    if (variant == 0) w.push_back(face(-600, 6, 3000, 6, 1.0f, 1.0f, 0, 0));
    else pieces(w, -600, 3000, 6, 1.0f, 0.0f, 0.5f, variant == 2);
    mo.setRoadBarriers(w);
    Run r = drive(mo, {-500, 0, -2}, PI / 2, 13, oblique);
    std::printf("oblique v%d (%zu faces): impact %.1f m/s, maxZ %.3f, hits %d, end speed %.1f, yaw %.2f\n", variant, w.size(), r.firstHitSpeed, r.maxZ, r.hits, r.endSpeed, r.end.yaw);
    CHECK(r.ok, "finite");
    CHECK(r.maxZ <= 6 + kTol, "v%d crossed the wall: maxZ %.3f", variant, r.maxZ);
    CHECK(r.firstHitSpeed > 25, "v%d hit at speed (%.1f)", variant, r.firstHitSpeed);
    CHECK(r.endSpeed > 0.4f * r.firstHitSpeed, "v%d slides on (end %.1f of %.1f)", variant, r.endSpeed, r.firstHitSpeed);
    if (variant == 0) slideRef = r.endSpeed;
    else CHECK(std::fabs(r.endSpeed - slideRef) < 0.15f * slideRef, "v%d no snag on the joints (end %.1f vs %.1f)", variant, r.endSpeed, slideRef);
  }
  {
    mo.setRoadBarriers({});
    Run c = drive(mo, {-500, 0, -2}, PI / 2, 13, oblique);
    CHECK(c.maxZ > 12, "control: oblique run leaves the road without walls (%.2f)", c.maxZ);
  }

  // ---- 8 m deck: parapet faces hold the car on the deck ----
  auto offDeck = [](float t, const Motion&) { return t < 5 ? go() : go(1, 0.3f); };
  {
    Run c = drive(mo, {0, 8, 500}, PI / 2, 10, offDeck);
    std::printf("deck control: minY %.2f maxZ %.2f\n", c.minY, c.maxZ);
    CHECK(c.minY < 2, "control: the car drops off the deck without walls (minY %.2f)", c.minY);
    std::vector<RoadBarrier> w;
    pieces(w, -600, 3000, 505, 9.1f, 8.0f, 4.0f);            // inner face, deck to parapet top
    pieces(w, -600, 3000, 505.32f, 9.1f, 0.0f, 4.0f, true);  // outer face down to the ground, other winding
    pieces(w, -600, 3000, 495, 9.1f, 8.0f, 4.0f, true);
    pieces(w, -600, 3000, 494.68f, 9.1f, 0.0f, 4.0f);
    mo.setRoadBarriers(w);
    Run r = drive(mo, {0, 8, 500}, PI / 2, 10, offDeck);
    std::printf("deck walls: impact %.1f, minY %.2f, maxZ %.3f, hits %d, end speed %.1f\n", r.firstHitSpeed, r.minY, r.maxZ, r.hits, r.endSpeed);
    CHECK(r.minY > 7.5f && r.maxZ <= 505 + kTol && r.hits >= 1, "held on the deck (minY %.2f maxZ %.3f)", r.minY, r.maxZ);
    // the ground car under the deck: drives across beneath the raised parapets (outer faces removed: open underpass)
    std::vector<RoadBarrier> up;
    pieces(up, -600, 3000, 505, 9.1f, 8.0f, 4.0f); pieces(up, -600, 3000, 495, 9.1f, 7.2f, 4.0f, true);
    mo.setRoadBarriers(up);
    Run u = drive(mo, {300, 0, 470}, PI, 6, straightSouth);
    CHECK(u.hits == 0 && u.maxZ > 510 && u.maxY < 1, "passes under the raised deck (hits %d maxZ %.1f maxY %.2f)", u.hits, u.maxZ, u.maxY);
  }

  // ---- no false contacts: overhead, low, buried and parallel faces ----
  {
    std::vector<RoadBarrier> w = {
        face(50, -12, 50, 12, 7.0f, 7.0f, 5.5f, 5.5f),     // sign bridge or deck edge overhead
        face(120, -12, 120, 12, 0.15f, 0.15f, 0, 0),       // kerb-high wall across
        face(180, -12, 180, 12, -1.0f, -1.0f, -8.0f, -8.0f),  // tunnel wall below
        face(-600, 2.6f, 3000, 2.6f, 1.0f, 1.0f, 0, 0),    // parallel wall beside the lane
        face(-600, -2.6f, 3000, -2.6f, 1.0f, 1.0f, 0, 0)};
    CHECK(mo.setRoadBarriers(w) == w.size(), "all accepted");
    Run r = drive(mo, {-150, 0, 0}, PI / 2, 16, [](float, const Motion&) { return go(); });
    std::printf("false contacts: maxX %.1f hits %d end speed %.1f\n", r.maxX, r.hits, r.endSpeed);
    CHECK(r.hits == 0 && r.maxX > 250, "drives on untouched (hits %d maxX %.1f)", r.hits, r.maxX);
  }

  // ---- tapered end: blocks where tall, passes where it has run down to the ground ----
  {
    mo.setRoadBarriers({face(300, 8, 340, 8, 1.1f, 0.0f, 0, 0)});
    Run tall = drive(mo, {305, 0, -30}, PI, 6, straightSouth);
    Run low = drive(mo, {337.5f, 0, -30}, PI, 6, straightSouth);
    std::printf("taper: tall maxZ %.3f hits %d; low maxZ %.2f hits %d\n", tall.maxZ, tall.hits, low.maxZ, low.hits);
    CHECK(tall.maxZ <= 8 + kTol && tall.hits >= 1, "tall end blocks (%.3f)", tall.maxZ);
    CHECK(low.maxZ > 12 && low.hits == 0, "run-down end is driven over (%.2f, %d)", low.maxZ, low.hits);
  }

  // ---- ramp: walls follow the grade; a ground wall under the raised ramp is passed over ----
  {
    std::vector<RoadBarrier> w;
    for (float x = 0; x < 120; x += 6) { float y0 = 6 * x / 120, y1 = 6 * (x + 6) / 120; w.push_back(face(x, 1005, x + 6, 1005, y0 + 1, y1 + 1, y0, y1)); }
    w.push_back(face(-200, 1005, 0, 1005, 1, 1, 0, 0));
    w.push_back(face(100, 990, 100, 1004.6f, 1.1f, 1.1f, 0, 0));  // ground-level wall crossing under the ramp at 5 m
    mo.setRoadBarriers(w);
    Run cross = drive(mo, {60, 3, 1000}, PI / 2, 8, [](float, const Motion&) { return go(); });
    CHECK(cross.hits == 0 && cross.maxX > 105, "over the ground wall at ramp height (hits %d maxX %.1f)", cross.hits, cross.maxX);
    Run r = drive(mo, {-60, 0, 1000}, PI / 2, 8, [](float t, const Motion&) { return t < 4 ? go() : go(1, 0.25f); });
    std::printf("ramp: maxZ %.3f hits %d maxY %.2f\n", r.maxZ, r.hits, r.maxY);
    CHECK(r.maxZ <= 1005 + kTol && r.hits >= 1, "ramp wall blocks along the grade (maxZ %.3f hits %d)", r.maxZ, r.hits);
  }

  // ---- degenerate and non-finite input does not poison the set ----
  {
    const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
    std::vector<RoadBarrier> w = {
        face(nan, 8, 140, 8, 1, 1, 0, 0), face(60, 8, inf, 8, 1, 1, 0, 0), face(60, 8, 140, 8, 1, nan, 0, 0),
        face(100, 8, 100.005f, 8, 1, 1, 0, 0),            // planar sliver
        face(60, 8, 140, 8, 0.0f, 0.0f, 0, 0),            // zero height
        face(60, 8, 140, 8, 2e7f, 1, 0, 0),               // absurd
        face(60, 8, 140, 8, 1.1f, 1.1f, 0, 0)};           // the one real face
    CHECK(mo.setRoadBarriers(w) == 1, "only the valid face kept");
    Run r = drive(mo, {100, 0, -60}, PI, 8, straightSouth);
    CHECK(r.ok && r.maxZ <= 8 + kTol && r.hits >= 1, "valid face still blocks (%.3f)", r.maxZ);
  }

  // ---- lifecycle: reset keeps, set replaces, init clears ----
  {
    mo.setRoadBarriers({face(60, 8, 140, 8, 1.1f, 1.1f, 0, 0)});
    Run a = drive(mo, {100, 0, -60}, PI, 8, straightSouth);  // drive() resets first
    Run b = drive(mo, {100, 0, -60}, PI, 8, straightSouth);
    CHECK(a.maxZ <= 8 + kTol && b.maxZ <= 8 + kTol, "kept across reset (%.3f %.3f)", a.maxZ, b.maxZ);
    mo.setRoadBarriers({face(60, 30, 140, 30, 1.1f, 1.1f, 0, 0)});
    Run c = drive(mo, {100, 0, -60}, PI, 8, straightSouth);
    CHECK(c.maxZ > 9 && c.maxZ <= 30 + kTol, "replaced, not added (%.3f)", c.maxZ);
    mo.init(map);
    Run d = drive(mo, {100, 0, -60}, PI, 8, straightSouth);
    CHECK(d.maxZ > 32 && d.hits == 0, "init clears (%.3f)", d.maxZ);
  }

  // ---- cost: many faces elsewhere do not slow the step ----
  {
    std::vector<RoadBarrier> w;
    for (int i = 0; i < 40000; i++) { float x = -600 + float(i % 400) * 9, z = 40 + float(i / 400) * 9; w.push_back(face(x, z, x + 6, z + 2, 1, 1, 0, 0)); }
    pieces(w, -600, 3000, 6, 1, 0, 2);
    CHECK(mo.setRoadBarriers(w) == w.size(), "big set");
    auto t0 = std::chrono::steady_clock::now();
    Run r = drive(mo, {-500, 0, -2}, PI / 2, 13, oblique);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::printf("cost: 13 s drive with %zu faces: %.1f ms (%.3f ms per 1/60 step), maxZ %.3f\n", w.size(), ms, ms / (13 * 60), r.maxZ);
    CHECK(r.maxZ <= 6 + kTol, "still blocks in a big set (%.3f)", r.maxZ);
  }

  std::printf("%d/%d checks passed\n", checks - fails, checks);
  return fails ? 1 : 0;
}
