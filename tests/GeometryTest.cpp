// Geometry checks: winding/normals, volumes, UV seams, triangulation, arches, sweeps, transforms, examples.
#include "../src/Geo.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
using namespace pearl;
namespace pearl::geoexamples { uint32_t lampPost(Scene&); uint32_t palm(Scene&); uint32_t minaret(Scene&); uint32_t courtyardHouse(Scene&); uint32_t car(Scene&); uint32_t roadSegment(Scene&); }

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static bool approx(double a, double b, double rel, double abs = 1e-4) { return std::fabs(a - b) <= std::max(abs, rel * std::fabs(b)); }
static const Color C{0.5f, 0.5f, 0.5f};
static uint32_t rngState = 12345;
static float rnd() { rngState = rngState * 1664525u + 1013904223u; return float(rngState >> 8) / float(1 << 24); }
static const float PI = 3.14159265358979f;

static void valid(const char* name, const Geo& g) { std::string e = Geo::validate(g.m); CHECK(e.empty(), "%s: %s", name, e.c_str()); }
static void uvRange(const Mesh& m, float& u0, float& u1, float& v0, float& v1) {
  u0 = v0 = 1e30f; u1 = v1 = -1e30f; for (auto& q : m.v) { u0 = std::min(u0, q.u); u1 = std::max(u1, q.u); v0 = std::min(v0, q.v); v1 = std::max(v1, q.v); }
}
static float shoelace(const std::vector<Vec3>& r) { double a = 0; for (size_t i = 0; i < r.size(); i++) { Vec3 p = r[i], q = r[(i + 1) % r.size()]; a += double(p.z) * q.x - double(p.x) * q.z; } return float(a * 0.5); }
// area of the triangulation measured as seen from above, every triangle must be CCW from above
static double triAreaUp(const std::vector<Vec3>& all, const std::vector<uint32_t>& t, bool& allUp) {
  double s = 0; allUp = true;
  for (size_t k = 0; k + 2 < t.size(); k += 3) { Vec3 a = all[t[k]], b = all[t[k + 1]], c = all[t[k + 2]]; double ar = 0.5 * ((double(b.z) - a.z) * (c.x - a.x) - (double(b.x) - a.x) * (c.z - a.z)); if (ar <= 0) allUp = false; s += ar; }
  return s;
}

