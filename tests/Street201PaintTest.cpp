// Street 201 paint from the first drive to the first zebra (docs/Street201Paint.md).
// Plan unit checks, the real road build (positions, seating, no overlap, no give-way rows in the drives) and a
// fallback build with the second drive's end moved off the surveyed node.
#include "Map.hpp"
#include "Roads.hpp"
#include "Street201Paint.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <vector>
using namespace pearl;
namespace sp = pearl::street201paint;

namespace {
int failures = 0;
void check(bool ok, const char* why, float a = 0, float b = 0) {
  if (!ok) { std::fprintf(stderr, "FAIL street201paint: %s (%.3f %.3f)\n", why, a, b); ++failures; }
}
struct Tri { std::array<Vec3, 3> p; uint32_t mat; Color c; };
using P2 = std::array<float, 2>;

bool overlap2(const std::array<P2, 3>& a, const std::array<P2, 3>& b, float eps) {
  auto sep = [&](const std::array<P2, 3>& t) {
    for (int e = 0; e < 3; ++e) {
      P2 p = t[e], q = t[(e + 1) % 3];
      float nx = q[1] - p[1], nz = p[0] - q[0], l = std::hypot(nx, nz);
      if (l < 1e-6f) continue;
      nx /= l; nz /= l;
      float a0 = 1e30f, a1 = -1e30f, b0 = 1e30f, b1 = -1e30f;
      for (auto& v : a) { float d = v[0] * nx + v[1] * nz; a0 = std::min(a0, d); a1 = std::max(a1, d); }
      for (auto& v : b) { float d = v[0] * nx + v[1] * nz; b0 = std::min(b0, d); b1 = std::max(b1, d); }
      if (a1 <= b0 + eps || b1 <= a0 + eps) return true;
    }
    return false;
  };
  return !sep(a) && !sep(b);
}
bool inTri(const std::array<P2, 3>& t, float x, float z, float* w = nullptr) {
  float d = (t[1][1] - t[2][1]) * (t[0][0] - t[2][0]) + (t[2][0] - t[1][0]) * (t[0][1] - t[2][1]);
  if (std::fabs(d) < 1e-9f) return false;
  float l1 = ((t[1][1] - t[2][1]) * (x - t[2][0]) + (t[2][0] - t[1][0]) * (z - t[2][1])) / d;
  float l2 = ((t[2][1] - t[0][1]) * (x - t[2][0]) + (t[0][0] - t[2][0]) * (z - t[2][1])) / d;
  float l3 = 1 - l1 - l2;
  if (w) { w[0] = l1; w[1] = l2; w[2] = l3; }
  return l1 >= -1e-4f && l2 >= -1e-4f && l3 >= -1e-4f;
}

struct Built {
  std::vector<Tri> paint, ground, other;  // near Street 201 only
  size_t barriers = 0, nonPaint = 0, markTris = 0;
  RoadsStats stats;
  Built(const MapData& map, const sp::Plan& frame) {
    Scene scene;
    stats = buildRoadsStats(scene, map);
    barriers = scene.barriers.size();
    for (const auto& o : scene.objects) {
      const auto& m = scene.meshes[o.mesh];
      for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
        const Vertex& v = m.v[m.i[k]];
        if (v.mat == RoadMark) ++markTris; else ++nonPaint;
        Tri t{{}, v.mat, v.c};
        for (int i = 0; i < 3; ++i) t.p[i] = m.v[m.i[k + i]].p + o.p;
        Vec3 c = (t.p[0] + t.p[1] + t.p[2]) / 3.f;
        auto l = frame.locate(c);
        if (l[0] < -25 || l[0] > 45 || std::abs(l[1]) > 10) continue;
        if (v.mat == RoadMark) paint.push_back(t);
        else if (v.mat == Asphalt && o.nearD == 0 && o.farD > 1000) ground.push_back(t);
        else if (o.nearD == 0 && (v.mat == Metal || v.mat == Concrete || v.mat == Asphalt)) other.push_back(t);  // not the far LOD
      }
    }
  }
  static std::array<P2, 3> flat(const Tri& t) { return {P2{t.p[0].x, t.p[0].z}, P2{t.p[1].x, t.p[1].z}, P2{t.p[2].x, t.p[2].z}}; }
  bool painted(Vec3 p) const {
    for (const auto& t : paint) if (inTri(flat(t), p.x, p.z)) return true;
    return false;
  }
  // Top asphalt under p within 2.5 cm of the best match near y, as the drape picks it.
  float groundAt(Vec3 p) const {
    float best = NAN;
    for (const auto& t : ground) {
      float w[3];
      if (!inTri(flat(t), p.x, p.z, w)) continue;
      float h = w[0] * t.p[0].y + w[1] * t.p[1].y + w[2] * t.p[2].y;
      if (std::fabs(h - p.y) > .3f) continue;
      if (std::isnan(best) || h > best) best = h;
    }
    return best;
  }
};

