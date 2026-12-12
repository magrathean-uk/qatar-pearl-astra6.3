// Traffic bodywork checks (src/VehiclesTraffic.inl): near-LOD fronts, rears, plates and wheels of the background styles.
// Budgets per visible near car, LC300 and van untouched, LOD untouched, inset lamps with depth, legible plate numerals,
// nothing below the sill or outside the footprint. TRAFFIC_VIEW_DIR=<dir> also writes CPU close-ups (PPM).
#include "../src/Vehicles.hpp"
#include "../src/Motion.hpp"
#include "../src/VehiclesView.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace pearl;
using namespace pearl::vehicles;

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

// Before this pass (body, trim, brake, lod, wheel triangles), from check-vehicles on 12 December 2026.
struct Base { size_t body, trim, brake, lod, wheel; };
static const Base kBase[8] = {{7048, 5484, 324, 1096, 1316}, {5596, 12066, 124, 1288, 5132}, {7436, 3694, 26, 626, 1316}, {6856, 5440, 324, 1096, 1316},
                              {9676, 12464, 252, 1976, 1376}, {6684, 5456, 324, 1052, 1316}, {7540, 6028, 324, 880, 1376}, {7140, 5532, 324, 1140, 1316}};

static size_t tris(const Mesh& m) { return m.i.size() / 3; }

