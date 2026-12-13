// Executive saloon checks (src/VehiclesExecutive.inl, style 7): spec and footprint kept, three-volume profile (bonnet,
// cabin, deck), ride height and tyre contact, glass on both sides with the four traffic panes, wheel arch gap and
// steering-lock clearance, wipers on the screen, trim inside the envelope, readable surfaces (finite, unit normals,
// winding, UV and atlas conventions), triangle budgets, a far LOD true to the near shell, and every other style
// untouched. Portable C++20, no renderer. EXEC_VIEW_DIR=<dir> also writes CPU raster stills (PPM).
#include "../src/Vehicles.hpp"
#include "../src/Motion.hpp"
#include "../src/Geo.hpp"
#include "../src/VehiclesView.hpp"
#include "../src/TrafficGlass.metal.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
using namespace pearl;
using namespace pearl::vehicles;

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static size_t tris(const Mesh& m) { return m.i.size() / 3; }

static uint64_t fingerprint(const CarParts& c) {   // same hash as PickupTest
  uint64_t h = 1469598103934665603ull;
  for (const Mesh* m : {&c.paint, &c.trim, &c.brake, &c.parked, &c.lod, &c.wheel}) {
    h = (h ^ m->i.size()) * 1099511628211ull;
    for (const Vertex& v : m->v) for (float f : {v.p.x, v.p.y, v.p.z, v.u}) h = (h ^ uint64_t(int64_t(std::lround(f * 1e4f)))) * 1099511628211ull;
  }
  return h;
}
// Styles 0-6 at the parent commit (687ce22), Linux gcc (lane test). The hash rounds sin/cos output, so other compilers
// may differ; EXEC_NO_FP=1 skips this one comparison there.
static const uint64_t kFp[7] = {0x36b5b7c6fe04826dull, 0x697dc09909cb4991ull, 0x10d48d9dd3a644bfull, 0xe3e2f775bb29c085ull, 0xa3e73ae9174d4526ull, 0x31b2ff38b38912cdull, 0x2bc7b4d7a5f58143ull};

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
static Mesh join(const Mesh& a, const Mesh& b) { Geo g; g.m = a; g.append(b); return g.m; }

