// Vehicle fleet checks: mesh validity, sizes against Motion's carDims, cockpit sightline against the approved mock,
// instance placement for the player, traffic and parked cars. Portable, no platform dependencies.
#include "../src/Vehicles.hpp"
#include "../src/Geo.hpp"
#include "../src/Motion.hpp"
#include "../src/VehiclesView.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
using namespace pearl;
using namespace pearl::vehicles;

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static const float PI = 3.14159265358979f;

static void testMeshes(const Scene& sc, const Fleet& fl) {
  size_t verts = 0, tris = 0;
  for (const Mesh& m : sc.meshes) { verts += m.v.size(); tris += m.i.size() / 3; }
  CHECK(sc.meshes.size() == 8 * 6 + 3 + 14, "mesh count %zu", sc.meshes.size());
  CHECK(fl.extra.size() == kExtraCount, "extra size %zu", fl.extra.size());
  std::set<uint32_t> ids; for (uint32_t s = 0; s < 8; s++) { ids.insert(fl.body[s]); ids.insert(fl.wheels[s]); for (uint32_t k : {uint32_t(kTrim), uint32_t(kBrake), uint32_t(kParked), uint32_t(kLod)}) ids.insert(fl.extra[k + s]); }
  ids.insert(fl.cabin); ids.insert(fl.steering); ids.insert(fl.extra[kTaxiSign]);
  for (uint32_t k = kDigit; k <= kNeedle; k++) ids.insert(fl.extra[k]);   // ten digits, P, R, D and the dial needle
  CHECK(ids.size() == sc.meshes.size(), "ids unique %zu vs %zu", ids.size(), sc.meshes.size());
  for (uint32_t id : ids) {
    CHECK(id < sc.meshes.size(), "id range");
    const Mesh& m = sc.meshes[id]; CHECK(!m.v.empty() && !m.i.empty(), "mesh %u empty", id);
    // Geo::validate is strict about smoothed creases; accept up to 1.5% triangles whose face normal opposes the vertex normals, nothing else.
    size_t bad = 0, inverted = 0; for (const Vertex& q : m.v) if (!std::isfinite(q.p.x + q.p.y + q.p.z + q.n.x + q.n.y + q.n.z + q.u + q.v) || std::fabs(length(q.n) - 1) > 1e-3f) bad++;
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) { uint32_t a = m.i[k], b = m.i[k + 1], c = m.i[k + 2]; if (a >= m.v.size() || b >= m.v.size() || c >= m.v.size()) { bad++; continue; }
      Vec3 g = cross(m.v[b].p - m.v[a].p, m.v[c].p - m.v[a].p); float l = length(g); if (l < 1e-9f) { bad++; continue; }
      if (dot(g / l, m.v[a].n + m.v[b].n + m.v[c].n) <= 0) inverted++; }
    CHECK(bad == 0 && m.i.size() % 3 == 0, "mesh %u: %zu non-finite/non-unit/degenerate/out of range", id, bad);
    CHECK(inverted * 200 <= m.i.size() / 3 * 3, "mesh %u: %zu of %zu triangles wind against their normals", id, inverted, m.i.size() / 3);
  }
  std::printf("  fleet: %zu meshes, %zu vertices, %zu triangles (%.1f MB)\n", sc.meshes.size(), verts, tris, verts * sizeof(Vertex) / 1e6);
  CHECK(verts < 400000 && tris < 400000, "fleet within budget");
  for (uint32_t s = 0; s < 8; s++) {
    CHECK(sc.meshes[fl.body[s]].i.size() / 3 < 12000, "body %u triangles %zu", s, sc.meshes[fl.body[s]].i.size() / 3);
    CHECK(sc.meshes[fl.extra[kLod + s]].i.size() < sc.meshes[fl.body[s]].i.size(), "lod %u smaller than body", s);
  }
}