int main() {
  Scene sc; Fleet fl; buildVehicles(sc, fl);
  size_t fv = 0, ft = 0; for (auto& m : sc.meshes) { fv += m.v.size(); ft += tris(m); }
  std::printf("  fleet: %zu vertices, %zu triangles\n", fv, ft);
  CHECK(fv < 400000 && ft < 400000, "fleet within the 400k budget");
  for (uint32_t s = 0; s < 8; s++) {
    const Spec& S = spec(s);
    const Mesh &body = sc.meshes[fl.body[s]], &trim = sc.meshes[fl.extra[kTrim + s]], &brake = sc.meshes[fl.extra[kBrake + s]], &lod = sc.meshes[fl.extra[kLod + s]], &wheel = sc.meshes[fl.wheels[s]];
    long before = long(kBase[s].body + kBase[s].trim + kBase[s].brake + 4 * kBase[s].wheel), after = long(tris(body) + tris(trim) + tris(brake) + 4 * tris(wheel));
    std::printf("  style %u (%s): body %zu trim %zu brake %zu lod %zu wheel %zu, near car %+ld triangles\n", s, S.name, tris(body), tris(trim), tris(brake), tris(lod), tris(wheel), after - before);
    CHECK(tris(lod) == kBase[s].lod, "style %u far LOD unchanged (%zu)", s, tris(lod));
    CHECK(tris(body) < 12000, "style %u body under 12 000", s);
    if (s == 1 || s == 2) {   // LC300 and the shuttle van belong to other parts
      CHECK(tris(body) == kBase[s].body && tris(trim) == kBase[s].trim && tris(brake) == kBase[s].brake && tris(wheel) == kBase[s].wheel, "style %u untouched", s);
      continue;
    }
    CHECK(after - before <= 8000, "style %u: near car stays within 8k extra triangles (%+ld)", s, after - before);
    const float zF = -S.L * 0.5f, zR = S.L * 0.5f;
    // inset headlamps: lit light-guide and projector rings sit behind the dark rim, inside the recess
    int drl = 0, rim = 0; float rimFront = 0;
    for (const Vertex& v : trim.v) if (v.p.z < zF + 0.001f && v.p.y > S.clear + 0.2f) {
      if (v.mat == Lamp && v.c.x > 0.9f && v.c.z > 0.9f) { drl++; rimFront = std::max(rimFront, zF - v.p.z); }
      if (v.mat == Glass && v.c.x < 0.02f) rim++; }
    float rimOff = 0; for (const Vertex& v : trim.v) if (v.mat == Glass && v.c.x < 0.02f && v.p.y > S.lip - 0.25f && std::fabs(v.p.x) > 0.3f) rimOff = std::max(rimOff, zF - v.p.z);
    CHECK(drl > 100 && rim > 40, "style %u: inset headlamps with a light-guide DRL (%d lit, %d bezel)", s, drl, rim);
    CHECK(rimFront < rimOff - 0.004f, "style %u: optics sit at least 4 mm inside the bezel (%.3f vs %.3f)", s, rimFront, rimOff);
    // plates: bold numerals 7 cm tall, front and rear, maroon band kept
    for (int end = 0; end < 2; end++) {
      float lo = 9, hi = -9; int ink = 0;
      for (const Vertex& v : trim.v) if (v.mat == Sign && v.c.x < 0.04f && v.c.y < 0.04f && (end ? v.p.z > 0 : v.p.z < 0) && std::fabs(v.p.x) < 0.27f) {
        bool holder = std::fabs(v.c.x - 0.035f) < 1e-3f; if (holder) continue; ink++; lo = std::min(lo, v.p.y); hi = std::max(hi, v.p.y); }
      CHECK(ink >= 56 && hi - lo > 0.065f && hi - lo < 0.075f, "style %u %s plate: legible numerals (%d vertices, %.3f m tall)", s, end ? "rear" : "front", ink, hi - lo);
    }
    // nothing hangs below the skirt or outside the footprint (mirrors aside)
    float low = 9, far = 0, zmin = 9, zmax = -9;
    for (const Mesh* m : {&trim, &body}) for (const Vertex& v : m->v) { low = std::min(low, v.p.y); if (v.p.y < S.belt - 0.15f) far = std::max(far, std::fabs(v.p.x)); zmin = std::min(zmin, v.p.z); zmax = std::max(zmax, v.p.z); }
    CHECK(low > S.clear * 0.5f, "style %u: trim stays above the road (lowest %.3f m)", s, low);
    CHECK(far < S.W * 0.5f + 0.06f, "style %u: lower trim inside the body width (%.3f)", s, far);
    CHECK(zmin > zF - 0.075f && zmax < zR + 0.11f, "style %u: within the length (%.3f %.3f)", s, zmin - zF, zmax - zR);
    // brake overlay sits in front of the lit tail-lamp guide (generic rears) and stays behind the rim
    if (S.kind != 1) {
      float bz = 0, gz = 0; for (const Vertex& v : brake.v) if (v.p.y < S.belt) bz = std::max(bz, v.p.z);
      for (const Vertex& v : trim.v) if (v.mat == Lamp && v.c.x > 0.7f && v.c.y < 0.1f && v.p.z > zR) gz = std::max(gz, v.p.z);
      CHECK(bz > gz + 0.002f && bz < zR + 0.022f, "style %u: brake overlay clear of the LED guide (%.4f vs %.4f)", s, bz - zR, gz - zR);
    }
    // wheel: twin spokes with nuts; the tyre still meets the road at every spin angle
    int nuts = 0; for (const Vertex& v : wheel.v) if (v.mat == Chrome && std::hypot(v.p.y, v.p.z) < 0.06f) nuts++;
    CHECK(nuts > 50, "style %u: lug nuts on the wheel face (%d)", s, nuts);
    float worst = 0; for (int k = 0; k < 16; k++) { float a = k * 0.3927f + 0.05f, lo = 9; for (const Vertex& v : wheel.v) lo = std::min(lo, v.p.y * std::cos(a) + v.p.z * std::sin(a)); worst = std::max(worst, std::fabs(S.wr + lo)); }
    CHECK(worst < 0.006f, "style %u tyre on the road (%.4f)", s, worst);
  }
  if (const char* dir = std::getenv("TRAFFIC_VIEW_DIR")) {
    using namespace pearl::vehview;
    struct Shot { uint32_t style; float yaw, dist, side, h; const char* name; };
    const float pi = 3.14159265f;   // yaw 0 shows the tail to this camera, yaw pi the nose
    const Shot shots[] = {{4, pi, 10.f, -2.6f, 1.55f, "suv-oncoming"}, {4, pi - 0.55f, 6.f, 0, 1.45f, "suv-front"}, {0, pi - 0.5f, 5.5f, 0, 1.35f, "sedan-front"},
                          {5, 0.5f, 5.5f, 0, 1.35f, "hatch-rear"}, {7, pi - 0.45f, 6.f, 0, 1.35f, "luxury-front"}, {6, pi - 0.5f, 7.f, 0, 1.5f, "pickup-front"}, {4, 1.5708f, 3.2f, 0.0f, 0.7f, "suv-wheel"},
                          {3, pi + 0.35f, 4.0f, 0, 1.2f, "compact-close"}};
    for (const Shot& sh : shots) {
      int W = 1600, H = 900; Image im(W, H); im.sky({}); Camera cam; cam.fov = sh.name[4] == 'w' ? 0.45f : 0.62f; cam.p = {sh.side, sh.h, 0}; cam.pitch = -0.05f; ground(im, cam, float(W) / H);
      Instance b; b.mesh = fl.body[sh.style]; b.p = {0, 0, -sh.dist}; b.yaw = sh.yaw; b.tint = {0.93f, 0.93f, 0.91f};
      if (sh.name[4] == 'w') b.p = {-1.2f, 0, -sh.dist};
      draw(im, sc.meshes[b.mesh], b, cam, float(W) / H, 0);
      Instance t = b; t.mesh = fl.extra[kTrim + sh.style]; t.tint = {1, 1, 1}; draw(im, sc.meshes[t.mesh], t, cam, float(W) / H, 1);
      for (int w = 0; w < 4; w++) { Vec3 wc = wheelCentre(spec(sh.style), w); Pose p; p.p = b.p; p.yaw = b.yaw; Instance wi; wi.mesh = fl.wheels[sh.style]; wi.p = carToWorld(p, wc); wi.yaw = b.yaw + (wc.x < 0 ? 3.14159f : 0.f); draw(im, sc.meshes[wi.mesh], wi, cam, float(W) / H, 2); }
      im.save(std::string(dir) + "/" + sh.name + ".ppm");
    }
  }
  std::printf("check-trafficbody: %d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
