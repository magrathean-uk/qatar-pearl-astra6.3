// Cockpit checks (src/VehiclesCockpit.inl): mesh validity and budget, sight lines at 54 and 50 degrees vertical from
// kEye straight, depressed and looking round, A-pillar to roof joins, and the three mirror faces' UV tags (docs/CONTRACT.md).
// Portable C++23. Optional argument: directory for PPM previews.
#include "../src/Vehicles.hpp"
#include "../src/VehiclesView.hpp"
#include <cstdio>
#include <string>
using namespace pearl;
using namespace pearl::vehicles;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static const float PI = 3.14159265358979f;

static void validMesh(const Mesh& m, const char* name, size_t maxTris) {
  size_t bad = 0, inverted = 0;
  for (const Vertex& q : m.v) if (!std::isfinite(q.p.x + q.p.y + q.p.z + q.n.x + q.n.y + q.n.z + q.u + q.v + q.c.x + q.c.y + q.c.z) || std::fabs(length(q.n) - 1) > 1e-3f || q.mat >= Count) bad++;
  for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
    uint32_t a = m.i[k], b = m.i[k + 1], c = m.i[k + 2];
    if (a >= m.v.size() || b >= m.v.size() || c >= m.v.size()) { bad++; continue; }
    Vec3 g = cross(m.v[b].p - m.v[a].p, m.v[c].p - m.v[a].p); float l = length(g); if (l < 1e-9f) { bad++; continue; }
    if (dot(g / l, m.v[a].n + m.v[b].n + m.v[c].n) <= 0) inverted++;
  }
  size_t tris = m.i.size() / 3;
  std::printf("  %s: %zu vertices, %zu triangles, %zu wound against normals\n", name, m.v.size(), tris, inverted);
  CHECK(bad == 0 && m.i.size() % 3 == 0, "%s: %zu bad vertices/triangles", name, bad);
  CHECK(inverted * 100 <= tris, "%s: %zu inverted of %zu", name, inverted, tris);
  CHECK(tris <= maxTris, "%s: %zu triangles over budget %zu", name, tris, maxTris);
}

struct View { vehview::Image im; float tv, th; };
static View renderCabin(const Scene& sc, const Fleet& fl, float vfovDeg, float yaw, float pitch, int W = 320, int H = 180, bool sky = false) {
  View v{vehview::Image(W, H), std::tan(vfovDeg * PI / 360.f), 0}; v.th = v.tv * float(W) / H;
  Camera cam; cam.p = kEye; cam.fov = vfovDeg * PI / 180.f; cam.yaw = yaw; cam.pitch = pitch;
  if (sky) { v.im.sky({}); vehview::ground(v.im, cam, float(W) / H); }
  Instance cab; cab.mesh = fl.cabin;
  Instance st; st.mesh = fl.steering; st.p = carToWorld(Pose{}, {-0.45f, 1.18f, -0.44f}); st.pitch = -0.436f;
  vehview::draw(v.im, sc.meshes[fl.cabin], cab, cam, float(W) / H, 0);
  vehview::draw(v.im, sc.meshes[fl.steering], st, cam, float(W) / H, 1);
  return v;
}