static void testSizes(const Scene& sc, const Fleet& fl) {
  for (uint32_t s = 0; s < 8; s++) {
    CarDims d = carDims(s); const Spec& S = spec(s);
    CHECK(std::fabs(S.L - d.length) < 1e-4f && std::fabs(S.W - d.width) < 1e-4f, "spec %u tracks carDims", s);
    const Mesh& paint = sc.meshes[fl.body[s]];
    float zmin = 1e9f, zmax = -1e9f, xmax = 0, ymin = 1e9f, ymax = -1e9f, xBody = 0;
    for (const Vertex& v : paint.v) {
      zmin = std::min(zmin, v.p.z); zmax = std::max(zmax, v.p.z); ymin = std::min(ymin, v.p.y); ymax = std::max(ymax, v.p.y); xmax = std::max(xmax, std::fabs(v.p.x));
      if (v.p.y < S.belt - 0.25f && std::fabs(v.p.z) < d.length * 0.2f) xBody = std::max(xBody, std::fabs(v.p.x));
    }
    CHECK(std::fabs((zmax - zmin) - d.length) < 0.1f, "style %u length %.3f vs %.3f", s, zmax - zmin, d.length);
    CHECK(std::fabs(zmax + zmin) < 0.12f, "style %u centred in z: %.3f %.3f", s, zmin, zmax);
    CHECK(std::fabs(xBody * 2 - d.width) < 0.04f * d.width, "style %u body width %.3f vs %.3f", s, xBody * 2, d.width);
    CHECK(xmax * 2 < d.width + 0.4f, "style %u width over mirrors %.3f", s, xmax * 2);
    CHECK(std::fabs(ymax - S.H) < 0.08f, "style %u height %.3f vs %.3f", s, ymax, S.H);
    CHECK(ymin > -0.001f && ymin < 0.5f, "style %u sits on the ground (%.3f)", s, ymin);
    Vec3 lo, hi; Geo::bounds(sc.meshes[fl.wheels[s]], lo, hi);
    CHECK(std::fabs((hi.y - lo.y) * 0.5f - S.wr) < 0.005f && std::fabs((hi.z - lo.z) * 0.5f - S.wr) < 0.005f, "style %u wheel radius %.3f vs %.3f", s, (hi.y - lo.y) * 0.5f, S.wr);
    CHECK(std::fabs(hi.x + lo.x) < 0.03f, "wheel axle centred on x");
    for (int w = 0; w < 4; w++) { Vec3 c = wheelCentre(S, w); CHECK(std::fabs(c.y - S.wr) < 1e-5f && std::fabs(c.x) < d.width * 0.5f, "wheel %d inside the footprint", w); }
    CHECK(wheelCentre(S, 2).z - wheelCentre(S, 0).z > 2.2f, "wheelbase");
  }
  CHECK(std::fabs(spec(1).L - 4.95f) < 1e-4f && std::fabs(spec(1).W - 1.98f) < 1e-4f, "LC300 footprint 4.95 x 1.98");
}

// Cockpit sightline: software render of the cabin from the exact eye at 54 degrees vertical, 16:9.
static void testCockpit(const Scene& sc, const Fleet& fl) {
  const int W = 320, H = 180; const float aspect = 16.f / 9.f;
  vehview::Image im(W, H); Camera cam; cam.p = kEye; cam.fov = kFovDeg * PI / 180.f;
  Instance cab; cab.mesh = fl.cabin; Instance st; st.mesh = fl.steering; st.p = carToWorld(Pose{}, {-0.45f, 1.18f, -0.44f}); st.pitch = -0.436f;
  vehview::draw(im, sc.meshes[fl.cabin], cab, cam, aspect, 0); vehview::draw(im, sc.meshes[fl.steering], st, cam, aspect, 1);
  auto hit = [&](int x, int y) { return im.obj[size_t(y) * W + x] >= 0; };
  int blockedUpper = 0, leftPillar = 0;
  for (int y = 0; y < int(0.78f * H); y++) for (int x = 0; x < W; x++) if (hit(x, y)) { if (x < int(0.17f * W)) leftPillar++; else blockedUpper++; }
  CHECK(blockedUpper == 0, "%d cabin pixels in the open windscreen area", blockedUpper);
  CHECK(leftPillar > 0, "left A-pillar should enter the frame (%d)", leftPillar);
  int col = int(0.62f * W), hoodTop = -1, dashTop = -1;
  for (int y = 0; y < H; y++) if (hit(col, y)) { if (hoodTop < 0) hoodTop = y; if (dashTop < 0 && im.mat[size_t(y) * W + col] == Interior) dashTop = y; }
  float hoodF = hoodTop < 0 ? -1.f : float(hoodTop) / H, dashF = dashTop < 0 ? -1.f : float(dashTop) / H;
  std::printf("  cockpit: hood lip at %.3f of frame height, dash edge at %.3f (mock: hood ~0.82, dash ~0.88)\n", hoodF, dashF);
  CHECK(hoodF > 0.77f && hoodF < 0.88f, "hood top %.3f", hoodF);
  CHECK(dashF > 0.84f && dashF < 0.93f, "dash top %.3f", dashF);
  CHECK(dashF - hoodF > 0.02f && dashF - hoodF < 0.12f, "hood is a narrow strip: %.3f", dashF - hoodF);
  int covered = 0; for (int x = 0; x < W; x++) if (hit(x, H - 1)) covered++;
  CHECK(covered > int(0.9f * W), "bottom row covered %d/%d", covered, W);
  int leather = 0, area = 0; for (int y = int(0.9f * H); y < H; y++) for (int x = 0; x < W; x++) { area++; if (im.mat[size_t(y) * W + x] == Interior) leather++; }
  CHECK(leather > int(0.6f * area), "lowest 10 percent is dash leather: %d/%d", leather, area);
  int all = 0; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (hit(x, y)) all++;
  float cov = float(all) / (W * H); std::printf("  cockpit: cabin covers %.1f%% of the frame\n", cov * 100);
  CHECK(cov < 0.24f, "coverage %.3f", cov);
  int rim = 0; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (im.obj[size_t(y) * W + x] == 1) rim++;
  CHECK(rim > 20, "steering wheel rim visible (%d px)", rim);
  // no windscreen glass: the deferred renderer would draw it opaque. Dash-face screen glass sits below the dash line only.
  for (const Vertex& v : sc.meshes[fl.cabin].v) if (v.mat == Glass) { CHECK(v.p.y < 1.45f, "cabin glass above the dash line at y=%.2f", v.p.y); }
  for (float yaw : {-1.5708f, 1.5708f, 3.14159f}) {
    vehview::Image j(W, H); Camera c2 = cam; c2.yaw = yaw; vehview::draw(j, sc.meshes[fl.cabin], cab, c2, aspect, 0);
    int n = 0; for (int o : j.obj) if (o >= 0) n++;
    CHECK(n > W * H / 20, "cabin visible when looking round (yaw %.2f): %d px", yaw, n);
  }
}