static void testBoxQuadTri() {
  Geo g; g.box({0, 0, 0}, {4, 1, 2}, C); valid("box", g);
  CHECK(g.m.v.size() == 24 && g.triangles() == 12, "box counts %zu %zu", g.m.v.size(), g.triangles());
  CHECK(approx(Geo::volume(g.m), 8, 1e-4), "box volume %f", Geo::volume(g.m));
  Geo y; y.box({0, 0, 0}, {4, 1, 2}, C, Wood, PI / 2); valid("box yaw", y);
  Vec3 lo, hi; Geo::bounds(y.m, lo, hi);
  CHECK(approx(hi.x - lo.x, 2, 1e-4) && approx(hi.z - lo.z, 4, 1e-4), "yaw 90deg maps local x to z: %f %f", hi.x - lo.x, hi.z - lo.z);
  Geo y2; y2.box({0, 0, 0}, {4, 1, 2}, C, Stucco, 0.5f); CHECK(approx(Geo::volume(y2.m), 8, 1e-4), "yaw volume");
  float u0, u1, v0, v1; uvRange(g.m, u0, u1, v0, v1); CHECK(approx(u1 - u0, 4, 1e-4) && approx(v1 - v0, 2, 1e-4), "box uv extents %f %f", u1 - u0, v1 - v0);
  for (auto& q : g.m.v) CHECK(q.mat == Stucco && q.c.x == 0.5f, "vertex material/colour");
  Geo o; o.obox({0, 0, 0}, {1, 2, 3}, C, Stucco, 0.3f, 0.4f, 0.5f); valid("obox", o); CHECK(approx(Geo::volume(o.m), 6, 1e-4), "obox volume");
  Geo p; p.obox({0, 0, 0}, {0.1f, 0.1f, 10}, C, Stucco, 0, 0.3f, 0); Vec3 plo, phi; Geo::bounds(p.m, plo, phi); CHECK(phi.y > 1.4f, "pitch up raises the nose: %f", phi.y);
  Geo r; r.obox({0, 0, 0}, {10, 0.1f, 0.1f}, C, Stucco, 0, 0, 0.3f); Vec3 rlo, rhi; Geo::bounds(r.m, rlo, rhi); CHECK(approx(rlo.y, -1.5, 0.05, 0.02), "positive roll drops the right side: %f", rlo.y);
  Geo q; q.quad({0, 0, 0}, {3, 0, 0}, {3, 2, 0}, {0, 2, 0}, C); valid("quad", q);
  CHECK(q.m.v[0].n.z > 0.99f, "quad a,b,c,d CCW seen from +z faces +z");
  uvRange(q.m, u0, u1, v0, v1); CHECK(approx(u1, 3, 1e-5) && approx(v1, 2, 1e-5), "quad uv 1/m %f %f", u1, v1);
  Geo q2; q2.quad({0, 0, 0}, {3, 0, 0}, {3, 2, 0}, {0, 2, 0}, C, Sign, 0.5f, 2); uvRange(q2.m, u0, u1, v0, v1); CHECK(approx(u1, 1.5, 1e-5) && approx(v1, 4, 1e-5), "quad custom uv");
  Geo q3; q3.quadUV({0, 0, 0}, {3, 0, 0}, {3, 2, 0}, {0, 2, 0}, C, Sign, 0, 0, 1, 1); uvRange(q3.m, u0, u1, v0, v1); CHECK(u1 == 1 && v1 == 1 && u0 == 0, "quadUV");
  Geo q4; q4.quad({0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, C); CHECK(q4.empty(), "degenerate quad ignored");
  Geo t; t.tri({0, 0, 0}, {0, 0, 1}, {1, 0, 0}, C); valid("tri", t); CHECK(t.m.v[0].n.y > 0.99f, "tri CCW from above faces up");
  Geo b; b.beam({0, 1, 0}, {0, 1, -5}, 0.4f, 0.2f, C); valid("beam", b); CHECK(approx(Geo::volume(b.m), 0.4 * 0.2 * 5, 1e-4), "beam volume");
  Vec3 blo, bhi; Geo::bounds(b.m, blo, bhi); CHECK(approx(bhi.x - blo.x, 0.4, 1e-3) && approx(bhi.y - blo.y, 0.2, 1e-3), "beam width is horizontal, depth vertical");
  Geo bv; bv.beam({0, 0, 0}, {0, 3, 0}, 0.3f, 0.3f, C); valid("beam vertical", bv); CHECK(approx(Geo::volume(bv.m), 0.27, 1e-3), "vertical beam volume");
  Geo bd; bd.beam({0, 0, 0}, {3, 2, -4}, 0.3f, 0.2f, C); valid("beam diagonal", bd); CHECK(approx(Geo::volume(bd.m), 0.06 * std::sqrt(29.f), 1e-3), "diagonal beam volume");
}

static void testRevolved() {
  const float r = 0.5f, L = 2;
  Geo t; t.tube({0, 0, 0}, {0, L, 0}, r, C, Metal, 16); valid("tube", t);
  CHECK(approx(Geo::volume(t.m), 16 * 0.5 * r * r * std::sin(2 * PI / 16) * L, 2e-3), "tube volume %f", Geo::volume(t.m));
  { float u0, u1, v0, v1; uvRange(t.m, u0, u1, v0, v1); CHECK(approx(u1, 3, 1e-4) && u0 == 0, "tube circumference 3.14 m snaps to 3 tiles: %f", u1); CHECK(v1 >= 2 - 1e-4, "tube v along axis"); }
  bool seam = false; for (auto& a : t.m.v) for (auto& b : t.m.v) if (&a != &b && length(a.p - b.p) < 1e-6f && std::fabs(a.u - b.u - 3) < 1e-4f && std::fabs(a.v - b.v) < 1e-4f) seam = true;
  CHECK(seam, "tube has a duplicated seam with u 0 / 3");
  Geo tx; tx.tube({1, 1, 1}, {4, 5, 1}, 0.3f, C, Metal, 6); valid("tube diagonal", tx);
  Geo c; c.cone({0, 0, 0}, {0, 3, 0}, 1, 0, C, Stucco, 12); valid("cone to apex", c);
  CHECK(approx(Geo::volume(c.m), 12 * 0.5 * std::sin(2 * PI / 12) * 3 / 3, 2e-3), "cone volume %f", Geo::volume(c.m));
  Geo c2; c2.cone({0, 0, 0}, {0, 3, 0}, 1, 0.4f, C, Stucco, 10); valid("frustum", c2);
  Geo c3; c3.cone({0, 0, 0}, {0, 3, 0}, 0, 1, C, Stucco, 10); valid("inverted cone", c3); CHECK(Geo::volume(c3.m) > 0, "inverted cone volume positive");
  Geo s; s.sphere({0, 0, 0}, {1, 1, 1}, C, Stucco, 24, 16); valid("sphere", s);
  CHECK(approx(Geo::volume(s.m), 4.0 / 3 * PI, 0.03), "sphere volume %f", Geo::volume(s.m));
  Geo e; e.sphere({3, 1, -2}, {2, 1, 0.5f}, C, Stucco, 24, 16); valid("ellipsoid", e);
  Vec3 lo, hi; Geo::bounds(e.m, lo, hi); CHECK(approx(hi.x - lo.x, 4, 1e-3) && approx(hi.y - lo.y, 2, 1e-3) && approx(hi.z - lo.z, 1, 1e-3), "ellipsoid extents");
  Geo sm; sm.sphere({0, 0, 0}, {1, 1, 1}, C, Stucco, 12, 8); CHECK(sm.m.v.size() <= 13 * 9 + 12 * 2, "sphere vertex count %zu", sm.m.v.size());
  Geo d; d.dome({0, 0, 0}, {2, 1, 2}, C, Stucco, 24, 8, true); valid("dome", d);
  CHECK(approx(Geo::volume(d.m), 2.0 / 3 * PI * 4, 0.03), "dome volume %f", Geo::volume(d.m));
  Geo to; to.torus({0, 0, 0}, {1, 0, 0}, 1.0f, 0.25f, C, Tyre, 32, 16); valid("torus", to);
  CHECK(approx(Geo::volume(to.m), 2 * PI * PI * 1.0 * 0.25 * 0.25, 0.05), "torus volume %f", Geo::volume(to.m));
  Geo di; di.disc({0, 1, 0}, 2, {0, 1, 0}, C, Concrete, 24); valid("disc", di); CHECK(di.m.v[0].n.y > 0.99f, "disc faces normal");
  CHECK(approx(Geo::area(di.m), 12 * 4 * std::sin(2 * PI / 24), 1e-3), "disc area");
  Geo l; l.lathe({0, 0, 0}, {0, 1, 0}, {{0, 0}, {1, 0}, {1, 1}, {0.5f, 2}, {0, 2}}, C, Metal, 8); valid("lathe", l);
}

static void testRounded() {
  Vec3 sz{2, 1, 3}; float r = 0.25f;
  Geo g; g.roundedBox({1, 2, 3}, sz, r, C, Paint, 0, 2); valid("rounded", g);
  double a = sz.x - 2 * r, b = sz.y - 2 * r, c = sz.z - 2 * r;
  double vol = a * b * c + 2 * r * (a * b + b * c + a * c) + PI * r * r * (a + b + c) + 4.0 / 3 * PI * r * r * r;
  Geo g0; g0.roundedBox({0, 0, 0}, sz, r, C, Paint, 0, 4); valid("rounded seg4", g0); CHECK(approx(Geo::volume(g0.m), vol, 0.012), "rounded volume %f vs %f", Geo::volume(g0.m), vol);
  CHECK(g.m.v.size() == 216 && g.triangles() == 300, "rounded seg2 counts %zu %zu", g.m.v.size(), g.triangles());
  Vec3 lo, hi; Geo::bounds(g.m, lo, hi); CHECK(approx(hi.x - lo.x, 2, 1e-4) && approx(hi.y - lo.y, 1, 1e-4) && approx(hi.z - lo.z, 3, 1e-4), "rounded extents");
  Geo pill; pill.roundedBox({0, 0, 0}, {1, 1, 4}, 5, C); valid("pill", pill);
  Geo sq; sq.roundedBox({0, 0, 0}, {1, 1, 1}, 0, C); CHECK(sq.m.v.size() == 24, "radius 0 falls back to plain box"); valid("rounded r0", sq);
  Geo rot; rot.roundedBox({0, 0, 0}, sz, r, C, Paint, 1.1f, 2, 0.3f, -0.2f); valid("rounded rotated", rot);
  Geo one; one.roundedBox({0, 0, 0}, sz, r, C, Paint, 0, 1); valid("rounded seg1", one);
}

static std::vector<Vec3> ring(std::initializer_list<std::pair<float, float>> l, float y = 0) { std::vector<Vec3> r; for (auto& p : l) r.push_back({p.first, y, p.second}); return r; }

static void testPolygons() {
  auto check = [&](const char* name, std::vector<Vec3> r, std::vector<std::vector<Vec3>> holes, double expectArea) {
    std::vector<Vec3> all = r; for (auto& h : holes) all.insert(all.end(), h.begin(), h.end());
    std::vector<uint32_t> t = Geo::triangulate(r, holes); bool up; double s = triAreaUp(all, t, up);
    CHECK(up, "%s: every triangle CCW from above", name); CHECK(approx(s, expectArea, 1e-5, 1e-6), "%s: area %f vs %f", name, s, expectArea);
    Geo g; g.polygon(r, holes, C); valid(name, g); CHECK(approx(Geo::area(g.m), expectArea, 1e-4, 1e-5), "%s: mesh area %f vs %f", name, Geo::area(g.m), expectArea);
    for (auto& q : g.m.v) if (q.n.y < 0.99f) { CHECK(false, "%s: normal not up", name); break; }
  };
  auto Lsh = ring({{0, 0}, {4, 0}, {4, 1}, {1, 1}, {1, 4}, {0, 4}});
  check("L shape", Lsh, {}, 7);
  auto cw = Lsh; std::reverse(cw.begin(), cw.end()); check("L shape CW", cw, {}, 7);
  auto dup = Lsh; dup.push_back(dup.front()); dup.insert(dup.begin() + 2, dup[2]); check("L shape repeated closing + duplicate vertex", dup, {}, 7);
  auto col = ring({{0, 0}, {2, 0}, {4, 0}, {4, 2}, {4, 4}, {2, 4}, {0, 4}, {0, 2}}); check("square with collinear points", col, {}, 16);
  std::vector<Vec3> comb; { comb.push_back({0, 0, 0}); for (int i = 0; i < 8; i++) { float x = i * 2.f; comb.push_back({x, 0, -5}); comb.push_back({x + 1, 0, -5}); comb.push_back({x + 1, 0, 0}); comb.push_back({x + 2, 0, 0}); } comb.back() = {16, 0, 1}; comb.push_back({0, 0, 1}); }
  check("comb", comb, {}, std::fabs(shoelace(comb)));
  std::vector<Vec3> spiral; { for (int i = 0; i < 60; i++) { float a = i * 0.25f, rr = 2 + a * 0.5f; spiral.push_back({rr * std::cos(a), 0, rr * std::sin(a)}); }
    for (int i = 59; i >= 0; i--) { float a = i * 0.25f, rr = 2.6f + a * 0.5f; spiral.push_back({rr * std::cos(a), 0, rr * std::sin(a)}); } }
  check("spiral", spiral, {}, std::fabs(shoelace(spiral)));
  for (int k = 0; k < 300; k++) {
    int n = 4 + int(rnd() * 80); std::vector<Vec3> r;
    for (int i = 0; i < n; i++) { float a = 2 * PI * i / n, rr = 1 + 9 * rnd() * (k % 3 == 0 ? 1.f : 0.3f); r.push_back({rr * std::cos(a), 0.3f * rnd(), rr * std::sin(a)}); }
    std::vector<uint32_t> t = Geo::triangulate(r); bool up; double s = triAreaUp(r, t, up);
    CHECK(up && approx(s, std::fabs(shoelace(r)), 1e-4, 1e-5), "random star %d n=%d area %f vs %f up=%d", k, n, s, shoelace(r), int(up));
  }
  auto sq = ring({{0, 0}, {10, 0}, {10, 10}, {0, 10}});
  check("square + square hole", sq, {ring({{3, 3}, {3, 6}, {6, 6}, {6, 3}})}, 91);
  check("square + hole CCW given", sq, {ring({{3, 3}, {6, 3}, {6, 6}, {3, 6}})}, 91);
  check("square + 3 holes", sq, {ring({{1, 1}, {1, 3}, {3, 3}, {3, 1}}), ring({{5, 1}, {5, 3}, {8, 3}, {8, 1}}), ring({{2, 5}, {2, 9}, {8, 9}, {8, 5}})}, 100 - 4 - 6 - 24);
  auto conc = ring({{0, 0}, {10, 0}, {10, 10}, {6, 10}, {6, 4}, {4, 4}, {4, 10}, {0, 10}});
  check("U shape with hole in left arm", conc, {ring({{1, 6}, {1, 8}, {3, 8}, {3, 6}})}, 100 - 12 - 4);
  { std::vector<Vec3> r; for (int i = 0; i < 3000; i++) { float a = 2 * PI * i / 3000, rr = 100 + 8 * std::sin(a * 40); r.push_back({rr * std::cos(a), 0, rr * std::sin(a)}); }
    auto t0 = std::chrono::steady_clock::now(); auto t = Geo::triangulate(r); double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    bool up; double s = triAreaUp(r, t, up); CHECK(up && approx(s, std::fabs(shoelace(r)), 1e-4), "3000 vertex wavy ring"); std::printf("  triangulate 3000-vertex concave ring: %.1f ms\n", ms); }
  CHECK(Geo::triangulate(ring({{0, 0}, {1, 0}})).empty(), "two points give nothing");
  CHECK(Geo::triangulate(ring({{0, 0}, {1, 0}, {2, 0}, {3, 0}})).empty(), "collinear ring gives nothing");
  Geo ground; ground.polygon(ring({{0, 0}, {5, 0}, {5, 5}}, -1.5f), C, Water); valid("polygon water", ground);
  float u0, u1, v0, v1; uvRange(ground.m, u0, u1, v0, v1); CHECK(approx(u1 - u0, 5, 1e-5) && approx(v1 - v0, 5, 1e-5), "polygon planar uv 1/m");
  Geo sl; sl.polygon({{0, 0, 0}, {10, 2, 0}, {10, 2, 10}, {0, 0, 10}}, C); valid("sloped polygon", sl);
}

static void testExtrude() {
  auto L = ring({{0, 0}, {6, 0}, {6, 2}, {2, 2}, {2, 6}, {0, 6}});
  Geo g; g.prism(L, {}, 0, 5, C, Stucco, true, true); valid("prism", g); CHECK(approx(Geo::volume(g.m), 20 * 5, 1e-4), "L prism volume %f", Geo::volume(g.m));
  auto cw = L; std::reverse(cw.begin(), cw.end()); Geo gc; gc.prism(cw, {}, 0, 5, C, Stucco, true, true); valid("prism cw", gc); CHECK(approx(Geo::volume(gc.m), 100, 1e-4), "CW ring still outward");
  Geo e; e.extrude(L, 0, 5, C); valid("extrude", e); CHECK(approx(Geo::volume(e.m), 100, 1e-4), "extrude (open floor on y=0) volume %f", Geo::volume(e.m));
  auto sq = ring({{0, 0}, {10, 0}, {10, 10}, {0, 10}}), hole = ring({{3, 3}, {3, 6}, {6, 6}, {6, 3}});
  Geo h; h.prism(sq, {hole}, 0, 4, C, Stucco, true, true); valid("prism hole", h); CHECK(approx(Geo::volume(h.m), 91 * 4, 1e-4), "courtyard prism volume %f", Geo::volume(h.m));
  Geo up; up.extrude(sq, 3, 2, C); valid("extrude raised", up); Vec3 lo, hi; Geo::bounds(up.m, lo, hi); CHECK(approx(lo.y, 3, 1e-6) && approx(hi.y, 5, 1e-6), "baseY/height");
  Geo neg; neg.extrude(sq, 5, -2, C); Geo::bounds(neg.m, lo, hi); CHECK(approx(lo.y, 3, 1e-6) && approx(hi.y, 5, 1e-6), "negative height flips");
  Geo w; w.walls(ring({{0, 0}, {5, 0}, {5, 5}}), 0, 3, C, Stucco, false); valid("open walls", w); CHECK(w.m.v.size() == 8, "open polyline wall");
  { float u0, u1, v0, v1; Geo f; f.extrude(sq, 0, 3, C); uvRange(f.m, u0, u1, v0, v1); CHECK(u1 >= 40 - 1e-4, "perimeter u runs continuously: %f", u1); }
}

static void testArches() {
  for (ArchShape sh : {ArchShape::Round, ArchShape::Segmental, ArchShape::Pointed}) {
    auto cv = Geo::archCurve(1.f, -1, sh, 12);
    CHECK(approx(cv.front().x, -1, 1e-5) && approx(cv.back().x, 1, 1e-5) && approx(cv.front().y, 0, 1e-5, 1e-5) && approx(cv.back().y, 0, 1e-5, 1e-5), "curve ends on the spring line (shape %d)", int(sh));
    float mx = 0; for (auto p : cv) mx = std::max(mx, p.y);
    float want = sh == ArchShape::Round ? 1 : sh == ArchShape::Segmental ? 0.35f : 1.35f; CHECK(approx(mx, want, 1e-3), "crown height shape %d: %f vs %f", int(sh), mx, want);
    for (size_t i = 0; i < cv.size(); i++) CHECK(approx(cv[i].x, -cv[cv.size() - 1 - i].x, 1e-4, 1e-5) && approx(cv[i].y, cv[cv.size() - 1 - i].y, 1e-4, 1e-5), "curve symmetric shape %d", int(sh));
    Geo g; float tw = 4, wh = 5, ow = 2, sp = 2.5f, dp = 0.6f;
    g.archway({3, 0, -2}, tw, wh, ow, sp, dp, C, Stucco, 0, sh, 12); valid("archway", g);
    double under = ow * sp; for (size_t i = 0; i + 1 < cv.size(); i++) under += (cv[i + 1].x - cv[i].x) * (cv[i].y + cv[i + 1].y) * 0.5;
    Geo g0; g0.archway({0, 0, 0}, tw, wh, ow, sp, dp, C, Stucco, 0, sh, 12);
    double expect = (tw * wh - under) * dp; CHECK(approx(Geo::volume(g0.m), expect, 2e-3), "archway volume shape %d: %f vs %f", int(sh), Geo::volume(g0.m), expect);
    Geo g1; g1.archway({0, 0, 0}, tw, wh, ow, sp, dp, C, Stucco, 0.9f, sh, 12); CHECK(approx(Geo::volume(g1.m), expect, 2e-3), "yawed archway keeps volume (shape %d)", int(sh));
  }
  Geo g; g.archway({0, 0, 0}, 4, 5, 2, 2.5f, 0.6f, C, Stucco, 0, ArchShape::Round, 8);
  bool down = false; for (auto& q : g.m.v) if (std::fabs(q.p.x) < 0.01f && std::fabs(q.p.y - 3.5f) < 0.01f && q.n.y < -0.95f) down = true; CHECK(down, "crown soffit faces down");
  Geo big; big.archway({0, 0, 0}, 2, 3, 2, 2.9f, 0.5f, C, Stucco, 0, ArchShape::Round, 8); valid("archway no piers, clamped rise", big);
  Geo ar; ar.arcade({0, 0, 0}, {20, 0, 0}, 5, 0.8f, 4.5f, 2.2f, 0.5f, C, Stucco, ArchShape::Pointed, 8); valid("arcade", ar);
  Vec3 lo, hi; Geo::bounds(ar.m, lo, hi); CHECK(approx(hi.x - lo.x, 20, 1e-4) && approx(hi.y, 4.5, 1e-4) && approx(hi.z - lo.z, 0.5, 1e-4), "arcade extents");
  { float pitch = 4, hw = (pitch - 0.8f) * 0.5f; auto cv = Geo::archCurve(hw, -1, ArchShape::Pointed, 8); double under = 2 * hw * 2.2f; for (size_t i = 0; i + 1 < cv.size(); i++) under += (cv[i + 1].x - cv[i].x) * (cv[i].y + cv[i + 1].y) * 0.5;
    double expect = (20 * 4.5 - 5 * under) * 0.5; CHECK(approx(Geo::volume(ar.m), expect, 3e-3), "arcade volume %f vs %f", Geo::volume(ar.m), expect); }
  Geo ar2; ar2.arcade({0, 1, 0}, {0, 1, -10}, 4, 0.5f, 3, 2, 0.4f, C); valid("arcade along -z", ar2);
  { bool east = false; for (auto& q : ar2.m.v) if (q.n.x > 0.99f && q.p.x > 0.15f) east = true; CHECK(east, "arcade front faces the right of a->b"); }
}

static void testSweep() {
  Geo r; r.ribbon({{0, 0, 0}, {0, 0, -10}}, 3, C); valid("ribbon", r); CHECK(approx(Geo::area(r.m), 30, 1e-4), "straight ribbon area");
  for (auto& q : r.m.v) CHECK(q.n.y > 0.99f, "ribbon faces up");
  Geo l; l.ribbon({{0, 0, 0}, {0, 0, -10}, {10, 0, -10}}, 2, C); valid("ribbon turn", l); CHECK(approx(Geo::area(l.m), 2 * 20, 1e-3), "mitred corner area %f", Geo::area(l.m));
  Geo loop; loop.ribbon({{0, 0, 0}, {10, 0, 0}, {10, 0, 10}, {0, 0, 10}}, 2, C, Asphalt, 0, true); valid("closed ribbon", loop); CHECK(approx(Geo::area(loop.m), 2 * 40, 1e-3), "closed ribbon area %f", Geo::area(loop.m));
  { float u0, u1, v0, v1; uvRange(loop.m, u0, u1, v0, v1); CHECK(approx(v1, 40, 1e-4), "closed ribbon v snaps to integer tiles: %f", v1); CHECK(approx(u1 - u0, 2, 1e-4), "ribbon u across"); }
  Geo up; up.ribbon({{0, 0, 0}, {0, 0, -10}}, 1, C, Asphalt, 0.5f); Vec3 lo, hi; Geo::bounds(up.m, lo, hi); CHECK(approx(lo.y, 0.5, 1e-6), "yOffset");
  Geo sq; std::vector<GeoPt> prof = {{-0.2f, -0.1f}, {0.2f, -0.1f}, {0.2f, 0.1f}, {-0.2f, 0.1f}};
  sq.sweep({{0, 0, 0}, {0, 0, -5}, {0, 3, -8}}, prof, C, Metal, false, true, true); valid("closed sweep", sq);
  CHECK(Geo::volume(sq.m) > 0.8 * 0.08 * 7.0 && Geo::volume(sq.m) < 1.2 * 0.08 * 8.2, "swept bar volume %f", Geo::volume(sq.m));
  Geo cw; std::vector<GeoPt> pcw = prof; std::reverse(pcw.begin(), pcw.end()); cw.sweep({{0, 0, 0}, {0, 0, -5}}, pcw, C, Metal, false, true, true); valid("CW profile auto-corrected", cw); CHECK(approx(Geo::volume(cw.m), 0.08 * 5, 1e-3), "bar volume %f", Geo::volume(cw.m));
  Geo p; p.pipe({{0, 0, 0}, {0, 0, -4}, {3, 0, -4}, {3, 2, -4}}, 0.1f, C, Metal, 12); valid("pipe", p); CHECK(Geo::volume(p.m) > 0.9 * PI * 0.01 * 9 * 0.95 && Geo::volume(p.m) < 1.2 * PI * 0.01 * 9, "pipe volume %f", Geo::volume(p.m));
  Geo v; v.pipe({{0, 0, 0}, {0, 3, 0}}, 0.1f, C); valid("vertical pipe", v);
  Geo ring2; ring2.pipe({{3, 0, 0}, {0, 0, 3}, {-3, 0, 0}, {0, 0, -3}}, 0.05f, C, Metal, 8, true); valid("closed pipe loop", ring2);
  Geo none; none.ribbon({{0, 0, 0}}, 1, C); CHECK(none.empty(), "single point path gives nothing");
  Geo dup; dup.ribbon({{0, 0, 0}, {0, 0, 0}, {0, 0, -5}}, 1, C); valid("duplicate path points", dup); CHECK(approx(Geo::area(dup.m), 5, 1e-4), "duplicate path points removed");
}

static void testTransforms() {
  Geo g; Geo::Mark m0 = g.mark(); g.box({2, 0, 0}, {1, 1, 1}, C); g.mirrorCopyX(m0); valid("mirror copy", g);
  Vec3 lo, hi; Geo::bounds(g.m, lo, hi); CHECK(approx(lo.x, -2.5, 1e-6) && approx(hi.x, 2.5, 1e-6), "mirror bounds"); CHECK(approx(Geo::volume(g.m), 2, 1e-4), "mirror volume positive");
  Geo n; Geo::Mark m1 = n.mark(); n.box({1, 0, 0}, {1, 2, 3}, C); n.transform(m1, {0, 0, 0}, 0, 0, 0, {-1, 1, 2}); valid("negative scale", n); CHECK(approx(Geo::volume(n.m), 12, 1e-4), "negative scale keeps winding outward: %f", Geo::volume(n.m));
  Geo s; s.sphere({0, 0, 0}, {1, 1, 1}, C); Geo::Mark m2{0, 0}; s.transform(m2, {0, 0, 0}, 0, 0, 0, {2, 1, 1}); valid("scaled sphere normals", s);
  Geo a; a.box({0, 0, 0}, {1, 1, 1}, C); Geo b; b.append(a.m, {5, 0, 0}, 0, {2, 2, 2}, {0.5f, 1, 1}); b.append(a.m, {0, 0, 5}, 1.f); valid("append", b); CHECK(approx(Geo::volume(b.m), 8 + 1, 1e-4), "append volume");
  CHECK(approx(b.m.v[0].c.x, 0.25, 1e-6), "append tint multiplies colour");
  Scene sc; Instance keep; sc.objects.push_back(keep); Geo f; f.box({0, 0, 0}, {1, 1, 1}, C); f.reserve(100, 100);
  uint32_t id0 = f.finish(sc); CHECK(id0 == 0 && sc.meshes.size() == 1 && f.empty() && f.m.v.empty() && sc.objects.size() == 1, "finish moves mesh, clears builder, adds no instance");
  CHECK(sc.meshes[0].v.size() == 24 && sc.meshes[0].v.capacity() <= 24 + 24 / 8, "finish trims capacity");
  f.box({0, 0, 0}, {1, 1, 1}, C); uint32_t id1 = f.finish(sc); CHECK(id1 == 1 && sc.meshes.size() == 2, "builder reusable after finish");
  Mesh bad = sc.meshes[0]; std::swap(bad.i[1], bad.i[2]); CHECK(!Geo::validate(bad).empty(), "validate detects an inverted triangle");
  Mesh bad2 = sc.meshes[0]; bad2.i[0] = 9999; CHECK(!Geo::validate(bad2).empty(), "validate detects a bad index");
  Mesh bad3 = sc.meshes[0]; bad3.v[3].n = {0, 0, 0}; CHECK(!Geo::validate(bad3).empty(), "validate detects a bad normal");
}

static void testExamples() {
  struct E { const char* name; uint32_t (*fn)(Scene&); size_t maxTris; };
  const E list[] = {{"lampPost", geoexamples::lampPost, 800}, {"palm", geoexamples::palm, 1500}, {"minaret", geoexamples::minaret, 1500}, {"courtyardHouse", geoexamples::courtyardHouse, 3000}, {"car", geoexamples::car, 4000}, {"roadSegment", geoexamples::roadSegment, 2000}};
  const char* dir = std::getenv("GEO_OBJ_DIR");
  for (const E& e : list) {
    Scene sc; uint32_t id = e.fn(sc); const Mesh& m = sc.meshes[id];
    std::string v = Geo::validate(m);
    CHECK(v.empty(), "example %s: %s", e.name, v.c_str()); CHECK(m.i.size() / 3 > 10 && m.i.size() / 3 <= e.maxTris, "example %s triangle count %zu", e.name, m.i.size() / 3);
    std::printf("  example %-15s %6zu verts %6zu tris %6.1f KB\n", e.name, m.v.size(), m.i.size() / 3, (m.v.size() * sizeof(Vertex) + m.i.size() * 4) / 1024.0);
    if (dir) { std::ofstream f(std::string(dir) + "/" + e.name + ".obj"); for (auto& q : m.v) f << "v " << q.p.x << " " << q.p.y << " " << q.p.z << "\nvn " << q.n.x << " " << q.n.y << " " << q.n.z << "\n";
      for (size_t k = 0; k + 2 < m.i.size(); k += 3) f << "f " << m.i[k] + 1 << "//" << m.i[k] + 1 << " " << m.i[k + 1] + 1 << "//" << m.i[k + 1] + 1 << " " << m.i[k + 2] + 1 << "//" << m.i[k + 2] + 1 << "\n"; }
  }
  Scene sc; uint32_t car = geoexamples::car(sc); Vec3 lo, hi; Geo::bounds(sc.meshes[car], lo, hi);
  CHECK(approx(hi.x - lo.x, 2.18, 0.02) && approx(hi.z - lo.z, 4.46, 0.02) && lo.y > -0.01f, "car footprint %f x %f", hi.x - lo.x, hi.z - lo.z);
  CHECK(approx(hi.x + lo.x, 0, 1e-3, 1e-3), "car symmetric in x");
}

static void testPerf() {
  auto t0 = std::chrono::steady_clock::now(); Geo g; g.reserve(24 * 20000 + 216 * 5000, 12 * 20000 + 300 * 5000);
  for (int i = 0; i < 20000; i++) g.box({float(i % 200), 0, float(i / 200)}, {0.8f, 3, 0.8f}, C, Stucco, i * 0.1f);
  for (int i = 0; i < 5000; i++) g.roundedBox({float(i % 100), 4, float(i / 100)}, {0.8f, 0.5f, 1.8f}, 0.15f, C);
  double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  std::printf("  perf: 20000 boxes + 5000 rounded boxes %.0f ms, %zu verts %zu tris %.1f MB\n", ms, g.m.v.size(), g.triangles(), (g.m.v.size() * 48 + g.m.i.size() * 4) / 1048576.0);
  CHECK(ms < 4000, "build time %f ms", ms); valid("perf mesh", g);
}

int main() {
  testBoxQuadTri(); testRevolved(); testRounded(); testPolygons(); testExtrude(); testArches(); testSweep(); testTransforms(); testExamples(); testPerf();
  std::printf("geometry: %d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