static void sightLines(const Scene& sc, const Fleet& fl) {
  for (float fov : {54.f, 50.f}) {
    View v = renderCabin(sc, fl, fov, 0, 0); const int W = v.im.w, H = v.im.h;
    auto obj = [&](int x, int y) { return v.im.obj[size_t(y) * W + x]; };
    auto mat = [&](int x, int y) { return int(v.im.mat[size_t(y) * W + x]); };
    // the road: nothing but the left A-pillar wedge above the hood lip line (18 degrees down)
    int lip = int((0.5f + std::tan(17.5f * PI / 180.f) / (2 * v.tv)) * H), blocked = 0, wedge = 0;
    for (int y = 0; y < lip; y++) for (int x = 0; x < W; x++) if (obj(x, y) >= 0) { if (x < int(0.17f * W)) wedge++; else blocked++; }
    CHECK(blocked == 0, "%.0f deg: %d cabin pixels over the road", fov, blocked);
    CHECK(wedge > 0, "%.0f deg: left A-pillar wedge missing", fov);
    // hood: a paint band narrower than the frame, with dark dash under it across the full width
    int y0 = -1, y1 = -1, hx0 = W, hx1 = -1;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (obj(x, y) == 0 && mat(x, y) == Paint) { if (y0 < 0) y0 = y; y1 = y; hx0 = std::min(hx0, x); hx1 = std::max(hx1, x); }
    float hoodTop = float(y0) / H, hoodW = float(hx1 - hx0) / W;
    std::printf("  %.0f deg: hood band rows %.3f-%.3f, columns %.3f-%.3f\n", fov, hoodTop, float(y1) / H, float(hx0) / W, float(hx1) / W);
    CHECK(y0 > 0 && hoodW > 0.35f && hoodW < 0.80f, "%.0f deg: hood band width %.3f", fov, hoodW);
    CHECK(hx0 > int(0.15f * W) && hx1 < int(0.97f * W), "%.0f deg: hood band sits inside the frame (%d..%d)", fov, hx0, hx1);
    int dashRow = int(0.97f * H), dash = 0; for (int x = 0; x < W; x++) if (obj(x, dashRow) >= 0) dash++;
    CHECK(dash > int(0.97f * W), "%.0f deg: dash spans the bottom of the frame (%d/%d)", fov, dash, W);
    // the wheel crest just breaks the lower edge, left of centre
    int top = H, cx = 0, n = 0; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (obj(x, y) == 1) { top = std::min(top, y); cx += x; n++; }
    std::printf("  %.0f deg: wheel crest at %.3f, %d px, centre column %.3f\n", fov, float(top) / H, n, n ? float(cx) / n / W : -1.f);
    CHECK(n > 15 && top > int(0.90f * H), "%.0f deg: wheel crest %d (%d px)", fov, top, n);
    CHECK(n == 0 || (float(cx) / n / W > 0.30f && float(cx) / n / W < 0.50f), "%.0f deg: wheel left of centre", fov);
  }
  // looking down at the instruments and display; looking round
  { View v = renderCabin(sc, fl, 54, 0, -0.45f); int glass = 0, lamp = 0, wheel = 0;
    for (size_t i = 0; i < v.im.obj.size(); i++) { if (v.im.mat[i] == Glass) glass++; if (v.im.mat[i] == Lamp) lamp++; if (v.im.obj[i] == 1) wheel++; }
    std::printf("  depressed: %d glass, %d lit, %d wheel px\n", glass, lamp, wheel);
    CHECK(glass > 400 && lamp > 40 && wheel > 1500, "depressed view shows instruments, display and wheel"); }
  for (float yaw : {-PI / 2, PI / 2, PI}) {
    View v = renderCabin(sc, fl, 54, yaw, 0); int n = 0; for (int o : v.im.obj) if (o >= 0) n++;
    CHECK(n > v.im.w * v.im.h / 20, "cabin when looking round (yaw %.2f): %d px", yaw, n);
    CHECK(n < v.im.w * v.im.h * 17 / 20, "window open when looking round (yaw %.2f): %d px", yaw, n);
  }
}

// Speed readout in the ordinary forward view: every digit and the letter whole, inside the picture, hidden by nothing.
static void readout(const Scene& sc, const Fleet& fl) {
  Pose p; p.speed = 128 / 3.6f;
  for (float fov : {54.f, 50.f}) {
    const int W = 1280, H = 720; Frame f; f.camera.p = kEye; f.camera.fov = fov * PI / 180.f;
    drawVehicles(f, fl, p, {}, true, WheelGround{});
    vehview::Image all(W, H);
    for (size_t k = 0; k < f.dynamic.size(); k++) vehview::draw(all, sc.meshes[f.dynamic[k].mesh], f.dynamic[k], f.camera, float(W) / H, int(k));
    int cells = 0;
    for (size_t k = 0; k < f.dynamic.size(); k++) {
      const uint32_t m = f.dynamic[k].mesh; if (m < fl.extra[kDigit] || m >= fl.extra[kGear] + 3) continue;
      vehview::Image one(W, H); vehview::draw(one, sc.meshes[m], f.dynamic[k], f.camera, float(W) / H, int(k));
      int alone = 0, seen = 0, y0 = H, y1 = -1;
      for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t i = size_t(y) * W + x; if (one.obj[i] != int(k)) continue; alone++; seen += all.obj[i] == int(k); y0 = std::min(y0, y); y1 = std::max(y1, y); }
      cells++;
      CHECK(alone > 40 && seen == alone, "%.0f deg: readout cell %d shows %d of %d px", fov, cells, seen, alone);
      CHECK(y1 < H - 4 && float(y1 - y0 + 1) / H > 0.032f, "%.0f deg: readout cell %d rows %d-%d of %d", fov, cells, y0, y1, H);
      CHECK(y0 > int(0.89f * H), "%.0f deg: readout cell %d rises to row %d, into the road view", fov, cells, y0);
    }
    CHECK(cells == 4, "%.0f deg: three digits and the letter (%d)", fov, cells);
  }
}