// Bodywork: LC300 tailgate dressing, brake groups, plates on both ends, glazing variation, arch flares above the sill.
static void testBodywork(const Scene& sc, const Fleet& fl) {
  const Spec& S = spec(1); const float zR = S.L * 0.5f;
  const Mesh& trim = sc.meshes[fl.extra[kTrim + 1]]; const Mesh& brake = sc.meshes[fl.extra[kBrake + 1]]; const Mesh& body = sc.meshes[fl.body[1]];
  int badge = 0; for (const Vertex& v : trim.v) if (v.mat == Chrome && v.p.z > zR - 0.005f && std::fabs(v.p.x) < 0.36f && v.p.y > S.belt - 0.45f && v.p.y < S.belt - 0.05f) badge++;
  CHECK(badge > 400, "LC300 tailgate carries the Toyota mark and LAND CRUISER letters (%d chrome vertices)", badge);
  float stopY = 0, wrapX = 0; for (const Vertex& v : brake.v) { stopY = std::max(stopY, v.p.y); if (v.p.z < zR - 0.05f) wrapX = std::max(wrapX, std::fabs(v.p.x)); }
  CHECK(stopY > S.belt + 0.5f, "centre high stop lamp under the spoiler lights with the brakes (top %.2f)", stopY);
  CHECK(wrapX > S.W * 0.5f * 0.9f, "brake lamps wrap round the rear quarters (|x| %.2f)", wrapX);
  float shoulder = 0; for (const Vertex& v : body.v) if (v.mat == Paint && v.p.z > zR - 0.08f && std::fabs(v.p.x) > 0.6f) shoulder = std::max(shoulder, v.p.y);
  CHECK(shoulder > S.belt - 0.07f, "square tailgate shoulder, no pickup-bed step (%.2f vs belt %.2f)", shoulder, S.belt);
  for (uint32_t s = 0; s < 8; s++)
    std::printf("  bodywork %u (%s): body %zu trim %zu brake %zu lod %zu wheel %zu triangles\n", s, spec(s).name, sc.meshes[fl.body[s]].i.size() / 3, sc.meshes[fl.extra[kTrim + s]].i.size() / 3,
                sc.meshes[fl.extra[kBrake + s]].i.size() / 3, sc.meshes[fl.extra[kLod + s]].i.size() / 3, sc.meshes[fl.wheels[s]].i.size() / 3);
  for (uint32_t s = 0; s < 8; s++) {
    const Spec& Q = spec(s); const Mesh& tm = sc.meshes[fl.extra[kTrim + s]];
    int front = 0, rear = 0; std::set<uint32_t> glass;
    for (const Vertex& v : tm.v) {
      if (v.mat == Sign && std::fabs(v.c.x - 0.40f) < 1e-3f && std::fabs(v.c.z - 0.12f) < 1e-3f) (v.p.z < 0 ? front : rear)++;
      if (v.mat == Glass) glass.insert(uint32_t(v.c.x * 1000) << 10 | uint32_t(v.c.z * 1000));
      CHECK(v.mat != Sign || (v.u >= 0 && v.u <= 1), "untextured Sign keeps u in [0,1] (style %u u %.2f)", s, v.u);
    }
    CHECK(front > 0 && rear > 0, "style %u: Qatar plates with the maroon band front and rear (%d %d)", s, front, rear);
    CHECK(glass.size() >= 6, "style %u: glazing varies (%zu tints)", s, glass.size());
    float lowFlare = 9; for (const Vertex& v : sc.meshes[fl.body[s]].v) if (v.mat == Paint && std::fabs(v.p.x) > Q.W * 0.5f + 0.01f && std::fabs(v.p.y - Q.belt) > 0.2f) lowFlare = std::min(lowFlare, v.p.y);
    CHECK(lowFlare > Q.clear + 0.10f, "style %u: paint flares stop at the sill (lowest %.2f)", s, lowFlare);
  }
}

