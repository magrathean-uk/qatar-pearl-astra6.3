// Pickup fit checks (src/VehiclesPickup.inl, style 6): footprint, nose and bonnet, open bed with a liner, cab back and
// glass, steering-lock clearance in the wheel houses, wipers resting on the screen, trim inside the body, triangle
// budgets, a light far LOD and the other styles untouched. Portable C++20, no renderer.
// PICKUP_VIEW_DIR=<dir> also writes CPU raster stills (PPM). "pickup-test fp" prints the per-style fingerprints.
#include "../src/Vehicles.hpp"
#include "../src/Motion.hpp"
#include "../src/Geo.hpp"
#include "../src/VehiclesView.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
using namespace pearl;
using namespace pearl::vehicles;

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static size_t tris(const Mesh& m) { return m.i.size() / 3; }

// Fingerprint: triangle counts and a quantised position hash of every mesh of a style.
static uint64_t fingerprint(const CarParts& c) {
  uint64_t h = 1469598103934665603ull;
  for (const Mesh* m : {&c.paint, &c.trim, &c.brake, &c.parked, &c.lod, &c.wheel}) {
    h = (h ^ m->i.size()) * 1099511628211ull;
    for (const Vertex& v : m->v) for (float f : {v.p.x, v.p.y, v.p.z, v.u}) h = (h ^ uint64_t(int64_t(std::lround(f * 1e4f)))) * 1099511628211ull;
  }
  return h;
}
// Baseline before this pass (commit 6cbaef2), every style but the pickup. Style 7 is the executive saloon body from
// src/VehiclesExecutive.inl (tests/ExecutiveTest.cpp checks it); its value was re-baselined there, the others are unchanged.
static const uint64_t kFp[8] = {0x36b5b7c6fe04826dull, 0x697dc09909cb4991ull, 0x10d48d9dd3a644bfull, 0xe3e2f775bb29c085ull, 0xa3e73ae9174d4526ull, 0x31b2ff38b38912cdull, 0, 0x40b46ce8408eaf93ull};

// First hit of a ray against a mesh (Moller-Trumbore); returns t or 1e9. Optional material filter.
static float ray(const Mesh& m, Vec3 o, Vec3 d, int mat = -1, int* hitMat = nullptr) {
  float best = 1e9f;
  for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
    const Vertex &A = m.v[m.i[k]], &B = m.v[m.i[k + 1]], &C = m.v[m.i[k + 2]];
    if (mat >= 0 && int(A.mat) != mat) continue;
    Vec3 e1 = B.p - A.p, e2 = C.p - A.p, p = cross(d, e2); float det = dot(e1, p); if (std::fabs(det) < 1e-12f) continue;
    float inv = 1 / det; Vec3 s = o - A.p; float u = dot(s, p) * inv; if (u < 0 || u > 1) continue;
    Vec3 q = cross(s, e1); float v = dot(d, q) * inv; if (v < 0 || u + v > 1) continue;
    float t = dot(e2, q) * inv; if (t > 1e-5f && t < best) { best = t; if (hitMat) *hitMat = int(A.mat); }
  }
  return best;
}