static void pillarsMeetRoof(const Mesh& m) {
  for (float sx : {-1.f, 1.f}) {
    Vec3 top{sx * 0.82f, 1.915f, -0.14f}, foot{sx * 0.95f, 1.335f, -0.69f}; float dRoof = 1e9f, dFoot = 1e9f;
    for (const Vertex& v : m.v) {
      if ((v.mat == Cloth || v.mat == Interior) && v.p.y > 1.89f && std::fabs(v.p.x - top.x) < 0.25f && length(v.p - top) > 0.08f) dRoof = std::min(dRoof, length(v.p - top));
      if (v.mat == Interior && std::fabs(v.p.x) > 0.85f && v.p.y < 1.36f && v.p.y > 1.25f && v.p.z < -0.55f) dFoot = std::min(dFoot, length(v.p - foot));
    }
    CHECK(dRoof < 0.13f, "A-pillar %+.0f top meets the roof (%.3f m)", sx, dRoof);
    CHECK(dFoot < 0.06f, "A-pillar %+.0f foot meets the dash corner (%.3f m)", sx, dFoot);
  }
}

// Mirror tags: Chrome U in [2048,2049] left door, [2050,2051] right door, [2052,2053] rear view; V 0 top to 1 bottom;
// U grows to the right as seen from the seat; faces point at the driver; rounded, not rectangular, silhouettes.
static void mirrorTags(const Mesh& m) {
  struct Face { float u0; int tris = 0; double uvArea = 0; Vec3 c{}; int nv = 0; Vec3 n{}; bool facing = true, inRange = true, rightward = true, sameFace = true; float vmin = 9, vmax = -9; };
  Face f[3] = {{2048}, {2050}, {2052}};
  auto which = [](float u) { return u >= 2048.f && u <= 2049.f ? 0 : u >= 2050.f && u <= 2051.f ? 1 : u >= 2052.f && u <= 2053.f ? 2 : -1; };
  size_t stray = 0;
  for (const Vertex& v : m.v) if (v.u >= 1000.f && (v.mat != Chrome || which(v.u) < 0)) stray++;
  CHECK(stray == 0, "%zu vertices with a reserved U that are not tagged mirror chrome", stray);
  for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
    const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
    int wa = which(a.u), wb = which(b.u), wc = which(c.u);
    if (wa < 0 && wb < 0 && wc < 0) continue;
    if (wa != wb || wb != wc || a.mat != Chrome) { f[std::max(wa, std::max(wb, wc))].sameFace = false; continue; }
    Face& F = f[wa]; F.tris++;
    F.uvArea += 0.5 * std::fabs((b.u - a.u) * (c.v - a.v) - (b.v - a.v) * (c.u - a.u));
    Vec3 n = cross(b.p - a.p, c.p - a.p); Vec3 mid = (a.p + b.p + c.p) / 3.f;
    if (dot(n, kEye - mid) <= 0 || dot(a.n, kEye - a.p) <= 0) F.facing = false;
    for (const Vertex* q : {&a, &b, &c}) { F.c += q->p; F.nv++; F.vmin = std::min(F.vmin, q->v); F.vmax = std::max(F.vmax, q->v); if (q->v < 0 || q->v > 1) F.inRange = false; }
    F.n += n;
  }
  const char* names[3] = {"left door", "right door", "rear view"};
  for (int i = 0; i < 3; i++) {   // U grows towards the viewer's right in the face plane: regression of U on that axis
    Vec3 R = unit(cross(-unit(f[i].n), Vec3{0, 1, 0})); double sx = 0, su = 0, sxx = 0, suu = 0, sxu = 0, k = 0;
    for (const Vertex& v : m.v) if (which(v.u) == i) { double x = dot(v.p, R), u = v.u; sx += x; su += u; sxx += x * x; suu += u * u; sxu += x * u; k++; }
    double cov = sxu / std::max(1.0, k) - sx * su / std::max(1.0, k * k), r = cov / std::sqrt(std::max(1e-12, (sxx / k - sx * sx / (k * k)) * (suu / k - su * su / (k * k))));
    f[i].rightward = k > 0 && r > 0.97;
    std::printf("  mirror %d: U against seat-right correlation %.3f\n", i, r);
  }
  for (int i = 0; i < 3; i++) {
    Face& F = f[i]; Vec3 c = F.nv ? F.c / float(F.nv) : Vec3{};
    std::printf("  mirror %s: %d triangles, UV area %.3f, V %.2f-%.2f, centre (%.2f %.2f %.2f)\n", names[i], F.tris, F.uvArea, F.vmin, F.vmax, c.x, c.y, c.z);
    CHECK(F.tris >= 40, "%s mirror face tagged (%d)", names[i], F.tris);
    CHECK(F.sameFace, "%s mirror: a triangle mixes tagged and untagged vertices", names[i]);
    CHECK(F.facing, "%s mirror faces the driver", names[i]);
    CHECK(F.inRange && F.vmin < 0.1f && F.vmax > 0.9f, "%s mirror V spans 0..1 top to bottom", names[i]);
    CHECK(F.rightward, "%s mirror U grows left to right as seen from the seat", names[i]);
    CHECK(F.uvArea > 0.6 && F.uvArea < 0.93, "%s mirror silhouette is rounded, not a rectangle (UV area %.3f)", names[i], F.uvArea);
  }
  Vec3 cl = f[0].c / float(std::max(1, f[0].nv)), cr = f[1].c / float(std::max(1, f[1].nv)), cc = f[2].c / float(std::max(1, f[2].nv));
  CHECK(cl.x < -1.0f && cr.x > 1.0f && std::fabs(cc.x) < 0.2f && cc.y > 1.85f, "mirror faces on the correct sides");
  // the cabin top: top-of-face V is 0 (higher vertices carry smaller V)
  for (int i = 0; i < 3; i++) {
    float vTop = 0, vBot = 0, yTop = -9, yBot = 9;
    for (const Vertex& v : m.v) if (which(v.u) == i) { if (v.p.y > yTop) { yTop = v.p.y; vTop = v.v; } if (v.p.y < yBot) { yBot = v.p.y; vBot = v.v; } }
    CHECK(vTop < vBot, "%s mirror V runs top to bottom", names[i]);
  }
}