// LC300 silhouette (VehiclesLC.inl): blunt high nose, chrome belt, gloss-black pillars, tapering D-pillar; every wheel touches the road.
static void testCruiser(const Scene& sc, const Fleet& fl) {
  const Spec& S = spec(1); const float z0 = -S.L * 0.5f;
  const Mesh& body = sc.meshes[fl.body[1]]; const Mesh& trim = sc.meshes[fl.extra[kTrim + 1]];
  float nose = 0, noseW = 0; for (const Vertex& v : body.v) if (v.mat == Paint && v.p.z < z0 + 0.08f) { nose = std::max(nose, v.p.y); if (v.p.y > S.lip - 0.3f) noseW = std::max(noseW, std::fabs(v.p.x)); }
  CHECK(nose > 1.08f, "LC300 hood leading edge stands high (%.2f m)", nose);
  CHECK(noseW > S.W * 0.5f * 0.86f, "LC300 nose is broad and blunt in plan (half width %.2f)", noseW);
  int belt = 0, gloss = 0; for (const Vertex& v : trim.v) {
    if (v.mat == Chrome && std::fabs(v.p.x) > S.W * 0.5f - 0.15f && v.p.y > S.belt - 0.02f && v.p.y < S.belt + 0.06f && v.p.z > z0 + S.bPillar * S.L - 0.4f && v.p.z < z0 + S.bPillar * S.L + 0.4f) belt++;
    if (v.mat == Glass && v.c.x < 0.02f && v.p.y > S.belt + 0.1f && std::fabs(v.p.z - (z0 + S.bPillar * S.L)) < 0.06f) gloss++; }
  CHECK(belt >= 8, "chrome belt moulding along the glass base (%d)", belt);
  CHECK(gloss >= 4, "gloss-black B pillar (%d)", gloss);
  // D-pillar: forward edge of paint above the belt behind the C pillar sits further forward high up than low down
  float zLow = 9, zHigh = 9, tC = z0 + S.cPillar * S.L + 0.1f;
  for (const Vertex& v : body.v) if (v.mat == Paint && v.p.x > S.W * 0.5f - 0.3f && v.p.z > tC && v.p.z < z0 + S.rdr0 * S.L) {
    if (v.p.y > S.belt + 0.06f && v.p.y < S.belt + 0.12f) zLow = std::min(zLow, v.p.z);
    if (v.p.y > S.H - 0.20f && v.p.y < S.H - 0.10f) zHigh = std::min(zHigh, v.p.z); }
  CHECK(zLow - zHigh > 0.08f, "D-pillar tapers towards the roof (%.2f m)", zLow - zHigh);
  for (uint32_t s = 0; s < 8; s++) {
    const Mesh& w = sc.meshes[fl.wheels[s]]; float worst = 0;
    for (int k = 0; k < 16; k++) { float a = k * 0.3927f + 0.05f, lo = 9; for (const Vertex& v : w.v) lo = std::min(lo, v.p.y * std::cos(a) + v.p.z * std::sin(a));
      worst = std::max(worst, std::fabs(spec(s).wr + lo)); }
    CHECK(worst < 0.006f, "style %u tyre stays on the road at every spin angle (gap %.4f m)", s, worst);
  }
}