// Polygons of the planned marks, to tell our triangles from the rest.
bool ours(const sp::Plan& plan, const std::vector<sp::Mark>& marks, Vec3 c) {
  for (const auto& m : marks)
    for (size_t k = 0; k + 1 < m.rows.size(); ++k) {
      std::array<P2, 3> a{P2{m.rows[k][0].x, m.rows[k][0].z}, P2{m.rows[k][1].x, m.rows[k][1].z}, P2{m.rows[k + 1][1].x, m.rows[k + 1][1].z}};
      std::array<P2, 3> b{P2{m.rows[k][0].x, m.rows[k][0].z}, P2{m.rows[k + 1][1].x, m.rows[k + 1][1].z}, P2{m.rows[k + 1][0].x, m.rows[k + 1][0].z}};
      if (inTri(a, c.x, c.z) || inTri(b, c.x, c.z)) return true;
    }
  (void)plan;
  return false;
}

void planChecks(const MapData& map) {
  sp::Plan plan(map);
  check(plan.ok, "plan matches the real map");
  if (!plan.ok) return;
  check(std::abs(plan.st[2] - sp::kSecond) < .01f, "second drive station", plan.st[2]);
  check(std::abs(plan.st[3] - sp::kZebra) < .01f, "zebra node station", plan.st[3]);
  auto marks = plan.marks();
  int n[3] = {};
  for (const auto& m : marks) ++n[m.kind];
  check(n[0] == 4 && n[1] == 21 && n[2] == 1, "mark counts", float(n[0] * 100 + n[1]), float(n[2]));
  for (const auto& m : marks) {
    // Every row lies on its line: offset and width from the frame, stations in order.
    float u = m.kind ? sp::kEdgeU : 0.f, w = m.kind == 1 ? sp::kBlockW : sp::kLineW;
    for (size_t k = 0; k < m.rows.size(); ++k) {
      auto a = plan.locate(m.rows[k][0]), b = plan.locate(m.rows[k][1]);
      check(std::abs(a[1] - (u - w / 2)) < .003f && std::abs(b[1] - (u + w / 2)) < .003f, "row offset", a[1], b[1]);
      bool node = false;
      for (float s : plan.st) node = node || std::abs(s - m.v[k]) < 1e-4f;
      // A mitred row at the bend projects up to u tan(1.2 deg) off its station.
      check(std::abs(a[0] - m.v[k]) < (node ? .06f : .01f), "row station", a[0], m.v[k]);
      if (k) check(m.v[k] > m.v[k - 1], "rows in order", m.v[k - 1], m.v[k]);
    }
    check(m.v.front() >= sp::kBlock0 - 1e-3f && m.v.back() <= sp::kOwn1 + 1e-3f, "inside the approach", m.v.front(), m.v.back());
  }
  // The generic centre dash ending at -6.5 m sets the phase; keep the 6.5 m rhythm through both junction pads.
  check(std::abs(sp::kFirstDash - (-6.5f + sp::kGap)) < 1e-4f, "phase continues the generic dash");
  check(plan.ownsCentre(plan.at(0, 0)) && plan.ownsCentre(plan.at(20, .1f)) && !plan.ownsCentre(plan.at(-7, 0)) &&
            !plan.ownsCentre(plan.at(25, 0)) && !plan.ownsCentre(plan.at(5, 2.6f)),
        "centre window");
  check(plan.dropsGiveWay(sp::kDrives[0]) && plan.dropsGiveWay(sp::kDrives[1]) && !plan.dropsGiveWay(sp::kRoad), "give-way owners");
  // open() keeps everything off Street 201 and the parts of a run outside the window.
  float kept = 0;
  plan.open(sp::kRoad, -20.f, 30.f, [&](float s) { return plan.at(s, 0); }, [&](float a, float b) { kept += b - a; });
  check(std::abs(kept - (50.f - (sp::kOwn1 - sp::kOwn0))) < .25f, "open keeps outside the window", kept);
  kept = 0;
  plan.open(sp::kDrives[0], 0.f, 10.f, [&](float s) { return plan.at(s, 0); }, [&](float a, float b) { kept += b - a; });
  check(std::abs(kept - 10.f) < 1e-4f, "open ignores other ways", kept);

  // Fallbacks: each surveyed guard alone turns the plan off.
  auto variant = [&](auto&& change, const char* why) {
    MapData m = map;
    for (auto& w : m.ways) change(w);
    sp::Plan p(m);
    check(!p.ok && p.marks().empty() && !p.dropsGiveWay(sp::kDrives[0]) && !p.ownsCentre(plan.at(0, 0)), why);
  };
  variant([](Way& w) { if (w.id == sp::kDrives[1]) w.pts[2].x += .08f; }, "fallback: second drive end moved");
  variant([](Way& w) { if (w.id == sp::kDrives[0]) w.id = 1; }, "fallback: first drive missing");
  variant([](Way& w) { if (w.id == sp::kRoad) w.tags["width"] = "8"; }, "fallback: street width");
  variant([](Way& w) { if (w.id == sp::kRoad) w.pts[5].x += .1f; }, "fallback: drive node moved");
  variant([](Way& w) { if (w.id == sp::kRoad) w.tags["oneway"] = "yes"; }, "fallback: one-way");
  variant([](Way& w) { if (w.id == sp::kRoad) w.pts[3].z += .2f; }, "fallback: zebra node moved");
}
}  // namespace

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  planChecks(map);
  sp::Plan plan(map);
  if (!plan.ok) { std::fprintf(stderr, "FAIL street201paint: no plan\n"); return 1; }
  const auto marks = plan.marks();
  Built real(map, plan);

  // Centre at u = 0: generic dash -8..-6.5, then ours. The longest bare stretch before the zigzag is one gap.
  auto onDash = [](float s) {
    for (float d : {-8.f, -1.5f, 5.f, 11.5f, 18.f}) if (s > d - .04f && s < d + 1.5f + .04f) return 1;
    for (float d : {-8.f, -1.5f, 5.f, 11.5f, 18.f}) if (s > d + .06f && s < d + 1.5f - .06f) return 2;
    return 0;
  };
  float bare = 0, longest = 0;
  int centreBad = 0;
  for (float s = -8.5f; s < 22.4f; s += .05f) {
    bool p = real.painted(plan.at(s, 0));
    int want = onDash(s);
    if ((want == 2 && !p) || (!want && p)) { if (!centreBad) std::fprintf(stderr, "centre mismatch at %.2f painted %d\n", s, p); ++centreBad; }
    bare = p ? 0 : bare + .05f;
    if (s > -6.5f) longest = std::max(longest, bare);
  }
  check(!centreBad, "centre dashes at the planned stations", float(centreBad));
  check(longest < 5.1f, "no centre gap longer than one 5 m gap before the zigzag", longest);
  for (float s : {23.f, 25.f, 27.5f}) check(real.painted(plan.at(s, .5f)) || real.painted(plan.at(s, -.5f)) || real.painted(plan.at(s, 0)) ||
                                            real.painted(plan.at(s, .3f)) || real.painted(plan.at(s, -.3f)), "zigzag kept", s);

  // Right edge 2.62 m east: blocks across both mouths, solid to the zigzag zone, nothing past it.
  int edgeBad = 0, blocks = 0;
  for (float s = -6.f; s < 22.45f; s += .05f) {
    bool p = real.painted(plan.at(s, sp::kEdgeU));
    float f = s - sp::kBlock0, k = std::floor(f / sp::kBlockPitch), in = f - k * sp::kBlockPitch;
    int want = 0;
    const bool row = s >= sp::kBlock0 - .04f && k <= 20;
    if (row) want = in > .04f && in < sp::kBlockLen - .04f ? 2 : (in < -.04f + 0 || in > sp::kBlockLen + .04f ? 0 : 1);
    if (s > sp::kSolid0 + .04f && s < sp::kSolid1 - .04f) want = 2;
    if ((s > sp::kSolid0 - .04f && s <= sp::kSolid0 + .04f) || (s >= sp::kSolid1 - .04f && s < sp::kSolid1 + .04f)) want = 1;
    if (row && in > .04f && in < .06f) ++blocks;
    // Offsets on the inside of the 2.5 degree bend at the second drive's node shift by up to 0.12 m.
    if (std::abs(s - plan.st[2]) < .2f) want = 1;
    if ((want == 2 && !p) || (!want && p)) {
      if (!edgeBad) {
        std::fprintf(stderr, "edge mismatch at %.2f painted %d\n", s, p);
        for (const auto& t : real.paint) {
          auto l = plan.locate((t.p[0] + t.p[1] + t.p[2]) / 3.f);
          if (std::abs(l[0] - s) < 1 && std::abs(l[1] - sp::kEdgeU) < .3f) {
            std::fprintf(stderr, "  tri");
            for (const Vec3& q : t.p) { auto v = plan.locate(q); std::fprintf(stderr, " (%.3f %.3f %.3f)", v[0], v[1], q.y); }
            std::fprintf(stderr, "\n");
          }
        }
      }
      ++edgeBad;
    }
  }
  check(!edgeBad, "edge blocks and solid edge at the planned stations", float(edgeBad));
  check(blocks == 21, "21 mouth blocks", float(blocks));

  // The generic give-way rows inside both drives are gone; nothing painted east of the carriageway.
  int east = 0;
  for (const auto& t : real.paint) {
    auto l = plan.locate((t.p[0] + t.p[1] + t.p[2]) / 3.f);
    if (l[0] > -6 && l[0] < 18 && l[1] > 3.2f) ++east;
  }
  check(!east, "no give-way rows in the drives", float(east));

  // Ours: seated on the asphalt under every vertex, nothing past the zigzag start, no overlap with other paint,
  // covers, gutters, kerbs or patches.
  int mine = 0, unseated = 0, overlaps = 0, patches = 0;
  float lo = 1, hi = -1;
  std::vector<const Tri*> others;
  for (const auto& t : real.paint) if (!ours(plan, marks, (t.p[0] + t.p[1] + t.p[2]) / 3.f)) others.push_back(&t);
  for (const auto& t : real.other) others.push_back(&t);
  for (const auto& t : real.paint) {
    Vec3 c = (t.p[0] + t.p[1] + t.p[2]) / 3.f;
    if (!ours(plan, marks, c)) continue;
    ++mine;
    check(plan.locate(c)[0] < sp::kZebra - 10.5f - .3f, "clear of the zigzag zone and crossing", plan.locate(c)[0]);
    for (const Vec3& p : t.p) {
      float h = real.groundAt(p);
      if (std::isnan(h)) { ++unseated; continue; }
      lo = std::min(lo, p.y - h); hi = std::max(hi, p.y - h);
    }
    for (const Tri* o : others) if (overlap2(Built::flat(t), Built::flat(*o), .001f)) {
      if (o->mat == Asphalt) { ++patches; continue; }  // repair patches sit under paint like any other line
      if (!overlaps) std::fprintf(stderr, "overlap at s %.2f u %.2f with mat %u\n", plan.locate(c)[0], plan.locate(c)[1], o->mat);
      ++overlaps;
    }
  }
  check(mine >= 2 * (4 + 21 + 1), "our triangles emitted", float(mine));
  check(!unseated, "every vertex over road asphalt", float(unseated));
  check(lo >= .007f && hi <= .013f, "seated 10 mm above the asphalt", lo, hi);
  check(!overlaps, "no overlap with other paint, covers, gutters or patches", float(overlaps));
  std::printf("street201paint real: %d over repair patches\n", patches);
  std::printf("street201paint real: %d triangles of ours, lift %.4f..%.4f m, marks %zu tris, bytes %zu (markings %zu)\n", mine, lo, hi,
              real.markTris, real.stats.bytes, real.stats.bytesMarkings);

  // Fallback build: the second drive's end 8 cm off. Generic paint returns; nothing else changes shape.
  MapData moved = map;
  for (auto& w : moved.ways) if (w.id == sp::kDrives[1]) w.pts[2].x += .08f;
  Built fb(moved, plan);
  int giveWay = 0, edge = 0;
  for (const auto& t : fb.paint) {
    auto l = plan.locate((t.p[0] + t.p[1] + t.p[2]) / 3.f);
    if (l[0] > -1 && l[0] < 15.5f && l[1] > 5.f && l[1] < 7.f) ++giveWay;
    if (l[0] > -4 && l[0] < 22 && std::abs(l[1] - sp::kEdgeU) < .1f) ++edge;
  }
  check(giveWay >= 24, "fallback: generic give-way rows in both drives", float(giveWay));
  check(!edge, "fallback: no edge marks", float(edge));
  check(fb.barriers == real.barriers, "same road barriers", float(fb.barriers), float(real.barriers));
  check(fb.nonPaint == real.nonPaint, "same non-paint triangle count", float(fb.nonPaint), float(real.nonPaint));
  std::printf("street201paint fallback: %d give-way triangles in the drives, marks %zu tris (real %zu), bytes %zu, barriers %zu\n",
              giveWay, fb.markTris, real.markTris, fb.stats.bytes, fb.barriers);
  for (const auto& n : real.stats.notes) if (n.rfind("road paint", 0) == 0) std::printf("%s\n", n.c_str());
  if (failures) { std::fprintf(stderr, "street201paint: %d failures\n", failures); return 1; }
  std::printf("street201paint: ok\n");
}
