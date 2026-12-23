// Measured western berths of Porto Arabia (src/WestBerths.hpp, docs/PierAB.md): the 37 stern-to yachts and 12 outer
// launches sit on their surveyed spots, rows are dense where the survey is dense, no hull crosses another, a deck or the
// clear cross access, the basin fairway stays open, Pier A and B decks are full width without spilling over water, the
// two launches keep clear, and a changed or partial map falls back to the generic berths. Portable C++23; lane: test.
#include "StreetLife.hpp"
#include "WestBerths.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
using namespace pearl;
namespace sl = pearl::streetlife;
namespace wb = pearl::streetlife::westberths;
namespace pearl { void buildSigns(Scene&, const MapData&) {} }   // owned by the Signs layer; no-op here only
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
constexpr float kDeg = 3.14159265f / 180.f;
static bool isAB(const sl::Boat& b) { return b.pier == wb::kPierA || b.pier == wb::kPierB; }
static bool inHull(const sl::Boat& b, Vec3 q, float pad) {
  Vec3 d = q - b.p; d.y = 0;
  return std::fabs(dot(d, forward(b.yaw))) < b.len * 0.5f + pad && std::fabs(dot(d, right(b.yaw))) < b.beam * 0.5f + pad;
}
static bool obb(const sl::Boat& A, const sl::Boat& B, float pad) {
  Vec3 ax[4] = {forward(A.yaw), right(A.yaw), forward(B.yaw), right(B.yaw)};
  Vec3 d = B.p - A.p; d.y = 0;
  for (auto& u : ax) {
    auto e = [&](const sl::Boat& q) { return std::fabs(dot(forward(q.yaw), u)) * q.len * 0.5f + std::fabs(dot(right(q.yaw), u)) * q.beam * 0.5f; };
    if (std::fabs(dot(d, u)) > e(A) + e(B) + pad) return false;
  }
  return true;
}
static float segDist(Vec3 a, Vec3 b, Vec3 p, float* tOut = nullptr) {
  float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
  float t = l2 > 1e-9f ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / l2, 0.f, 1.f) : 0.f;
  if (tOut) *tOut = t;
  return std::hypot(p.x - a.x - dx * t, p.z - a.z - dz * t);
}
static bool inRing(const std::vector<Vec3>& r, float x, float z) {
  bool in = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if ((r[i].z > z) != (r[j].z > z) && x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x) in = !in;
  return in;
}
static float ringDist(const std::vector<Vec3>& r, Vec3 p) {
  float best = 1e9f;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) best = std::min(best, segDist(r[j], r[i], p));
  return best;
}
static std::vector<Vec3> hullSamples(const sl::Boat& b) {
  std::vector<Vec3> out;
  for (int i = 0; i <= 8; i++) for (int j = -2; j <= 2; j++) out.push_back(b.p + forward(b.yaw) * ((i / 8.f - 0.5f) * b.len) + right(b.yaw) * (j * 0.25f * b.beam));
  return out;
}
struct Survey { std::string row; int seg; float along, x, z, heading, len; };
static std::vector<Survey> readSurvey(const char* path) {
  std::vector<Survey> out; std::ifstream f(path); std::string line; std::getline(f, line);
  while (std::getline(f, line)) {
    if (line.empty()) continue;
    std::vector<std::string> c; std::stringstream ss(line); std::string tok;
    while (std::getline(ss, tok, ',')) c.push_back(tok);
    if (c.size() < 13) continue;
    out.push_back({c[0], std::stoi(c[2]), std::stof(c[3]), std::stof(c[8]), std::stof(c[9]), std::stof(c[11]), std::stof(c[12])});
  }
  return out;
}
static const Way* find(const MapData& m, int64_t id) { for (auto& w : m.ways) if (w.id == id) return &w; return nullptr; }