// Shuttle van (VehiclesVan.inl): semi-bonnet nose under a raked windscreen, separate gasketed side panes, sliding-door rail
// on the kerb side only, swept headlamps that wrap, tall rear lamps, practical mirrors, arch clearance and a light LOD.
static void testVan(const Scene& sc, const Fleet& fl) {
  const Spec& S = spec(2); const float z0 = -S.L * 0.5f, zR = S.L * 0.5f, hw = S.W * 0.5f, belt = 1.08f;
  const Mesh& body = sc.meshes[fl.body[2]]; const Mesh& trim = sc.meshes[fl.extra[kTrim + 2]]; const Mesh& brake = sc.meshes[fl.extra[kBrake + 2]]; const Mesh& lod = sc.meshes[fl.extra[kLod + 2]];
  float noseTop = 0, roofTop = 0; for (const Vertex& v : body.v) if (v.mat == Paint) { if (v.p.z < z0 + 0.6f) noseTop = std::max(noseTop, v.p.y); if (std::fabs(v.p.x) < 0.3f) roofTop = std::max(roofTop, v.p.y); }
  CHECK(noseTop > 0.95f && noseTop < 1.13f, "van: short bonnet stands below the glass (%.2f m)", noseTop);
  CHECK(roofTop > S.H - 0.03f, "van: full-height roof (%.2f)", roofTop);
  Vec3 wsLo{0, 9, 0}, wsHi{0, 0, 0}; int wsTris = 0;
  for (const Vertex& v : trim.v) if (v.mat == Glass && std::fabs(v.p.x) < 0.4f && v.p.z < z0 + 1.6f && v.p.y > 1.0f) { if (v.p.y < wsLo.y) wsLo = v.p; if (v.p.y > wsHi.y) wsHi = v.p; wsTris++; }
  float rake = std::atan2(wsHi.z - wsLo.z, wsHi.y - wsLo.y) * 180.f / PI;
  CHECK(wsTris > 0 && rake > 30.f && rake < 50.f, "van: windscreen raked %.1f deg from vertical (%.2f..%.2f m high)", rake, wsLo.y, wsHi.y);
  CHECK(wsLo.y > 1.08f && wsHi.y > S.H - 0.15f, "van: windscreen runs from the cowl to the roof header");
  int panes[2] = {0, 0}, gaskets[2] = {0, 0};
  for (int side = 0; side < 2; side++) {
    float sx = side ? 1.f : -1.f; float gz0 = 9, gz1 = -9, lz0 = 9, lz1 = -9;
    auto onFlank = [&](const Vertex& v) { return v.p.x * sx > hw - 0.09f && v.p.y > belt && v.p.y < S.H - 0.1f && v.p.z < zR - 0.2f; };
    for (const Vertex& v : trim.v) {
      if (!onFlank(v)) continue;
      if (v.mat == Glass) { lz0 = std::min(lz0, v.p.z); lz1 = std::max(lz1, v.p.z); }
      if (v.mat == Tyre && v.p.y > belt + 0.03f && v.p.y < S.H - 0.15f && v.p.x * sx < hw + 0.02f) { gaskets[side]++; gz0 = std::min(gz0, v.p.z); gz1 = std::max(gz1, v.p.z); }
    }
    std::vector<uint32_t> up(trim.v.size()); for (uint32_t k = 0; k < up.size(); k++) up[k] = k;
    auto root = [&](uint32_t a) { while (up[a] != a) a = up[a] = up[up[a]]; return a; };
    std::set<uint32_t> used;
    for (size_t k = 0; k + 2 < trim.i.size(); k += 3) { uint32_t a = trim.i[k], b = trim.i[k + 1], c = trim.i[k + 2];
      if (trim.v[a].mat != Glass || !onFlank(trim.v[a]) || !onFlank(trim.v[b]) || !onFlank(trim.v[c])) continue;
      up[root(b)] = root(a); up[root(c)] = root(a); used.insert(a); used.insert(b); used.insert(c); }
    std::set<uint32_t> comps; for (uint32_t a : used) comps.insert(root(a)); panes[side] = int(comps.size());
    CHECK(panes[side] == 4, "van: four separate side panes on side %d (%d)", side, panes[side]);
    CHECK(gaskets[side] > 60 && gz0 < lz0 && gz1 > lz1, "van: black gaskets frame the side glass on side %d (%d)", side, gaskets[side]);
  }
  float railR0 = 9, railR1 = -9; int railL = 0;
  for (const Vertex& v : trim.v) if (v.mat == Metal && std::fabs(v.p.x) > hw - 0.1f && v.p.y > belt - 0.06f && v.p.y < belt) { if (v.p.x > 0) { railR0 = std::min(railR0, v.p.z); railR1 = std::max(railR1, v.p.z); } else railL++; }
  CHECK(railR1 - railR0 > 1.2f && railL == 0, "van: sliding-door rail on the kerb side only (%.2f m, %d left)", railR1 - railR0, railL);
  int hlWrap = 0, amberSide[2] = {0, 0};
  for (const Vertex& v : trim.v) {
    if (v.mat == Glass && v.p.z < z0 + 0.3f && std::fabs(v.p.x) > 0.8f && v.p.y > 0.7f && v.p.y < 1.0f) hlWrap++;
    if (v.mat == Lamp && v.c.x > 0.25f && v.c.y > 0.1f && v.c.z < 0.05f && std::fabs(v.p.x) > hw * 0.93f && v.p.z > z0 + 0.15f && v.p.z < z0 + 0.45f) amberSide[v.p.x > 0]++;
  }
  CHECK(hlWrap > 4 && amberSide[0] > 0 && amberSide[1] > 0, "van: swept headlamps reach the corners and wrap (%d, %d %d)", hlWrap, amberSide[0], amberSide[1]);
  float tl0 = 9, tl1 = 0, stop = 0, mirror = 0; int mirrors[2] = {0, 0};
  for (const Vertex& v : brake.v) { if (std::fabs(v.p.x) > 0.78f && v.p.z > zR - 0.12f) { tl0 = std::min(tl0, v.p.y); tl1 = std::max(tl1, v.p.y); } if (std::fabs(v.p.x) < 0.35f) stop = std::max(stop, v.p.y); }
  CHECK(tl1 - tl0 > 0.18f && stop > S.H - 0.22f, "van: tall corner brake lamps (%.2f m) and high stop lamp (%.2f)", tl1 - tl0, stop);
  for (const Vertex& v : trim.v) if (std::fabs(v.p.x) > hw + 0.1f && v.p.y > belt + 0.05f) { mirrors[v.p.x > 0]++; mirror = std::max(mirror, std::fabs(v.p.x)); }
  CHECK(mirrors[0] > 20 && mirrors[1] > 20 && mirror < hw + 0.23f, "van: practical mirrors both sides, %.2f m out", mirror - hw);
  float archGap = 9; for (const Vertex& v : body.v) if (v.mat == Paint && std::fabs(v.p.x) > hw + 0.001f && v.p.y < 0.9f)
    for (int w = 0; w < 4; w += 2) { Vec3 c = wheelCentre(S, w); archGap = std::min(archGap, std::hypot(v.p.y - c.y, v.p.z - c.z) - S.wr); }
  CHECK(archGap > 0.05f && archGap < 0.12f, "van: arch flare clears the tyre by %.3f m", archGap);
  for (int w = 0; w < 4; w++) CHECK(std::fabs(wheelCentre(S, w).y - S.wr) < 1e-5f, "van: tyre contact");
  float glassMax = 0; for (size_t k = 0; k + 2 < trim.i.size(); k += 3) { const Vertex& a = trim.v[trim.i[k]]; if (a.mat != Glass || a.p.z > zR - 0.05f) continue;   // rear window is one real pane
    glassMax = std::max(glassMax, 0.5f * length(cross(trim.v[trim.i[k + 1]].p - a.p, trim.v[trim.i[k + 2]].p - a.p))); }
  CHECK(glassMax < 0.25f, "van: no one-piece side or windscreen slab (largest glass triangle %.2f m2)", glassMax);
  Vec3 blo, bhi, llo, lhi; Geo::bounds(body, blo, bhi); Geo::bounds(lod, llo, lhi);
  CHECK(std::fabs(bhi.y - lhi.y) < 0.03f && std::fabs((bhi.z - blo.z) - (lhi.z - llo.z)) < 0.05f, "van: LOD keeps the silhouette (top %.3f/%.3f, length %.3f/%.3f)", bhi.y, lhi.y, bhi.z - blo.z, lhi.z - llo.z);
  CHECK(lod.i.size() * 4 < body.i.size(), "van: LOD is light (%zu vs %zu)", lod.i.size() / 3, body.i.size() / 3);
  std::printf("  van: nose %.2f m, windscreen rake %.1f deg, panes %d/%d, rail %.2f m, mirrors %.2f m out, arch gap %.3f m, lamps %.2f m tall, glass tri max %.2f m2, lod %zu tris\n",
              noseTop, rake, panes[0], panes[1], railR1 - railR0, mirror - hw, archGap, tl1 - tl0, glassMax, lod.i.size() / 3);
}