int main(int argc, char** argv) {
  if (argc > 1 && !std::strcmp(argv[1], "fp")) { for (uint32_t s = 0; s < 8; s++) std::printf("FP%u 0x%016llxull\n", s, (unsigned long long)fingerprint(buildCar(s))); return 0; }
  const Spec& S = spec(6);
  const CarParts car = buildCar(6);
  const float zF = -S.L * 0.5f, zR = S.L * 0.5f;
  CHECK(std::fabs(S.L - 5.2f) < 1e-4f && std::fabs(S.W - 2.0f) < 1e-4f && std::fabs(S.H - 1.85f) < 1e-4f && std::fabs(S.wheelbase - 3.2f) < 1e-4f && std::fabs(S.wr - 0.375f) < 1e-4f, "pickup spec unchanged");
  for (uint32_t s = 0; s < 8; s++) if (s != 6) CHECK(fingerprint(buildCar(s)) == kFp[s], "style %u (%s) untouched", s, spec(s).name);

  // footprint
  float x0 = 9, x1 = -9, y1 = -9, z0 = 9, z1 = -9, xb = 0;
  for (const Vertex& v : car.paint.v) { x1 = std::max(x1, std::fabs(v.p.x)); y1 = std::max(y1, v.p.y); z0 = std::min(z0, v.p.z); z1 = std::max(z1, v.p.z); if (v.p.y < 1.0f && std::fabs(v.p.z) < 1.0f) xb = std::max(xb, std::fabs(v.p.x)); }
  (void)x0;
  std::printf("  pickup: length %.3f, body width %.3f, over mirrors %.3f, height %.3f\n", z1 - z0, 2 * xb, 2 * x1, y1);
  CHECK(std::fabs(z1 - z0 - S.L) < 0.08f && std::fabs(2 * xb - S.W) < 0.03f && std::fabs(y1 - S.H) < 0.04f && 2 * x1 < S.W + 0.4f, "footprint");

  // nose: tall upright fascia, bonnet climbing to the cowl
  float noseTop = 0, cowlTop = 0, grilleLo = 9, grilleHi = 0, lampHi = 0;
  for (const Vertex& v : car.paint.v) { if (v.p.z < zF + 0.06f && std::fabs(v.p.x) < 0.5f) noseTop = std::max(noseTop, v.p.y); if (std::fabs(v.p.z - (zF + 1.2f)) < 0.05f && std::fabs(v.p.x) < 0.3f) cowlTop = std::max(cowlTop, v.p.y); }
  for (const Vertex& v : car.trim.v) if (v.p.z < zF && v.mat == Metal && std::fabs(v.c.x - 0.20f) < 1e-3f) { grilleLo = std::min(grilleLo, v.p.y); grilleHi = std::max(grilleHi, v.p.y); }
  for (const Vertex& v : car.trim.v) if (v.p.z < zF && v.mat == Lamp && v.c.x > 0.9f && v.c.z > 0.9f) lampHi = std::max(lampHi, v.p.y);
  std::printf("  nose: bonnet edge %.3f m, at cowl %.3f m, grille %.3f-%.3f m (%.2f tall), DRL top %.3f\n", noseTop, cowlTop, grilleLo, grilleHi, grilleHi - grilleLo, lampHi);
  CHECK(noseTop > 1.04f && cowlTop > noseTop + 0.08f, "tall bonnet rising to the cowl (%.3f, %.3f)", noseTop, cowlTop);
  CHECK(grilleHi - grilleLo > 0.36f && grilleHi > 1.0f, "upright full-height grille (%.3f)", grilleHi - grilleLo);

  // open bed: floor and depth along the centre line, wheel tubs, cab back glass and bed front wall
  Mesh all = car.paint; { Geo g; g.m = all; g.append(car.trim); all = g.m; }
  float floorY[3], railY = 0;
  { int k = 0; for (float z : {0.75f, 1.25f, 2.3f}) floorY[k++] = 2.5f - ray(all, {0.11f, 2.5f, z}, {0, -1, 0}); }
  for (const Vertex& v : car.paint.v) if (std::fabs(v.p.z - 1.6f) < 0.1f && std::fabs(v.p.x) > 0.8f && std::fabs(v.p.x) < 0.95f) railY = std::max(railY, v.p.y);
  float tubY = 2.5f - ray(all, {0.70f, 2.5f, 1.6f}, {0, -1, 0});
  int gm = -1; float cabBack = 2.0f - ray(all, {0, 1.45f, 2.0f}, {0, 0, -1}, -1, &gm);
  float bedWall = 2.0f - ray(all, {0, 1.0f, 2.0f}, {0, 0, -1});
  std::printf("  bed: floor %.3f/%.3f/%.3f m, rail %.3f m, depth %.3f m, tub top %.3f m, backlight at z %.3f (mat %d), bed front wall z %.3f\n", floorY[0], floorY[1], floorY[2], railY, railY - floorY[0], tubY, cabBack, gm, bedWall);
  for (float f : floorY) CHECK(f > 0.78f && f < 0.84f, "open bed with a ribbed liner floor (%.3f)", f);
  CHECK(railY - floorY[0] > 0.33f, "bed depth %.3f", railY - floorY[0]);
  CHECK(tubY > 0.88f && tubY < 1.02f, "wheel tub in the bed (%.3f)", tubY);
  CHECK(gm == Glass && cabBack > 0.44f && cabBack < 0.484f, "cab back carries the backlight (%.3f)", cabBack);
  CHECK(bedWall > cabBack + 0.03f && bedWall < cabBack + 0.10f, "bed front wall just behind the cab (%.3f)", bedWall);

  // glass: windscreen, two door panes a side, backlight
  float side[2] = {0, 0};
  for (size_t k = 0; k + 2 < car.trim.i.size(); k += 3) {
    const Vertex &a = car.trim.v[car.trim.i[k]], &b = car.trim.v[car.trim.i[k + 1]], &c = car.trim.v[car.trim.i[k + 2]];
    if (a.mat != Glass || a.u < 1040.f) continue;
    Vec3 n = cross(b.p - a.p, c.p - a.p); if (std::fabs(n.x) > 0.6f * length(n)) side[a.p.x > 0] += 0.5f * length(n);
  }
  std::printf("  glass: side panes %.2f / %.2f m2\n", side[0], side[1]);
  CHECK(side[0] > 0.40f && side[1] > 0.40f, "crew-cab side glass both sides");

  // steering lock: no body or trim point inside either front tyre, swept to 0.5 rad each way, nor inside the rear tyres
  float worstLock = 9; int inside = 0;
  for (int w = 0; w < 4; w++) {
    Vec3 wc = wheelCentre(S, w);
    for (float st = -0.5f; st <= 0.501f; st += 0.0625f) {
      if (w >= 2 && st != -0.5f) break;
      float a = w >= 2 ? 0.f : st, ca = std::cos(a), sa = std::sin(a);
      for (const Mesh* m : {&car.paint, &car.trim}) for (size_t k = 0; k + 2 < m->i.size(); k += 3) {
        Vec3 P3[4] = {m->v[m->i[k]].p, m->v[m->i[k + 1]].p, m->v[m->i[k + 2]].p, (m->v[m->i[k]].p + m->v[m->i[k + 1]].p + m->v[m->i[k + 2]].p) / 3.f};
        for (Vec3 p : P3) {
          Vec3 d = p - wc; float ax = d.x * ca - d.z * sa, az = d.x * sa + d.z * ca;   // tyre frame
          float rr = std::hypot(d.y, az);
          if (std::fabs(ax) < S.tyreW * 0.5f + 0.005f) { worstLock = std::min(worstLock, rr - S.wr); if (rr < S.wr + 0.005f) { if (inside++ % 40 == 0 && std::getenv("PICKUP_DEBUG")) std::printf("    inside: wheel %d steer %.2f p (%.3f %.3f %.3f) mat %u col %.3f\n", w, st, p.x, p.y, p.z, m->v[m->i[k]].mat, m->v[m->i[k]].c.x); } }
        }
      }
    }
  }
  std::printf("  wheel houses: closest point to a tyre over full lock %.3f m, %d points inside\n", worstLock, inside);
  CHECK(inside == 0, "tyres clear the body at full lock (%d points within 5 mm, closest %.3f)", inside, worstLock);

  // wipers rest on the glass
  float wLo = 9, wHi = -9; int wn = 0;
  for (const Vertex& v : car.trim.v) if (v.mat == Tyre && std::fabs(v.c.x - 0.026f) < 1e-4f && std::fabs(v.c.z - 0.029f) < 1e-4f && v.p.z > zF + 1.2f) {
    float t = ray(car.trim, {v.p.x, v.p.y + 0.3f, v.p.z}, {0, -1, 0}, Glass); if (t > 1e8f) continue;
    float gap = t - 0.3f; if (gap < wLo && std::getenv("PICKUP_DEBUG")) std::printf("    wiper low: (%.3f %.3f %.3f) gap %.3f\n", v.p.x, v.p.y, v.p.z, gap); wLo = std::min(wLo, gap); wHi = std::max(wHi, gap); wn++; }
  std::printf("  wipers: %d vertices over the glass, %.3f to %.3f m above it\n", wn, wLo, wHi);
  CHECK(wn > 40 && wLo > -0.006f && wHi < 0.05f, "wipers lie on the screen (%.3f %.3f)", wLo, wHi);

  if (std::getenv("PICKUP_DEBUG")) for (const Vertex& v : car.trim.v) if (v.mat == Lamp && v.c.x > 0.7f && v.c.y < 0.1f && v.p.z > zR + 0.015f) { std::printf("    lamp (%.3f %.3f %.3f) col %.2f %.2f %.2f\n", v.p.x, v.p.y, v.p.z, v.c.x, v.c.y, v.c.z); break; }
  // trim stays in the envelope; brake overlay sits proud of the lamps
  float low = 9, wide = 0, zmin = 9, zmax = -9;
  for (const Mesh* m : {&car.trim, &car.paint}) for (const Vertex& v : m->v) { low = std::min(low, v.p.y); if (v.p.y < S.belt - 0.15f) wide = std::max(wide, std::fabs(v.p.x)); zmin = std::min(zmin, v.p.z); zmax = std::max(zmax, v.p.z); }
  std::printf("  envelope: lowest %.3f, lower width %.3f, ends %.3f / %.3f\n", low, 2 * wide, zmin - zF, zmax - zR);
  CHECK(low > 0.20f && wide < S.W * 0.5f + 0.055f && zmin > zF - 0.07f && zmax < zR + 0.108f, "trim inside the envelope");

  // budgets: near car within 8k of the old pickup, far LOD light and true to the silhouette
  size_t nearT = tris(car.paint) + tris(car.trim) + tris(car.brake) + 4 * tris(car.wheel);
  Vec3 blo, bhi, llo, lhi; Geo::bounds(all, blo, bhi); Geo::bounds(car.lod, llo, lhi);
  std::printf("  triangles: body %zu trim %zu brake %zu wheel %zu, near car %zu (old 19396), lod %zu\n", tris(car.paint), tris(car.trim), tris(car.brake), tris(car.wheel), nearT, tris(car.lod));
  CHECK(nearT <= 19396 + 8000 && tris(car.paint) < 12000, "near budget (%zu)", nearT);
  CHECK(tris(car.lod) <= 880, "far LOD stays within the old 880 triangles (%zu)", tris(car.lod));
  CHECK(std::fabs((lhi.z - llo.z) - (bhi.z - blo.z)) < 0.08f && std::fabs(lhi.y - bhi.y) < 0.04f, "LOD keeps the silhouette");
  size_t lodTags = 0; for (const Vertex& v : car.lod.v) lodTags += v.u >= 1040.f; CHECK(lodTags == 0, "no tags on the far LOD");

  if (const char* dir = std::getenv("PICKUP_VIEW_DIR")) {
    using namespace pearl::vehview;
    Scene sc; Fleet fl; buildVehicles(sc, fl);
    struct Shot { float yaw, dist, side, h, pitch, fov, steer; const char* name; };
    const float pi = 3.14159265f;
    const Shot shots[] = {{pi - 0.45f, 7.5f, 0, 1.5f, -0.05f, 0.62f, 0, "front34"}, {pi, 24.f, -1.8f, 1.6f, -0.02f, 0.62f, 0, "approach"}, {0.55f, 7.5f, 0, 1.6f, -0.05f, 0.62f, 0, "rear34"},
                          {pi * 0.5f, 8.5f, 0, 1.2f, -0.02f, 0.62f, 0, "side"}, {0.35f, 6.0f, 0, 3.6f, -0.42f, 0.70f, 0, "bed"}, {pi - 0.25f, 4.2f, -0.9f, 0.9f, -0.05f, 0.55f, 0.5f, "lock"},
                          {pi - 0.12f, 3.6f, 0, 1.25f, -0.06f, 0.70f, 0, "nose"}};
    for (const Shot& sh : shots) {
      int W = 1600, H = 900; Image im(W, H); im.sky({}); Camera cam; cam.fov = sh.fov; cam.p = {sh.side, sh.h, 0}; cam.pitch = sh.pitch; ground(im, cam, float(W) / H);
      Instance b; b.mesh = fl.body[6]; b.p = {0, 0, -sh.dist}; b.yaw = sh.yaw; b.tint = {0.93f, 0.93f, 0.91f};
      draw(im, sc.meshes[b.mesh], b, cam, float(W) / H, 0);
      Instance t = b; t.mesh = fl.extra[kTrim + 6]; t.tint = {1, 1, 1}; draw(im, sc.meshes[t.mesh], t, cam, float(W) / H, 1);
      for (int w = 0; w < 4; w++) { Vec3 wc = wheelCentre(S, w); Pose p; p.p = b.p; p.yaw = b.yaw; Instance wi; wi.mesh = fl.wheels[6]; wi.p = carToWorld(p, wc); wi.yaw = b.yaw + (wc.x < 0 ? pi : 0.f) + (w < 2 ? sh.steer : 0.f); draw(im, sc.meshes[wi.mesh], wi, cam, float(W) / H, 2); }
      im.save(std::string(dir) + "/pickup-" + sh.name + ".ppm");
    }
    { int W = 1600, H = 900; Image im(W, H); im.sky({}); Camera cam; cam.fov = 0.5f; cam.p = {0, 1.6f, 0}; ground(im, cam, float(W) / H);   // far LOD next to the near body
      Instance b; b.mesh = fl.extra[kLod + 6]; b.p = {-1.4f, 0, -16.f}; b.yaw = pi - 0.6f; b.tint = {0.93f, 0.93f, 0.91f}; draw(im, sc.meshes[b.mesh], b, cam, float(W) / H, 0);
      Instance n = b; n.mesh = fl.body[6]; n.p = {1.4f, 0, -16.f}; draw(im, sc.meshes[n.mesh], n, cam, float(W) / H, 1);
      Instance t = n; t.mesh = fl.extra[kParked + 6]; t.tint = {1, 1, 1}; draw(im, sc.meshes[t.mesh], t, cam, float(W) / H, 2);
      im.save(std::string(dir) + "/pickup-lod.ppm"); }
  }
  std::printf("check-pickup: %d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