int main(int argc, char** argv) {
  Scene sc; Fleet fl; buildVehicles(sc, fl);
  const Mesh& cab = sc.meshes[fl.cabin]; const Mesh& wheel = sc.meshes[fl.steering];
  validMesh(cab, "cabin", 45000); validMesh(wheel, "steering wheel", 9000);
  for (const Vertex& v : wheel.v) if (v.u >= 2.f && v.u < 3.f && (v.mat == Leaves || v.mat == Sign)) { CHECK(false, "atlas UV on the wheel"); break; }
  for (const Vertex& v : cab.v) if ((v.mat == Leaves || v.mat == Sign || v.mat == Facade)) { CHECK(false, "atlas material in the cabin"); break; }
  sightLines(sc, fl); readout(sc, fl); pillarsMeetRoof(cab); mirrorTags(cab);
  if (argc > 1) {
    std::string dir = argv[1];
    struct Shot { const char* name; float fov, yaw, pitch; } shots[] = {{"front54", 54, 0, 0}, {"front50", 50, 0, 0}, {"down", 54, 0, -0.45f},
      {"left", 54, -1.2f, -0.05f}, {"right", 54, 1.5708f, 0.05f}, {"right-up", 54, 1.2f, 0.35f}, {"rear", 54, 3.14159f, 0}, {"mirror", 30, -0.95f, -0.12f}};
    for (const Shot& s : shots) { View v = renderCabin(sc, fl, s.fov, s.yaw, s.pitch, 1280, 720, true); v.im.save(dir + "/cabin-" + s.name + ".ppm"); }
  }
  std::printf("cabin: %d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