// Level road at each car's own height, so the wheels take the same seated path as in the app.
struct LevelRoad { float groundHeight(Vec3, float hintY) const { return hintY; } };
static Frame draw(const Fleet& fl, const Pose& p, const std::vector<TrafficCar>& t, bool cockpit, float time = 0, Vec3 cam = {0, 1.6f, 0}) {
  Frame f; f.time = time; f.camera.p = cam; const LevelRoad road; drawVehicles(f, fl, p, t, cockpit, groundOf(road)); return f;
}
static int countMesh(const Frame& f, uint32_t m) { int n = 0; for (auto& i : f.dynamic) if (i.mesh == m) n++; return n; }

static void testDraw(const Fleet& fl) {
  Pose p; p.p = {10, 0.2f, -20}; p.yaw = 0.7f; p.steer = 0.2f; p.spin = 1.0f; p.pitch = 0.02f; p.roll = 0.01f;
  { Frame f = draw(fl, p, {}, true);
    CHECK(countMesh(f, fl.cabin) == 1 && countMesh(f, fl.steering) == 1 && countMesh(f, fl.extra[kNeedle]) == 1 && f.dynamic.size() == 5, "cockpit draws cabin, steering, P, 0 and the needle only (%zu)", f.dynamic.size());
    CHECK(f.dynamic[0].mesh == fl.cabin && f.dynamic[1].mesh == fl.steering, "cabin first, steering second");
    CHECK(countMesh(f, fl.body[1]) == 0 && countMesh(f, fl.wheels[1]) == 0, "no exterior player in the cockpit");
    for (auto& i : f.dynamic) CHECK(i.nearD == 0 && std::isfinite(i.p.x + i.p.y + i.p.z + i.yaw + i.pitch + i.roll), "finite cockpit instance"); }
  { Frame f = draw(fl, p, {}, false);
    CHECK(countMesh(f, fl.cabin) == 0 && countMesh(f, fl.body[1]) == 1 && countMesh(f, fl.extra[kTrim + 1]) == 1 && countMesh(f, fl.wheels[1]) == 4 && f.dynamic.size() == 6, "3rd person: body, trim, 4 wheels (%zu)", f.dynamic.size());
    for (auto& i : f.dynamic) if (i.mesh == fl.wheels[1]) {
      CHECK(std::fabs(i.p.y - 0.2f - spec(1).wr) < 1e-4f, "wheel stands on the road, axle %.4f", i.p.y);
      CHECK(std::fabs(std::fabs(i.pitch) - p.spin) < 1e-5f, "wheel spin %.3f", i.pitch);
    }
    int steered = 0; for (auto& i : f.dynamic) if (i.mesh == fl.wheels[1] && (std::fabs(i.yaw - p.yaw - p.steer) < 1e-4f || std::fabs(i.yaw - p.yaw - p.steer - PI) < 1e-4f)) steered++;
    CHECK(steered == 2, "two front wheels carry the steer angle (%d)", steered);
    setPlayerBraking(true); Frame g = draw(fl, p, {}, false); setPlayerBraking(false);
    CHECK(countMesh(g, fl.extra[kBrake + 1]) == 1 && countMesh(f, fl.extra[kBrake + 1]) == 0, "player brake lamps"); }
  { Pose h; h.p = {1e8f, 1e8f, 1e8f}; Frame f = draw(fl, h, {}, false); CHECK(f.dynamic.empty(), "hidden player is not drawn"); }
  std::vector<TrafficCar> t(4);
  for (int i = 0; i < 4; i++) { t[i].style = uint32_t(i * 2); t[i].pose.yaw = 0; t[i].pose.speed = 8; }
  t[0].pose.p = {5, 0, -10}; t[0].braking = true; t[1].pose.p = {5, 0, -30}; t[2].pose.p = {5, 0, -200}; t[3].pose.p = {5, 0, -900};
  Frame f = draw(fl, p, t, false, 1.f, {0, 1.6f, 0});
  CHECK(countMesh(f, fl.body[0]) == 1 && countMesh(f, fl.wheels[0]) == 4 && countMesh(f, fl.extra[kBrake + 0]) == 1, "near braking car: body, 4 wheels, brake lamps");
  CHECK(countMesh(f, fl.body[2]) == 1 && countMesh(f, fl.extra[kBrake + 2]) == 0, "second car near too (30 m)");
  CHECK(countMesh(f, fl.extra[kLod + 4]) == 1 && countMesh(f, fl.body[4]) == 0, "200 m car uses LOD");
  CHECK(countMesh(f, fl.extra[kLod + 6]) == 0 && countMesh(f, fl.body[6]) == 0, "900 m car culled");
  std::vector<TrafficCar> a(5); for (int i = 0; i < 5; i++) { a[i].style = 1; a[i].pose.p = {float(i) * 12.f, 0, -20}; a[i].pose.speed = 10; }
  Frame f0 = draw(fl, p, a, false, 10.f); auto tints = [&](const Frame& fr) { std::vector<Color> v; for (auto& i : fr.dynamic) if (i.mesh == fl.body[1] && length(i.p - p.p) > 1) v.push_back(i.tint); return v; };
  auto t0 = tints(f0);
  for (auto& c : a) c.pose.p.z -= 0.15f;
  a.erase(a.begin() + 1);
  Frame f1 = draw(fl, p, a, false, 10.016f); auto t1 = tints(f1);
  CHECK(t0.size() == 5 && t1.size() == 4, "tint counts %zu %zu", t0.size(), t1.size());
  bool same = t1.size() == 4 && t0.size() == 5; for (size_t k = 0; same && k < 4; k++) { const Color& x = t1[k]; const Color& y = t0[k < 1 ? 0 : k + 1]; same = x.x == y.x && x.y == y.y && x.z == y.z; }
  CHECK(same, "traffic paint is stable when the list changes");
  Frame f2 = draw(fl, p, a, false, 10.032f); auto t2 = tints(f2); bool same2 = t2.size() == t1.size(); for (size_t k = 0; same2 && k < t1.size(); k++) same2 = t1[k].x == t2[k].x && t1[k].y == t2[k].y;
  CHECK(same2, "traffic paint is stable frame to frame");
  // An independent shot can be rendered after a different camera and time.
  // The same simulated vehicles must keep the same paint on the rewind.
  for (uint32_t i=0; i<a.size(); ++i) a[i].id = 407 + i;
  auto before = tints(draw(fl, p, a, false, 8.f));
  std::reverse(a.begin(),a.end());
  auto after = tints(draw(fl, p, a, false, 1.f));
  std::reverse(after.begin(),after.end());
  CHECK(before.size()==4 && after.size()==4 &&
        std::equal(before.begin(),before.end(),after.begin(),
          [](Color x,Color y){return x.x==y.x && x.y==y.y && x.z==y.z;}),
        "traffic paint changes after an independent shot");
}