int main(int argc, char** argv) {
  if (argc > 1 && !std::strcmp(argv[1], "fp")) { for (uint32_t s = 0; s < 8; s++) std::printf("FP%u 0x%016llxull\n", s, (unsigned long long)fingerprint(buildCar(s))); return 0; }
  const Spec& S = spec(7);
  const CarParts car = buildCar(7);
  const float zF = -S.L * 0.5f, zR = S.L * 0.5f;
  CHECK(std::fabs(S.L - 4.9f) < 1e-4f && std::fabs(S.W - 1.85f) < 1e-4f && std::fabs(S.H - 1.47f) < 1e-4f && std::fabs(S.wheelbase - 2.95f) < 1e-4f &&
        std::fabs(S.wr - 0.345f) < 1e-4f && std::fabs(S.axleF - 1.0f) < 1e-4f && std::fabs(S.clear - 0.15f) < 1e-4f, "executive spec unchanged");
  if (!std::getenv("EXEC_NO_FP")) for (uint32_t s = 0; s < 7; s++) if (kFp[s]) CHECK(fingerprint(buildCar(s)) == kFp[s], "style %u (%s) untouched", s, spec(s).name);

  // footprint and elevation
  float x1 = 0, y0 = 9, y1 = -9, z0 = 9, z1 = -9, xb = 0;
  for (const Vertex& v : car.paint.v) { x1 = std::max(x1, std::fabs(v.p.x)); y0 = std::min(y0, v.p.y); y1 = std::max(y1, v.p.y); z0 = std::min(z0, v.p.z); z1 = std::max(z1, v.p.z); if (v.p.y < 0.95f && std::fabs(v.p.z) < 1.0f) xb = std::max(xb, std::fabs(v.p.x)); }
  std::printf("  saloon: length %.3f, body width %.3f, over mirrors %.3f, height %.3f, lowest paint %.3f\n", z1 - z0, 2 * xb, 2 * x1, y1, y0);
  CHECK(std::fabs(z1 - z0 - S.L) < 0.06f && std::fabs(2 * xb - S.W) < 0.03f && y1 > S.H - 0.01f && y1 < S.H + 0.05f && 2 * x1 < S.W + 0.32f, "footprint");
  CHECK(y0 > S.clear + 0.03f && y0 < S.clear + 0.09f, "sill rides at the saloon clearance (%.3f)", y0);
  for (int w = 0; w < 4; w++) { Vec3 c = wheelCentre(S, w); CHECK(std::fabs(c.y - S.wr) < 1e-5f, "wheel %d on the road", w); }

  // three volumes along the centre line: bonnet, cabin, deck
  Mesh all = join(car.paint, car.trim);
  auto topAt = [&](float x, float z) { return 3.f - ray(all, {x, 3.f, z}, {0, -1, 0}); };
  float nose = topAt(0, zF + 0.30f), bonnet = topAt(0, zF + 1.0f), cowl = topAt(0, zF + 1.30f), roof = topAt(0, 0.20f), deck = topAt(0, zR - 0.45f), tail = topAt(0, zR - 0.05f);
  float beltSide = topAt(0.89f, 0.2f);
  std::printf("  profile: nose %.3f bonnet %.3f cowl %.3f roof %.3f deck %.3f tail %.3f, shoulder at B %.3f\n", nose, bonnet, cowl, roof, deck, tail, beltSide);
  CHECK(nose > 0.73f && nose < 0.80f && bonnet > nose + 0.02f && cowl > bonnet && cowl < 0.95f, "long bonnet rising to the cowl, no drooping nose");
  CHECK(roof > 1.44f && roof - deck > 0.38f && roof - bonnet > 0.55f, "a clear cabin volume between bonnet and deck");
  CHECK(deck > 1.0f && deck < 1.08f && tail > 0.93f, "short level boot deck and a squared tail (%.3f %.3f)", deck, tail);
  int bh = -1; float bl = 3.f - ray(all, {0, 3.f, 0.95f}, {0, -1, 0}, -1, &bh);
  CHECK(bh == Glass && bl > 1.15f && bl < 1.40f, "raked backlight over the rear seats (%.3f, mat %d)", bl, bh);
  int sh = -1; float side = 3.f - ray(all, {0.95f, 1.0f, 0.1f}, {-1, 0, 0}, -1, &sh); (void)side;
  // side glass reached from outside at mid cabin height on both sides
  for (float sx : {-1.f, 1.f}) for (float z : {-0.2f, 0.5f}) { int m = -1; ray(all, {sx * 1.5f, 1.22f, z}, {-sx, 0, 0}, -1, &m); CHECK(m == Glass, "side glass at z %.1f side %+.0f (mat %d)", z, sx, m); }
  { int m = -1; ray(all, {1.5f, 1.22f, 0.245f}, {-1, 0, 0}, -1, &m); CHECK(m == Glass, "gloss-black B pillar applique (mat %d)", m); }

  // glass tags: windscreen, front and rear door rows, backlight; quarter light untagged
  std::set<int> panes; float sideArea[2] = {0, 0}; int quarter = 0;
  for (size_t k = 0; k + 2 < car.trim.i.size(); k += 3) {
    const Vertex &a = car.trim.v[car.trim.i[k]], &b = car.trim.v[car.trim.i[k + 1]], &c = car.trim.v[car.trim.i[k + 2]];
    if (a.mat != Glass) continue;
    if (a.u >= traffic::kTagBase && a.u <= traffic::kTagEnd) { panes.insert(int((a.u - traffic::kTagBase) / 2.f)); Vec3 n = cross(b.p - a.p, c.p - a.p); if (std::fabs(n.x) > 0.6f * length(n)) sideArea[a.p.x > 0] += 0.5f * length(n); }
    else if (std::fabs(a.c.x - 0.045f) < 1e-4f && std::fabs(a.c.z - 0.068f) < 1e-4f) quarter++;
  }
  std::printf("  glass: %zu tagged panes, side glass %.2f / %.2f m2, quarter light %d triangles\n", panes.size(), sideArea[0], sideArea[1], quarter);
  CHECK(panes.size() == 4, "windscreen, two side rows and backlight tagged");
  CHECK(sideArea[0] > 0.38f && sideArea[1] > 0.38f && std::fabs(sideArea[0] - sideArea[1]) < 0.01f, "symmetric side glass");
  CHECK(quarter >= 8, "six-light quarter glass");

  // wheel arches: a natural gap above the tyre; no body or trim inside the tyres at full lock
  for (int w = 0; w < 4; w += 2) {
    Vec3 wc = wheelCentre(S, w); float gap = 9;
    for (const Vertex& v : car.paint.v) if (v.mat == Paint && std::fabs(v.p.z - wc.z) < 0.08f && v.p.y > wc.y && std::fabs(v.p.x) > 0.7f) gap = std::min(gap, v.p.y - (wc.y + S.wr));
    std::printf("  arch %d: paint %.3f m above the tyre crown\n", w, gap);
    CHECK(gap > 0.035f && gap < 0.09f, "natural arch gap over wheel %d (%.3f)", w, gap);
  }
  float worstLock = 9; int inside = 0;
  for (int w = 0; w < 4; w++) {
    Vec3 wc = wheelCentre(S, w);
    for (float st = -0.5f; st <= 0.501f; st += 0.0625f) {
      if (w >= 2 && st != -0.5f) break;
      float a = w >= 2 ? 0.f : st, ca = std::cos(a), sa = std::sin(a);
      for (const Mesh* m : {&car.paint, &car.trim}) for (size_t k = 0; k + 2 < m->i.size(); k += 3) {
        Vec3 P3[4] = {m->v[m->i[k]].p, m->v[m->i[k + 1]].p, m->v[m->i[k + 2]].p, (m->v[m->i[k]].p + m->v[m->i[k + 1]].p + m->v[m->i[k + 2]].p) / 3.f};
        for (Vec3 p : P3) {
          Vec3 d = p - wc; float ax = d.x * ca - d.z * sa, az = d.x * sa + d.z * ca, rr = std::hypot(d.y, az);
          if (std::fabs(ax) < S.tyreW * 0.5f + 0.005f) { worstLock = std::min(worstLock, rr - S.wr); if (rr < S.wr + 0.005f) inside++; }
        }
      }
    }
  }
  std::printf("  wheel houses: closest point to a tyre over full lock %.3f m, %d points inside\n", worstLock, inside);
  CHECK(inside == 0, "tyres clear the body at full lock (%d)", inside);

  // wipers lie low on the screen
  float wLo = 9, wHi = -9; int wn = 0;
  for (const Vertex& v : car.trim.v) if (v.mat == Tyre && std::fabs(v.c.x - 0.026f) < 1e-4f && std::fabs(v.c.z - 0.029f) < 1e-4f) {
    float t = ray(car.trim, {v.p.x, v.p.y + 0.3f, v.p.z}, {0, -1, 0}, Glass); if (t > 1e8f) continue;
    float gap = t - 0.3f; wLo = std::min(wLo, gap); wHi = std::max(wHi, gap); wn++; }
  std::printf("  wipers: %d vertices over the glass, %.3f to %.3f m above it\n", wn, wLo, wHi);
  CHECK(wn > 30 && wLo > -0.004f && wHi < 0.03f, "low-profile wipers on the screen (%.3f %.3f)", wLo, wHi);

  // trim inside the envelope; brake overlays in front of their lamps
  float low = 9, wide = 0, zmin = 9, zmax = -9;
  for (const Mesh* m : {&car.trim, &car.paint}) for (const Vertex& v : m->v) { low = std::min(low, v.p.y); if (v.p.y < S.belt - 0.15f) wide = std::max(wide, std::fabs(v.p.x)); zmin = std::min(zmin, v.p.z); zmax = std::max(zmax, v.p.z); }
  std::printf("  envelope: lowest %.3f, lower width %.3f, ends %.3f / %.3f\n", low, 2 * wide, zmin - zF, zmax - zR);
  CHECK(low > 0.16f && wide < S.W * 0.5f + 0.03f && zmin > zF - 0.06f && zmax < zR + 0.06f, "trim inside the envelope");
  size_t stops = 0; for (const Vertex& v : car.brake.v) stops += v.p.y > S.belt + 0.2f; CHECK(stops > 0, "high stop lamp lights with the brakes");

  // readable surfaces: finite, unit normals, windings that agree, atlas conventions
  const Mesh* meshes[] = {&car.paint, &car.trim, &car.brake, &car.parked, &car.lod};
  const char* names[] = {"paint", "trim", "brake", "parked", "lod"};
  for (int i = 0; i < 5; i++) {
    const Mesh& m = *meshes[i]; size_t bad = 0, inv = 0, atlas = 0;
    for (const Vertex& v : m.v) {
      if (!std::isfinite(v.p.x + v.p.y + v.p.z + v.u + v.v) || std::fabs(length(v.n) - 1) > 1e-3f) bad++;
      if ((v.mat == Sign && (v.u < 0 || v.u > 1)) || v.mat == Leaves || v.mat == Facade || (v.u >= 2048.f && v.u <= 2054.f)) atlas++;
      if (v.u >= traffic::kTagBase && (v.mat != Glass || i >= 4)) atlas++;
    }
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
      Vec3 n = cross(b.p - a.p, c.p - a.p); if (length(n) < 1e-12f) { bad++; continue; }
      if (dot(n, a.n + b.n + c.n) < 0) inv++;
    }
    std::printf("  %s: %zu triangles, %zu bad, %zu inverted, %zu atlas or tag faults\n", names[i], tris(m), bad, inv, atlas);
    CHECK(bad == 0 && atlas == 0 && inv * 200 <= tris(m), "%s mesh readable", names[i]);
  }

  // budgets and far LOD
  size_t nearT = tris(car.paint) + tris(car.trim) + tris(car.brake) + 4 * tris(car.wheel);
  Vec3 blo, bhi, llo, lhi; Geo::bounds(all, blo, bhi); Geo::bounds(car.lod, llo, lhi);
  std::printf("  triangles: body %zu trim %zu brake %zu wheel %zu, near car %zu (old 18260), lod %zu\n", tris(car.paint), tris(car.trim), tris(car.brake), tris(car.wheel), nearT, tris(car.lod));
  CHECK(nearT <= 18260 + 8000 && tris(car.paint) < 12000, "near budget (%zu)", nearT);
  CHECK(tris(car.lod) == 1140, "far LOD holds the fixed 1140 triangles (%zu)", tris(car.lod));
  CHECK(std::fabs((lhi.z - llo.z) - (bhi.z - blo.z)) < 0.08f && std::fabs(lhi.y - bhi.y) < 0.04f && std::fabs(lhi.x - bhi.x) < 0.12f, "LOD keeps the silhouette");
  { float lr = 3.f - ray(car.lod, {0, 3.f, 0.2f}, {0, -1, 0}), ld = 3.f - ray(car.lod, {0, 3.f, zR - 0.45f}, {0, -1, 0}), ln = 3.f - ray(car.lod, {0, 3.f, zF + 0.3f}, {0, -1, 0});
    std::printf("  lod profile: nose %.3f roof %.3f deck %.3f\n", ln, lr, ld);
    CHECK(std::fabs(lr - roof) < 0.03f && std::fabs(ld - deck) < 0.03f && std::fabs(ln - nose) < 0.03f, "LOD profile matches the near shell"); }

  if (const char* dir = std::getenv("EXEC_VIEW_DIR")) {
    using namespace pearl::vehview;
    Scene sc; Fleet fl; buildVehicles(sc, fl);
    struct Shot { float yaw, dist, side, h, pitch, fov; const char* name; uint32_t style; };
    const float pi = 3.14159265f;
    const Shot shots[] = {{pi - 0.55f, 7.0f, 0, 1.45f, -0.06f, 0.62f, "front34", 7}, {0.60f, 7.0f, 0, 1.45f, -0.06f, 0.62f, "rear34", 7}, {pi * 0.5f, 8.0f, 0, 1.25f, -0.02f, 0.62f, "side", 7},
                          {pi, 20.f, -1.8f, 1.55f, -0.02f, 0.40f, "approach", 7}, {pi - 0.9f, 4.0f, 0, 1.6f, -0.12f, 0.80f, "close", 7}, {0.25f, 12.f, 1.0f, 1.6f, -0.04f, 0.50f, "behind", 7},
                          {pi - 0.55f, 7.0f, 0, 1.45f, -0.06f, 0.62f, "lc-front34", 1}};
    for (const Shot& sh : shots) {
      int W = 1600, H = 900; Image im(W, H); im.sky({}); Camera cam; cam.fov = sh.fov; cam.p = {sh.side, sh.h, 0}; cam.pitch = sh.pitch; ground(im, cam, float(W) / H);
      const uint32_t st = sh.style; const Spec& Q = spec(st);
      Instance b; b.mesh = fl.body[st]; b.p = {0, 0, -sh.dist}; b.yaw = sh.yaw; b.tint = {0.93f, 0.93f, 0.91f};
      draw(im, sc.meshes[b.mesh], b, cam, float(W) / H, 0);
      Instance t = b; t.mesh = fl.extra[kTrim + st]; t.tint = {1, 1, 1}; draw(im, sc.meshes[t.mesh], t, cam, float(W) / H, 1);
      for (int w = 0; w < 4; w++) { Vec3 wc = wheelCentre(Q, w); Pose p; p.p = b.p; p.yaw = b.yaw; Instance wi; wi.mesh = fl.wheels[st]; wi.p = carToWorld(p, wc); wi.yaw = b.yaw + (wc.x < 0 ? pi : 0.f); draw(im, sc.meshes[wi.mesh], wi, cam, float(W) / H, 2); }
      im.save(std::string(dir) + "/exec-" + sh.name + ".ppm");
    }
    { int W = 1600, H = 900; Image im(W, H); im.sky({}); Camera cam; cam.fov = 0.32f; cam.p = {0, 1.6f, 0}; ground(im, cam, float(W) / H);   // far LOD beside the near body
      Instance b; b.mesh = fl.extra[kLod + 7]; b.p = {-1.4f, 0, -26.f}; b.yaw = pi - 0.6f; b.tint = {0.93f, 0.93f, 0.91f}; draw(im, sc.meshes[b.mesh], b, cam, float(W) / H, 0);
      Instance n = b; n.mesh = fl.body[7]; n.p = {1.4f, 0, -26.f}; draw(im, sc.meshes[n.mesh], n, cam, float(W) / H, 1);
      Instance t = n; t.mesh = fl.extra[kParked + 7]; t.tint = {1, 1, 1}; draw(im, sc.meshes[t.mesh], t, cam, float(W) / H, 2);
      im.save(std::string(dir) + "/exec-lod.ppm"); }
  }
  std::printf("check-executive: %d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
