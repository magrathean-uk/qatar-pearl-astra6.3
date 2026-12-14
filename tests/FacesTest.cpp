// Faces: the sculpted heads of the walkers and the seated quay guests (src/PersonHead.hpp, docs/Faces.md).
// Crossed or intersecting geometry between head parts, features mounted on the skin, cloth outside the face, hot spot
// rays from street and terrace cameras to the eyes, nose and mouth, anchors, triangle budgets and build cost.
// Portable C++20; lane: test (Linux). tests/check-faces.sh.
#include "Quays.hpp"
#include "StreetLifeKit.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace pearl;
namespace pearl::streetlife::kit { personhead::Spec walkerHead(int outfit, int q); Vec3 walkerHeadCentre(); }
namespace ph = pearl::personhead;
namespace qg = pearl::quays::guests;
namespace sk = pearl::streetlife::kit;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
struct Tri { Vec3 a, b, c; };
static std::vector<Tri> tris(const Mesh& m, size_t t0, size_t t1) { std::vector<Tri> r; for (size_t t = t0; t < t1; t++) r.push_back({m.v[m.i[3 * t]].p, m.v[m.i[3 * t + 1]].p, m.v[m.i[3 * t + 2]].p}); return r; }
static bool rayTri(Vec3 o, Vec3 d, const Tri& t, float& dist) {
  Vec3 e1 = t.b - t.a, e2 = t.c - t.a, p = cross(d, e2); float det = dot(e1, p); if (std::fabs(det) < 1e-12f) return false;
  float inv = 1 / det; Vec3 s = o - t.a; float u = dot(s, p) * inv; if (u < 0 || u > 1) return false;
  Vec3 q = cross(s, e1); float v = dot(d, q) * inv; if (v < 0 || u + v > 1) return false;
  dist = dot(e2, q) * inv; return dist > 0;
}
static bool segTri(Vec3 a, Vec3 b, const Tri& t) { float d; Vec3 dir = b - a; float L = length(dir); if (L < 1e-9f) return false; return rayTri(a, dir / L, t, d) && d < L; }
static bool triTri(const Tri& x, const Tri& y) {
  Vec3 lo{std::min({x.a.x, x.b.x, x.c.x}), std::min({x.a.y, x.b.y, x.c.y}), std::min({x.a.z, x.b.z, x.c.z})}, hi{std::max({x.a.x, x.b.x, x.c.x}), std::max({x.a.y, x.b.y, x.c.y}), std::max({x.a.z, x.b.z, x.c.z})};
  if (std::max({y.a.x, y.b.x, y.c.x}) < lo.x || std::min({y.a.x, y.b.x, y.c.x}) > hi.x || std::max({y.a.y, y.b.y, y.c.y}) < lo.y || std::min({y.a.y, y.b.y, y.c.y}) > hi.y ||
      std::max({y.a.z, y.b.z, y.c.z}) < lo.z || std::min({y.a.z, y.b.z, y.c.z}) > hi.z) return false;
  return segTri(x.a, x.b, y) || segTri(x.b, x.c, y) || segTri(x.c, x.a, y) || segTri(y.a, y.b, x) || segTri(y.b, y.c, x) || segTri(y.c, y.a, x);
}
static size_t crossings(const Mesh& m, const ph::Built& b, ph::Part p, ph::Part q) {
  auto A = tris(m, b.tri[p][0], b.tri[p][1]), Bt = tris(m, b.tri[q][0], b.tri[q][1]); size_t n = 0;
  for (auto& x : A) for (auto& y : Bt) if (triTri(x, y)) { if (!n && getenv("FACES_DEBUG")) { Vec3 c = (x.a + x.b + x.c) / 3; std::printf("    first crossing near (%.3f, %.3f, %.3f)\n", c.x, c.y, c.z); } n++; }
  return n;
}
static bool hd_oval(Vec3 q) { return q.x * q.x / (0.056f * 0.056f) + (q.y + 0.03f) * (q.y + 0.03f) / (0.068f * 0.068f) < 1; }   // brows to chin, cheek to cheek
static const char* kPart[] = {"skin", "eyes", "brows", "nose", "lips", "ears", "hair", "beard", "cover", "agal", "glasses"};
// one head built alone at the origin: mounting, crossings
static void headAlone(const std::string& name, const ph::Spec& s, size_t& total) {
  Geo g; ph::Built b = ph::build(g, s, {0, 0, 0}); total += g.m.i.size() / 3;
  std::string e = Geo::validate(g.m); CHECK(e.empty(), "%s: %s", name.c_str(), e.c_str());
  // gap of every vertex of a part to the skin (base metres)
  struct Lim { float lo, hi; };
  const Lim lim[ph::PCount] = {{-1, 1}, {0.0002f, 0.0045f}, {0.0002f, 0.0045f}, {-0.0018f, 0.0185f}, {0.0001f, 0.0045f}, {-0.006f, 0.03f}, {0.0007f, 0.08f},
                               {0.0004f, 0.0075f}, {0.004f, 1}, {0.008f, 1}, {0.0015f, 0.05f}};
  for (int p = 1; p < ph::PCount; p++) {
    if (b.tri[p][1] == b.tri[p][0]) continue;
    float lo = 9, hi = -9;
    for (size_t t = b.tri[p][0]; t < b.tri[p][1]; t++) for (int k = 0; k < 3; k++) { float gp = ph::skinGap(s, {0, 0, 0}, g.m.v[g.m.i[3 * t + k]].p); lo = std::min(lo, gp); hi = std::max(hi, gp); }
    CHECK(lo >= lim[p].lo && hi <= lim[p].hi, "%s: %s gap to the skin %.4f..%.4f m outside %.4f..%.4f", name.c_str(), kPart[p], lo, hi, lim[p].lo, lim[p].hi);
  }
  // crossed geometry between parts that must never meet
  const std::pair<ph::Part, ph::Part> pairs[] = {{ph::PCover, ph::PSkin}, {ph::PCover, ph::PEyes}, {ph::PCover, ph::PBrows}, {ph::PCover, ph::PNose}, {ph::PCover, ph::PLips},
      {ph::PCover, ph::PBeard}, {ph::PCover, ph::PHair}, {ph::PCover, ph::PEars}, {ph::PBand, ph::PSkin}, {ph::PHair, ph::PSkin}, {ph::PHair, ph::PEars}, {ph::PHair, ph::PBrows},
      {ph::PBeard, ph::PSkin}, {ph::PBeard, ph::PLips}, {ph::PBeard, ph::PNose}, {ph::PEyes, ph::PBrows}, {ph::PEyes, ph::PNose}, {ph::PBrows, ph::PNose},
      {ph::PGlasses, ph::PSkin}, {ph::PGlasses, ph::PNose}, {ph::PGlasses, ph::PBrows}, {ph::PGlasses, ph::PEyes}, {ph::PGlasses, ph::PHair}, {ph::PGlasses, ph::PEars}, {ph::PLips, ph::PNose}};
  for (auto [p, q] : pairs) { size_t n = crossings(g.m, b, p, q); CHECK(n == 0, "%s: %zu crossings between %s and %s", name.c_str(), n, kPart[p], kPart[q]); }
  // the face opening: no cloth in front of the face oval, the cloth reaches past the temples
  if (s.wear == 1 || s.wear == 2) {
    size_t inFront = 0;
    for (size_t t = b.tri[ph::PCover][0]; t < b.tri[ph::PCover][1]; t++) for (int k = 0; k < 3; k++) {
      Vec3 p = g.m.v[g.m.i[3 * t + k]].p; Vec3 q{p.x / s.size.x, p.y / s.size.y, p.z / s.size.z};
      if (q.z < -0.03f && hd_oval(q)) inFront++;
    }
    CHECK(inFront == 0, "%s: %zu cloth vertices over the face", name.c_str(), inFront);
  }
}
// hot spot rays from cameras round the front to the landmarks; nothing may sit in front of them
static int rays(const std::string& name, const Mesh& m, const ph::Built& b, Vec3 centre, int& cast, bool glasses) {
  std::vector<Tri> all = tris(m, 0, m.i.size() / 3); int bad = 0;
  struct T { Vec3 p; float tol; const char* n; } tg[] = {{b.eye[0], 0.004f, "left eye"}, {b.eye[1], 0.004f, "right eye"}, {b.noseTip, 0.005f, "nose"}, {b.mouth, 0.004f, "mouth"}};
  for (float el : {-8.f, 0.f, 15.f, 32.f}) for (float az = -40; az <= 40; az += 10) {
    float e = el * 0.0174533f, a = az * 0.0174533f; Vec3 dirTo{std::sin(a) * std::cos(e), std::sin(e), -std::cos(a) * std::cos(e)};
    Vec3 cam = centre + dirTo * 3.f;
    for (auto& t : tg) {
      Vec3 out = unit(t.p - centre); out.y *= 0.5f; if (dot(unit(out), dirTo) < 0.45f) continue;   // landmark turned away
      if (glasses && std::string(t.n).find("eye") != std::string::npos) continue;   // eyes behind sunglasses
      if (t.n[0] == 'l' && az > 25) continue;
      if (t.n[0] == 'r' && az < -25) continue;
      Vec3 d = unit(t.p - cam); float want = length(t.p - cam), best = 1e9f, h;
      for (auto& tr : all) if (rayTri(cam, d, tr, h) && h < best) best = h;
      cast++;
      if (best < want - t.tol) { bad++; if (bad <= 4) std::printf("  %s: %s hidden from az %.0f el %.0f by %.1f mm\n", name.c_str(), t.n, az, el, (want - best) * 1000); }
    }
  }
  return bad;
}
int main() {
  auto t0 = std::chrono::steady_clock::now();
  size_t total = 0; int nb = 0;
  for (int q = 0; q < 2; q++) {
    for (size_t i = 0; i < qg::personas().size(); i++) { headAlone("guest " + std::to_string(i) + " q" + std::to_string(q), qg::gd::headSpec(qg::personas()[i], q), total); nb++; }
    for (int o = 0; o < sk::kOutfits; o++) { headAlone("walker " + std::to_string(o) + " q" + std::to_string(q), sk::walkerHead(o, q), total); nb++; }
  }
  double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  std::printf("faces: %d heads checked in %.1f ms, %zu triangles\n", nb, ms, total);
  // budgets against the heads they replace (q0 and q1 head meshes with the neck, walker torso and far figure)
  const size_t baseQ0[12] = {578, 578, 515, 578, 369, 369, 332, 407, 448, 332, 369, 332}, baseQ1[12] = {100, 100, 100, 100, 76, 76, 68, 68, 68, 68, 76, 68};
  const size_t baseTorso[6] = {740, 740, 588, 504, 504, 516}, baseFar[6] = {1636, 1636, 1484, 1560, 1560, 1508};
  size_t sumNew = 0, sumOld = 0, sumNew1 = 0, sumOld1 = 0;
  int cast = 0, hidden = 0;
  auto tb = std::chrono::steady_clock::now(); int builds = 0;
  for (size_t i = 0; i < qg::personas().size(); i++) {
    const auto& P = qg::personas()[i]; ph::Built b; Mesh h0 = qg::gd::head(P, 0, &b), h1 = qg::gd::head(P, 1); builds += 2;
    std::string e = Geo::validate(h0) + Geo::validate(h1); CHECK(e.empty(), "guest head %zu: %s", i, e.c_str());
    size_t n0 = h0.i.size() / 3, n1 = h1.i.size() / 3; sumNew += n0; sumOld += baseQ0[i]; sumNew1 += n1; sumOld1 += baseQ1[i];
    std::printf("guest %2zu head: %4zu tris (was %3zu), %4zu verts; coarse %3zu (was %3zu)\n", i, n0, baseQ0[i], h0.v.size(), n1, baseQ1[i]);
    CHECK(n0 <= 760 && n1 <= 200 && h0.v.size() <= 900, "guest %zu head over budget", i);
    hidden += rays("guest " + std::to_string(i), h0, b, qg::gd::headCentre(P), cast, P.face == 4);
    // anchors: crown and chin where the old head sphere had them
    Vec3 lo, hi; Geo::bounds(h0, lo, hi); float s = std::sqrt(P.stature), c = 0.15f * s;
    CHECK(hi.y > c + 0.1f * s && hi.y < c + 0.145f * s, "guest %zu crown at %.3f", i, hi.y);
    CHECK(b.chin.y > c - 0.105f * s && b.chin.y < c - 0.075f * s, "guest %zu chin at %.3f", i, b.chin.y);
    CHECK(b.eye[0].y > c - 0.01f && b.eye[0].y < c + 0.02f && std::fabs(b.eye[0].x + b.eye[1].x) < 1e-4f, "guest %zu eyes off their anchors", i);
  }
  for (int o = 0; o < sk::kOutfits; o++) {
    Mesh t = sk::personPart(o, sk::Torso), f = sk::personPart(o, sk::Far); builds += 2;
    std::string e = Geo::validate(t); CHECK(e.empty(), "walker torso %d: %s", o, e.c_str());
    std::printf("walker %d torso: %4zu tris (was %3zu), far figure %4zu (was %4zu)\n", o, t.i.size() / 3, baseTorso[o], f.i.size() / 3, baseFar[o]);
    CHECK(t.i.size() / 3 <= baseTorso[o] + 420 && f.i.size() / 3 <= baseFar[o], "walker %d over budget", o);
    Geo g; ph::Built b = ph::build(g, sk::walkerHead(o, 0), sk::walkerHeadCentre());
    hidden += rays("walker " + std::to_string(o), t, b, sk::walkerHeadCentre(), cast, sk::walkerHead(o, 0).glasses);
  }
  double bms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tb).count();
  std::printf("guest heads %zu tris against %zu (%+.0f%%), coarse %zu against %zu; %d hot spot rays, %d hidden; %d meshes built in %.1f ms\n",
              sumNew, sumOld, 100.0 * (double(sumNew) / sumOld - 1), sumNew1, sumOld1, cast, hidden, builds, bms);
  CHECK(hidden == 0, "%d hot spot rays blocked", hidden);
  CHECK(sumNew <= sumOld * 135 / 100 && sumNew1 <= sumOld1 * 130 / 100, "guest heads %zu tris (coarse %zu), over 135%% of %zu (130%% of %zu)", sumNew, sumNew1, sumOld, sumOld1);
  CHECK(bms < 250, "head builds took %.1f ms", bms);
  // hair is not a helmet: the parted crop differs side to side
  { ph::Spec s = qg::gd::headSpec(qg::personas()[6], 0); s.hair_ = 2; Geo g; ph::Built b = ph::build(g, s, {0, 0, 0}); float asym = 0;
    for (size_t t = b.tri[ph::PHair][0]; t < b.tri[ph::PHair][1]; t++) { Vec3 p = g.m.v[g.m.i[3 * t]].p; float best = 9;
      for (size_t u = b.tri[ph::PHair][0]; u < b.tri[ph::PHair][1]; u++) { Vec3 q = g.m.v[g.m.i[3 * u]].p; best = std::min(best, length(Vec3{-q.x, q.y, q.z} - p)); }
      asym = std::max(asym, best); }
    CHECK(asym > 0.002f, "parted hair is symmetric (%.4f m)", asym); }
  if (fails) { std::printf("check-faces: %d failure(s)\n", fails); return 1; }
  std::printf("check-faces: ok\n");
  return 0;
}