// The centre display shows the rounded speed without leading zeros, and the direction. The needle agrees with it.
static void testReadout(const Fleet& fl) {
  struct Case { float speed; const char* digits; uint32_t gear; };   // gear 0 P, 1 R, 2 D
  const Case cases[] = {{0, "0", 0}, {0.1f, "0", 0}, {-0.1f, "0", 0}, {0.2f, "1", 2}, {-2.f, "7", 1}, {13.9f, "50", 2},
                        {25.f, "90", 2}, {27.9f, "100", 2}, {57.5f, "207", 2}, {1e9f, "999", 2}, {NAN, "0", 0}};
  for (const Case& c : cases) {
    Pose p; p.p = {10, 0.2f, -20}; p.yaw = 0.7f; p.pitch = 0.05f; p.roll = 0.03f; p.speed = c.speed;
    Frame f = draw(fl, p, {}, true); std::vector<std::pair<float, uint32_t>> shown; int gear = -1, needles = 0;
    const Vec3 rt = carToWorld(p, {1, 0, 0}) - p.p;
    for (const Instance& i : f.dynamic) {
      if (i.mesh >= fl.extra[kDigit] && i.mesh < fl.extra[kDigit] + 10) shown.push_back({dot(i.p - p.p, rt), i.mesh - fl.extra[kDigit]});
      if (i.mesh >= fl.extra[kGear] && i.mesh < fl.extra[kGear] + 3) { CHECK(gear < 0, "one direction letter"); gear = int(i.mesh - fl.extra[kGear]); }
      if (i.mesh == fl.extra[kNeedle]) {
        needles++; float share = std::isfinite(c.speed) ? std::min(1.f, std::fabs(c.speed) * 3.6f / 240.f) : 0.f;
        CHECK(std::fabs(p.roll - i.roll - PI * (1.25f - 1.5f * share)) < 1e-4f, "needle at %.1f m/s: %.3f", c.speed, p.roll - i.roll);
      }
    }
    std::sort(shown.begin(), shown.end()); std::string text; for (auto& d : shown) text += char('0' + d.second);
    CHECK(text == c.digits && gear == int(c.gear) && needles == 1, "%.1f m/s reads '%s', letter %d", c.speed, text.c_str(), gear);
  }
  Pose p; p.speed = 20; Frame f = draw(fl, p, {}, false);
  for (uint32_t k = kDigit; k <= kNeedle; k++) CHECK(countMesh(f, fl.extra[k]) == 0, "no readout outside the cockpit");
}