int main(int argc, char** argv) {
  const char* path = argc > 1 ? argv[1] : "assets/pearl.map";
  MapData map = loadMap(path);
  const Way* pa = find(map, wb::kPierA); const Way* pbw = find(map, wb::kPierB);
  CHECK(pa && pbw && wb::matches(*pa) && wb::matches(*pbw), "recorded Pier A and B outlines not found");
  if (!pa || !pbw) return 1;
  std::vector<Vec3> ring(pbw->pts.begin(), pbw->pts.end());   // the two outlines close one deck ring
  ring.insert(ring.end(), pa->pts.begin() + 1, pa->pts.end() - 1);
  Scene sc;
  sl::Stats st = sl::buildStats(sc, map);
  for (auto& n : st.notes) CHECK(n.find("measured berths") == std::string::npos, "note: %s", n.c_str());
  const auto& B = sl::boats();
  std::vector<sl::Boat> ab;
  for (auto& b : B) if (isAB(b)) ab.push_back(b);
  // ---- survey match
  auto survey = readSurvey("docs/ref/WestBerths.csv");
  CHECK(survey.size() == 49, "survey has %zu rows", survey.size());
  int rowsA = 0; for (auto& s : survey) rowsA += s.row == "A";
  int matched[2] = {0, 0}, total[2] = {0, 0}; float errC = 0, errH = 0, errL = 0, worstC = 0, worstH = 0;
  std::vector<int> used(ab.size(), 0);
  for (auto& s : survey) {
    bool big = s.row != "Bsmall"; total[!big]++;
    Vec3 f = forward(s.heading * kDeg);
    Vec3 c = Vec3{s.x, 0, s.z} + f * (0.5f * s.len); c.y = -1.5f;
    int best = -1; float bd = 1e9f;
    for (size_t i = 0; i < ab.size(); i++) {
      if ((ab[i].len > 16.f) != big || used[i]) continue;
      float d = std::hypot(ab[i].p.x - c.x, ab[i].p.z - c.z);
      if (d < bd) { bd = d; best = int(i); }
    }
    if (best < 0) { CHECK(false, "%s berth at (%.1f,%.1f) has no boat", s.row.c_str(), s.x, s.z); continue; }
    const auto& b = ab[size_t(best)];
    float dh = std::fabs(wb::wrapPi(b.yaw - s.heading * kDeg)) / kDeg;
    if (!big) dh = std::min(dh, 180.f - dh);  // alongside: either way round
    bool ok = big ? bd < 4.5f && dh < 10.f && b.len > s.len * 0.85f && b.len < s.len * 1.1f : bd < 4.f && dh < 25.f && b.len > s.len * 0.8f && b.len < s.len * 1.25f;
    if (!ok) std::printf(big ? "FAIL " : "  off: ");
    if (!ok) fails += big;
    if (!ok) std::printf("%s berth (%.1f,%.1f) %.1f m: nearest boat %.1f m off, heading %.1f deg off, %.1f m long", s.row.c_str(), s.x, s.z, s.len, bd, dh, b.len), std::printf(ok ? "" : "\n");
    if (ok) { matched[!big]++; used[size_t(best)] = 1; }
    if (big) { errC += bd; errH += dh; errL += std::fabs(b.len - s.len); worstC = std::max(worstC, bd); worstH = std::max(worstH, dh); }
  }
  int top = 0;
  const Vec3 t0 = pbw->pts[10], t1 = pbw->pts[11];
  for (auto& b : ab) if (b.len < 16.f && segDist(t0, t1, b.p) < 4.f && b.p.x > -950.f) top++;
  CHECK(top >= 4 && top <= 8, "%d small craft alongside the top of Pier B", top);
  CHECK(int(ab.size()) == total[0] + total[1] + top, "%zu boats on Piers A and B, expected %d", ab.size(), total[0] + total[1] + top);
  // ---- hulls: no overlap, no hull on a deck or land, nothing crosswise
  int overlaps = 0, onDeck = 0, broadside = 0;
  for (size_t i = 0; i < ab.size(); i++) {
    for (auto& o : B) if ((o.p.x != ab[i].p.x || o.p.z != ab[i].p.z) && std::hypot(o.p.x - ab[i].p.x, o.p.z - ab[i].p.z) < 0.5f * (o.len + ab[i].len) + 2 && obb(ab[i], o, 0.3f)) overlaps++;
    for (Vec3 q : hullSamples(ab[i])) if (inRing(ring, q.x, q.z) || !sl::water(q.x, q.z)) { onDeck++; break; }
    // the nearest edge of the ring decides the expected attitude: stern-to yachts square to it, launches parallel
    float bd = 1e9f; Vec3 ed{};
    Vec3 stern = ab[i].p - forward(ab[i].yaw) * (0.5f * ab[i].len);
    for (size_t k = 0, j = ring.size() - 1; k < ring.size(); j = k++) {
      float d = segDist(ring[j], ring[k], ab[i].len > 16.f ? stern : ab[i].p);
      if (d < bd && std::hypot(ring[k].x - ring[j].x, ring[k].z - ring[j].z) > 4.f) { bd = d; ed = unit(ring[k] - ring[j]); }
    }
    float c = std::fabs(dot(forward(ab[i].yaw), ed));   // 0 square, 1 parallel
    if (ab[i].len > 16.f ? c > std::sin(30 * kDeg) : c < std::cos(15 * kDeg)) { broadside++; std::printf("  crosswise boat at (%.1f,%.1f) %.1f m\n", ab[i].p.x, ab[i].p.z, ab[i].len); }
  }
  CHECK(overlaps == 0, "%d hull pairs closer than 0.3 m", overlaps);
  CHECK(onDeck == 0, "%d hulls over the deck ring or land", onDeck);
  CHECK(broadside == 0, "%d crosswise hulls", broadside);
  // ---- the cross access of Pier B stays clear (survey: no berths along the middle of the inner north face)
  int access = 0;
  const Vec3 n0 = pbw->pts[28], n1 = pbw->pts[29];
  for (auto& b : ab) for (Vec3 q : hullSamples(b)) { float t; float d = segDist(n0, n1, q, &t); float lineZ = n0.z + (n1.z - n0.z) * (q.x - n0.x) / (n1.x - n0.x); if (d < 25.f && q.z > lineZ && q.x > -995.f && q.x < -915.f) { access++; break; } }
  CHECK(access == 0, "%d hulls in the clear cross access", access);
  // ---- the basin fairway between the rows stays open, and joins the open water to the south
  float narrow = 1e9f;
  for (float z = 70; z <= 205; z += 5) {
    auto blocked = [&](float x) { Vec3 q{x, -1.5f, z}; if (!sl::water(x, z) || inRing(ring, x, z)) return true; for (auto& b : B) if (std::hypot(b.p.x - x, b.p.z - z) < b.len && inHull(b, q, 0.5f)) return true; return false; };
    float lo = -945, hi = -945;
    if (blocked(-945)) { narrow = 0; break; }
    while (!blocked(lo - 0.5f) && lo > -1100) lo -= 0.5f;
    while (!blocked(hi + 0.5f) && hi < -780) hi += 0.5f;
    narrow = std::min(narrow, hi - lo);
  }
  CHECK(narrow >= 40.f, "basin fairway narrows to %.1f m", narrow);
  int southBlock = 0;
  for (float z = 60; z <= 260; z += 1) for (float dx = -6; dx <= 6; dx += 2) { float x = -945 + dx; for (auto& b : B) if (std::hypot(b.p.x - x, b.p.z - z) < b.len && inHull(b, {x, -1.5f, z}, 0.5f)) southBlock++; }
  CHECK(southBlock == 0, "the channel out of the basin is blocked at %d samples", southBlock);
  // ---- the two cruising launches: unchanged count, frame-rate independent, never in a hull or over the deck
  CHECK(st.movingBoats == 2, "%zu moving launches", st.movingBoats);
  int launchHits = 0; float launchMin = 1e9f;
  for (float t = 0; t < 900.f; t += 0.25f) {
    auto m = sl::movingBoats(t), m2 = sl::movingBoats(t);
    for (size_t k = 0; k < m.size(); k++) {
      CHECK(m[k].p.x == m2[k].p.x && m[k].p.z == m2[k].p.z && m[k].yaw == m2[k].yaw, "launch %zu not a pure function of time", k);
      for (int a = -2; a <= 2; a++) {
        Vec3 q = m[k].p + forward(m[k].yaw) * (a * 0.25f * m[k].len);
        if (inRing(ring, q.x, q.z)) launchHits++;
        for (auto& b : ab) { if (inHull(b, q, 2.f)) launchHits++; launchMin = std::min(launchMin, std::hypot(b.p.x - q.x, b.p.z - q.z) - 0.5f * b.len); }
      }
    }
  }
  CHECK(launchHits == 0, "launches touch the measured berths or deck %d times", launchHits);
  // ---- full-width deck on the two outlines, and no deck spilling far over open water
  struct Tri { Vec3 a, b, c; };
  std::vector<Tri> deck;
  for (auto& o : sc.objects) {
    const Mesh& m = sc.meshes[o.mesh];
    if (o.yaw != 0 || o.scale.x != 1) continue;
    for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
      const Vertex &a = m.v[m.i[i]], &b = m.v[m.i[i + 1]], &c = m.v[m.i[i + 2]];
      if (a.mat != Wood || std::fabs(a.p.y + o.p.y + 1.08f) > 0.02f || std::fabs(b.p.y - a.p.y) > 0.01f || std::fabs(c.p.y - a.p.y) > 0.01f) continue;
      Tri t{a.p + o.p, b.p + o.p, c.p + o.p};
      float cx = (t.a.x + t.b.x + t.c.x) / 3, cz = (t.a.z + t.b.z + t.c.z) / 3;
      if (cx < -1080 || cx > -780 || cz < 0 || cz > 450) continue;
      deck.push_back(t);
    }
  }
  auto covered = [&](float x, float z) {
    for (auto& t : deck) {
      float d1 = (x - t.b.x) * (t.a.z - t.b.z) - (t.a.x - t.b.x) * (z - t.b.z);
      float d2 = (x - t.c.x) * (t.b.z - t.c.z) - (t.b.x - t.c.x) * (z - t.c.z);
      float d3 = (x - t.a.x) * (t.c.z - t.a.z) - (t.c.x - t.a.x) * (z - t.a.z);
      if (!(((d1 < 0) || (d2 < 0) || (d3 < 0)) && ((d1 > 0) || (d2 > 0) || (d3 > 0)))) return true;
    }
    return false;
  };
  std::vector<const Way*> others;
  for (auto& w : map.ways) if (w.get("man_made") == "pier" && w.get("pearl") == "line" && w.id != wb::kPierA && w.id != wb::kPierB) others.push_back(&w);
  int inside = 0, holes = 0, spill = 0;
  for (float x = -1060; x <= -800; x += 1.f) for (float z = 30; z <= 420; z += 1.f) {
    Vec3 q{x, 0, z};
    float rd = ringDist(ring, q);
    if (rd > 40) continue;
    bool in = inRing(ring, x, z);
    if (in && rd > 0.6f) { inside++; if (!covered(x, z)) { if (holes++ < 12 && std::getenv("BERTHS_DEBUG")) std::printf("  hole %.0f %.0f\n", x, z); } }
    else if (!in && rd > 1.6f && rd < 30) {
      bool nearOther = false;
      for (auto* w : others) for (size_t i = 1; i < w->pts.size() && !nearOther; i++) nearOther = segDist(w->pts[i - 1], w->pts[i], q) < 3.5f;
      if (!nearOther && covered(x, z)) spill++;
    }
  }
  CHECK(inside > 1500 && holes <= inside / 100, "Pier A and B deck: %d of %d interior samples uncovered", holes, inside);
  CHECK(spill == 0, "%d deck samples more than 1.6 m outside the outlines", spill);
  std::printf("berths: %d/%d yachts and %d/%d launches on their surveyed spots, %d top craft, %zu on Piers A and B, of %zu boats\n",
              matched[0], total[0], matched[1], total[1], top, ab.size(), B.size());
  std::printf("berths: yacht centre error mean %.2f m (max %.2f), heading mean %.1f deg (max %.1f), length mean %.2f m\n",
              errC / std::max(1, total[0]), worstC, errH / std::max(1, total[0]), worstH, errL / std::max(1, total[0]));
  std::printf("berths: fairway at least %.0f m, launches at least %.1f m from a measured hull end, deck %d samples, %d holes\n", narrow, launchMin, inside, holes);
  CHECK(matched[0] == total[0] && matched[1] >= total[1] - 1, "survey match %d/%d, %d/%d", matched[0], total[0], matched[1], total[1]);
  // ---- fallback: an edited Pier B outline keeps generic berths there; a map without both piers builds quietly
  {
    MapData m2 = map;
    for (auto& w : m2.ways) if (w.id == wb::kPierB) w.pts[5].x += 0.5f;
    Scene s2; sl::Stats st2 = sl::buildStats(s2, m2);
    bool noted = false; for (auto& n : st2.notes) noted |= n.find("measured berths skipped") != std::string::npos;
    int onA = 0, onB = 0; for (auto& b : sl::boats()) { onA += b.pier == wb::kPierA; onB += b.pier == wb::kPierB; }
    CHECK(noted && onB > 0 && onA == rowsA, "edited Pier B: note %d, %d generic boats on B, %d measured on A", noted, onB, onA);
    MapData m3 = map;
    m3.ways.erase(std::remove_if(m3.ways.begin(), m3.ways.end(), [](const Way& w) { return w.id == wb::kPierA || w.id == wb::kPierB; }), m3.ways.end());
    Scene s3; sl::buildStats(s3, m3);
    int left = 0; for (auto& b : sl::boats()) left += isAB(b);
    CHECK(left == 0, "%d boats on missing piers", left);
  }
  if (fails) { std::printf("berths: %d failures\n", fails); return 1; }
  std::printf("berths: all checks passed\n");
  return 0;
}