static void testPaint() {
  for (uint32_t s = 0; s < 8; s++) {
    int whiteish = 0, silver = 0, dark = 0, N = 3000; std::set<uint32_t> distinct;
    for (int i = 0; i < N; i++) { Color c = paintColour(s, uint32_t(i)); CHECK(std::isfinite(c.x + c.y + c.z) && c.x >= 0 && c.x <= 1 && c.y >= 0 && c.y <= 1 && c.z >= 0 && c.z <= 1, "paint range");
      float l = (c.x + c.y + c.z) / 3; if (l > 0.8f) whiteish++; else if (l > 0.5f) silver++; else if (l < 0.18f) dark++; distinct.insert(uint32_t(c.x * 255) << 16 | uint32_t(c.y * 255) << 8 | uint32_t(c.z * 255));
      CHECK(paintColour(s, uint32_t(i)).x == c.x, "deterministic paint"); }
    float w = float(whiteish) / N; std::printf("  style %u (%s): white %.0f%% silver %.0f%% dark %.0f%% distinct shades %zu\n", s, spec(s).name, w * 100, 100.f * silver / N, 100.f * dark / N, distinct.size());
    if (s == 1 || s == 4 || s == 2 || s == 6) CHECK(w > 0.4f, "style %u mostly white", s);
    if (s == 2) CHECK(w > 0.75f, "vans are mostly white");
    CHECK(distinct.size() > 20, "shade variation");
  }
  int taxis = 0; for (uint32_t i = 0; i < 2000; i++) if (isTaxi(0, i)) taxis++; CHECK(taxis > 100 && taxis < 400, "occasional taxis %d", taxis);
  for (uint32_t i = 0; i < 100; i++) CHECK(!isTaxi(1, i), "LC300 style is never a taxi");
}

static void testParked(const Scene& base, const Fleet& fl) {
  std::vector<TrafficCar> parked;
  for (int i = 0; i < 120; i++) { TrafficCar c; c.style = uint32_t(i % 8); c.pose.p = {float(i % 12) * 3.1f - 10, 0, float(i / 12) * 5.5f - 40}; c.pose.yaw = (i % 3) * 1.5708f; parked.push_back(c); }
  Scene a = base, b = base; size_t before = a.objects.size();
  buildParked(a, fl, parked); size_t once = a.objects.size();
  CHECK(once - before >= parked.size() * 3 && once - before <= parked.size() * 4, "3 instances per parked car (+taxi sign): %zu for %zu cars", once - before, parked.size());
  buildParked(a, fl, parked); CHECK(a.objects.size() == once, "calling buildParked again adds nothing (%zu -> %zu)", once, a.objects.size());
  buildParked(b, fl, parked); CHECK(b.objects.size() == once, "deterministic count");
  bool same = b.objects.size() == a.objects.size(); for (size_t i = 0; same && i < once; i++) { auto& x = a.objects[i]; auto& y = b.objects[i]; same &= x.mesh == y.mesh && x.p.x == y.p.x && x.tint.x == y.tint.x && x.tint.y == y.tint.y && x.yaw == y.yaw; }
  CHECK(same, "parked instances identical across builds");
  for (size_t i = before; i < once; i++) { auto& o = a.objects[i]; CHECK(o.mesh < a.meshes.size(), "mesh id"); CHECK(o.farD > o.nearD, "band"); }
  for (float d : {5.f, 50.f, 109.9f, 110.1f, 300.f, 419.f}) { int bodyLike = 0, lod = 0; for (size_t k = before; k < once; k++) { auto& o = a.objects[k]; bool in = d >= o.nearD && d < o.farD; if (!in) continue; for (uint32_t s = 0; s < 8; s++) { if (o.mesh == fl.body[s]) bodyLike++; if (o.mesh == fl.extra[kLod + s]) lod++; } }
    CHECK(bodyLike + lod == 120, "at %.1f m every parked car draws exactly once (%d + %d)", d, bodyLike, lod); }
  std::set<uint32_t> shades; for (size_t k = before; k < once; k++) if (a.objects[k].mesh == fl.body[1]) shades.insert(uint32_t(a.objects[k].tint.x * 200));
  CHECK(shades.size() >= 2, "parked LC300 colours vary (%zu)", shades.size());
}

int main() {
  // Positive roll lowers the passenger side, as in Motion and the Metal camera.
  Pose lean;
  lean.roll = PI / 6.f;
  const Vec3 rhs = carToWorld(lean, {1, 0, 0});
  CHECK(std::fabs(rhs.y + .5f) < 1e-5f, "right-hand wheel centre follows the body, y %.3f", rhs.y);
  CHECK(std::fabs(vehview::basis(0, 0, lean.roll).x.y + .5f) < 1e-5f, "inspection view uses the same roll sign");
  Scene sc; Fleet fl; buildVehicles(sc, fl);
  testMeshes(sc, fl); testSizes(sc, fl); testBodywork(sc, fl); testCruiser(sc, fl); testVan(sc, fl); testCockpit(sc, fl); testDraw(fl); testReadout(fl); testPaint(); testParked(sc, fl);
  std::printf("check-vehicles: %d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
