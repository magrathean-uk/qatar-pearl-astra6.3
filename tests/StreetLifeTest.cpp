// StreetLife checks on the real map: templates, budgets, survey furniture at Street 201 and Abraj, boats afloat and
// clear of land and pontoons, pedestrians on walkable ground with planted feet. Portable C++26; lane: test (Linux).
#include "StreetLife.hpp"
#include "StreetLifeKit.hpp"
#include "Geo.hpp"
#include "MotionRoad.hpp"
#include "Roads.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <map>
using namespace pearl;
namespace pearl { void buildSigns(Scene&, const MapData&) {} }   // owned by the Signs worker; no-op here only
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static const Way* road(const MapData& m, int64_t id) { for (auto& w : m.ways) if (w.id == id && w.get("pearl") == "road") return &w; return nullptr; }
// nearest centreline point: lateral distance and arc length
static void nearest(const Way& w, Vec3 p, float& s, float& d, Vec3& dir) {
  d = 1e9f; float acc = 0;
  for (size_t i = 1; i < w.pts.size(); i++) {
    Vec3 a = w.pts[i - 1], b = w.pts[i]; float l = std::hypot(b.x - a.x, b.z - a.z);
    if (l < 1e-6f) continue;
    float t = std::clamp(((p.x - a.x) * (b.x - a.x) + (p.z - a.z) * (b.z - a.z)) / (l * l), 0.f, 1.f);
    float q = std::hypot(p.x - a.x - (b.x - a.x) * t, p.z - a.z - (b.z - a.z) * t);
    if (q < d) { d = q; s = acc + t * l; dir = unit(Vec3{b.x - a.x, 0, b.z - a.z}); }
    acc += l;
  }
}


// ---- optional look-dev views: STREETLIFE_PPM=<dir> writes small shaded renders of the templates and a walk cycle
struct Img { int w, h; std::vector<float> z; std::vector<unsigned char> c; };
static void drawMesh(Img& im, const Mesh& m, Vec3 at, float yaw, float pitch, Vec3 camP, float camYaw, float camPitch, float f, float scale = 1) {
  geo_detail::Rot R(yaw, pitch, 0), Rc(-camYaw, 0, 0);
  Vec3 L = unit(Vec3{0.5f, 0.8f, 0.3f});
  auto proj = [&](Vec3 p, float& sx, float& sy, float& sz) {
    Vec3 q = Rc(p - camP);  // camera space: x right, y up, -z forward
    float cy = std::cos(-camPitch), sy2 = std::sin(-camPitch);
    float y2 = q.y * cy - q.z * sy2, z2 = q.y * sy2 + q.z * cy;
    sz = -z2; if (sz < 0.05f) return false;
    sx = im.w * 0.5f + f * q.x / sz; sy = im.h * 0.5f - f * y2 / sz; return true;
  };
  for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
    Vec3 P[3]; float X[3], Y[3], Z[3]; bool ok = true;
    for (int k = 0; k < 3; k++) { const Vertex& v = m.v[m.i[i + k]]; P[k] = R(v.p * scale) + at; ok &= proj(P[k], X[k], Y[k], Z[k]); }
    if (!ok) continue;
    const Vertex& v0 = m.v[m.i[i]];
    Vec3 n = unit(cross(P[1] - P[0], P[2] - P[0]));
    float sh = 0.35f + 0.65f * std::fabs(dot(n, L));
    if (v0.mat == Glass) sh *= 0.6f;
    float area = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]);
    if (std::fabs(area) < 1e-6f) continue;
    int x0 = std::max(0, int(std::min({X[0], X[1], X[2]}))), x1 = std::min(im.w - 1, int(std::max({X[0], X[1], X[2]})) + 1);
    int y0 = std::max(0, int(std::min({Y[0], Y[1], Y[2]}))), y1 = std::min(im.h - 1, int(std::max({Y[0], Y[1], Y[2]})) + 1);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
      float px = x + 0.5f, py = y + 0.5f;
      float w0 = ((X[1] - px) * (Y[2] - py) - (X[2] - px) * (Y[1] - py)) / area, w1 = ((X[2] - px) * (Y[0] - py) - (X[0] - px) * (Y[2] - py)) / area, w2 = 1 - w0 - w1;
      if (w0 < 0 || w1 < 0 || w2 < 0) continue;
      float z = w0 * Z[0] + w1 * Z[1] + w2 * Z[2];
      size_t id = size_t(y) * im.w + x;
      if (z >= im.z[id]) continue;
      im.z[id] = z;
      Color c = (m.v[m.i[i]].c * w0 + m.v[m.i[i + 1]].c * w1 + m.v[m.i[i + 2]].c * w2) * sh;
      im.c[id * 3] = (unsigned char)std::clamp(c.x * 255.f, 0.f, 255.f); im.c[id * 3 + 1] = (unsigned char)std::clamp(c.y * 255.f, 0.f, 255.f); im.c[id * 3 + 2] = (unsigned char)std::clamp(c.z * 255.f, 0.f, 255.f);
    }
  }
}
static Img newImg(int w, int h, Color bg) { Img im{w, h, std::vector<float>(size_t(w) * h, 1e9f), std::vector<unsigned char>(size_t(w) * h * 3)}; for (size_t i = 0; i < size_t(w) * h; i++) { im.c[i * 3] = (unsigned char)(bg.x * 255); im.c[i * 3 + 1] = (unsigned char)(bg.y * 255); im.c[i * 3 + 2] = (unsigned char)(bg.z * 255); } return im; }
static void savePPM(const Img& im, const std::string& p) { FILE* f = std::fopen(p.c_str(), "wb"); if (!f) return; std::fprintf(f, "P6\n%d %d\n255\n", im.w, im.h); std::fwrite(im.c.data(), 1, im.c.size(), f); std::fclose(f); }
static void lookdev(const std::string& dir) {
  using namespace streetlife::kit;
  // boats, 3/4 view, on a water plane
  for (int t = 0; t < kBoatTypes; t++) {
    Img im = newImg(640, 360, {0.85f, 0.85f, 0.83f});
    Mesh water; { Geo g; g.quad({-40, 0, -40}, {-40, 0, 40}, {40, 0, 40}, {40, 0, -40}, {0.2f, 0.35f, 0.38f}, Water); water = g.m; }
    BoatDim d = boatDim(t);
    float dist = d.len * 1.25f;
    drawMesh(im, water, {0, 0, 0}, 0, 0, {dist * 0.7f, d.len * 0.22f, dist * 0.7f}, -0.785f, -0.2f, 420);
    drawMesh(im, boat(t, 0), {0, 0, 0}, 0.3f, 0, {dist * 0.7f, d.len * 0.22f, dist * 0.7f}, -0.785f, -0.2f, 420);
    savePPM(im, dir + "/boat" + std::to_string(t) + ".ppm");
  }
  // furniture group: hydrant, guard, bin, chain post, cone
  { Img im = newImg(640, 360, {0.85f, 0.85f, 0.83f});
    Vec3 cam{0.3f, 1.0f, 3.2f};
    drawMesh(im, hydrant(), {-0.9f, 0, 0}, 0.4f, 0, cam, 0, -0.15f, 500);
    drawMesh(im, guardU(), {-0.3f, 0, 0.2f}, 0.4f, 0, cam, 0, -0.15f, 500);
    drawMesh(im, bin(), {0.4f, 0, 0}, 0, 0, cam, 0, -0.15f, 500);
    drawMesh(im, chainPost(), {1.0f, 0, 0}, 0, 0, cam, 0, -0.15f, 500);
    drawMesh(im, cone(), {1.6f, 0, 0.3f}, 0, 0, cam, 0, -0.15f, 500);
    savePPM(im, dir + "/furniture.ppm"); }

}

int main(int argc, char** argv) {
  const char* path = argc > 1 ? argv[1] : "assets/pearl.map";
  MapData map = loadMap(path);
  Scene sc;
  auto t0 = std::chrono::steady_clock::now();
  streetlife::Stats st = streetlife::buildStats(sc, map);
  double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  std::printf("streetlife: %.0f ms, %zu meshes, %zu instances, %zu tris, %.2f MB, %zu boats on %zu pier ways (%.0f m pontoon), "
              "%zu people (%zu walking) on %zu routes, %zu props, %zu moving boats\n",
              ms, st.meshes, st.instances, st.triangles, st.bytes / 1048576.0, st.boats, st.pierWays, st.pontoonM, st.people,
              st.walkers, st.routes, st.props, st.movingBoats);
  for (auto& n : st.notes) { bool info = n.find("dropped by the walkable sweep") != std::string::npos; if (info) std::printf("note: %s\n", n.c_str()); else CHECK(false, "note: %s", n.c_str()); }
  // templates
  for (size_t i = 0; i < sc.meshes.size(); i++) {
    std::string e = Geo::validate(sc.meshes[i]);
    CHECK(e.empty(), "mesh %zu: %s", i, e.c_str());
    for (auto& v : sc.meshes[i].v) if (v.mat == Leaves || v.mat == Sign || v.mat == Facade) { CHECK(false, "mesh %zu uses an atlas material", i); break; }
  }
  for (auto& o : sc.objects) CHECK(o.mesh < sc.meshes.size(), "instance mesh id");
  CHECK(st.bytes < 30u * 1048576u, "geometry %.1f MB over 30 MB", st.bytes / 1048576.0);
  for (int t = 0; t < streetlife::kit::kBoatTypes; t++) {
    Mesh b = streetlife::kit::boat(t, 0); Vec3 lo, hi; Geo::bounds(b, lo, hi);
    auto d = streetlife::kit::boatDim(t);
    CHECK(hi.z - lo.z < d.len + 2.2f && hi.x - lo.x < d.beam + 0.6f, "boat %d bounds %.1f x %.1f", t, hi.z - lo.z, hi.x - lo.x);
    CHECK(lo.y < -0.3f && hi.y > 0.6f, "boat %d not afloat (y %.2f..%.2f)", t, lo.y, hi.y);
    std::printf("boat %d: %zu tris near, %zu mid, %zu far\n", t, b.i.size() / 3, streetlife::kit::boat(t, 1).i.size() / 3, streetlife::kit::boat(t, 2).i.size() / 3);
  }
  { size_t tri = 0; for (int p = 0; p < streetlife::kit::Far; p++) tri += streetlife::kit::personPart(3, streetlife::kit::Part(p)).i.size() / 3;
    std::printf("person parts: %zu tris (articulated, before duplicating limbs)\n", tri); }

  RoadFootprint fp(map);
  // ---- Street 201 hydrants
  const Way* s201 = road(map, 256499053);
  CHECK(s201, "street 201 missing");
  std::vector<streetlife::Prop> hyd, guard, cones;
  for (auto& p : streetlife::props()) {
    if (p.kind == streetlife::PropKind::Hydrant) hyd.push_back(p);
    if (p.kind == streetlife::PropKind::Guard) guard.push_back(p);
    if (p.kind == streetlife::PropKind::Cone) cones.push_back(p);
    CHECK(!fp.onCarriageway(p.p.x, p.p.z, p.p.y), "prop %d on carriageway at %.1f,%.1f", int(p.kind), p.p.x, p.p.z);
    CHECK(!streetlife::inBuilding(p.p.x, p.p.z), "prop %d inside a building", int(p.kind));
  }
  CHECK(hyd.size() == 2 && guard.size() == 2, "hydrants %zu guards %zu", hyd.size(), guard.size());
  if (s201 && hyd.size() == 2) {
    Vec3 h = hyd[0].p; float s = 0, d; Vec3 dir{}; nearest(*s201, h, s, d, dir);
    CHECK(d < 1e9f, "cannot project the hydrant onto Street 201");
    float hw = roadHalfWidth(*s201);
    float yRoad = wayHeight(*s201, s, wayLength(*s201));
    std::printf("hydrant 1 at %.2f,%.3f,%.2f: %.2f m from centreline (pavement %.2f..%.2f), road y %.3f, survey offset %.2f m\n", h.x, h.y, h.z, d, hw + 0.24f, hw + 2.64f, yRoad,
                std::hypot(h.x + 377.8f, h.z + 810.7f));
    CHECK(d > hw + 0.3f && d < hw + 2.64f, "hydrant 1 lateral %.2f off the pavement", d);
    CHECK(h.x < -370.9f + 0.f && (h.x - (s201->pts[2].x)) < 0, "hydrant 1 not on the west (left, northbound) side");
    CHECK(h.y > yRoad + 0.09f && h.y < yRoad + 0.16f, "hydrant 1 y %.3f vs road %.3f", h.y, yRoad);
    CHECK(std::hypot(h.x + 377.8f, h.z + 810.7f) < 2.0f, "hydrant 1 far from the survey");
    CHECK(fp.onPaved(h.x, h.z, 0), "hydrant 1 not on paved ground");
    Vec3 g = guard[0].p;
    CHECK(g.z < h.z && std::hypot(g.x - h.x, g.z - h.z) < 1.3f, "guard 1 not just beyond the hydrant (northbound)");
    Vec3 h2 = hyd[1].p;
    CHECK(std::hypot(h2.x + 315.41f, h2.z + 920.48f) < 12.f && h2.z > -920.48f, "hydrant 2 not before crossing 2 (%.1f,%.1f)", h2.x, h2.z);
  }
  size_t abrajCones = 0, loadingCones = 0;
  for (const auto& c : cones) {
    if (c.p.x < -1500.f) ++abrajCones;
    if (std::hypot(c.p.x + 392.45f, c.p.z + 769.08f) < .6f) ++loadingCones;
  }
  CHECK(abrajCones >= 10, "Abraj cones %zu", abrajCones);
  CHECK(loadingCones == 1, "west loading cone count %zu", loadingCones);
  // ---- boats
  const auto& B = streetlife::boats();
  CHECK(B.size() > 150, "only %zu boats", B.size());
  std::map<int, int> types;
  for (size_t i = 0; i < B.size(); i++) {
    const auto& b = B[i]; types[b.type]++;
    Vec3 f = forward(b.yaw), r = right(b.yaw);
    for (int a = 0; a <= 8; a++) for (int c = -1; c <= 1; c++) {
      Vec3 q = b.p + f * ((a / 8.f - 0.5f) * b.len) + r * (c * 0.5f * b.beam);
      if (!streetlife::water(q.x, q.z)) { CHECK(false, "boat %zu hull over land at %.1f,%.1f", i, q.x, q.z); a = 9; break; }
    }
    CHECK(std::fabs(b.p.y + 1.5f) < 1e-3f, "boat %zu not at sea level", i);
    for (size_t j = i + 1; j < B.size(); j++) {
      float dd = std::hypot(B[j].p.x - b.p.x, B[j].p.z - b.p.z);
      if (dd < 0.5f * (b.beam + B[j].beam)) { CHECK(false, "boats %zu and %zu overlap", i, j); break; }
    }
  }
  std::printf("boat types: 24m %d, 16m %d, 9m %d, 6.5m %d\n", types[0], types[1], types[2], types[3]);
  for (float t : {0.f, 50.f, 130.f}) for (auto& b : streetlife::movingBoats(t)) {
    CHECK(streetlife::water(b.p.x, b.p.z), "moving boat on land at t=%.0f", t);
    Vec3 f = forward(b.yaw);
    CHECK(streetlife::water(b.p.x + f.x * 5, b.p.z + f.z * 5) && streetlife::water(b.p.x - f.x * 5, b.p.z - f.z * 5), "moving boat hull on land");
  }
  {  // launches under way: no jump in place or heading, and room to swing at both ends of every lane
    auto last = streetlife::movingBoats(0);
    std::vector<int> stops(last.size(), 0); std::vector<char> still(last.size(), 0);
    float maxMove = 0, maxTurn = 0; int ashore = 0, fouled = 0;
    for (int k = 1; k <= 18000; k++) {
      auto M = streetlife::movingBoats(k * 0.05f);
      for (size_t i = 0; i < M.size(); i++) {
        const auto &b = M[i], &a = last[i];
        float move = std::hypot(b.p.x - a.p.x, b.p.z - a.p.z);
        maxMove = std::max(maxMove, move); maxTurn = std::max(maxTurn, std::fabs(std::remainder(b.yaw - a.yaw, 6.2831853f)));
        Vec3 f = forward(b.yaw) * 5;
        if (!streetlife::water(b.p.x + f.x, b.p.z + f.z) || !streetlife::water(b.p.x - f.x, b.p.z - f.z)) ashore++;
        bool stopped = move < 1e-4f;
        if (stopped && !still[i] && ++stops[i] <= 3)
          for (int q = 0; q < 72; q++) {   // the whole swinging circle, whichever way the hull turns
            Vec3 w5 = b.p + forward(q * 0.0872665f) * 5, tip = b.p + forward(q * 0.0872665f) * (0.5f * b.len);
            if (!streetlife::water(w5.x, w5.z)) ashore++;
            for (const auto& m : B) {
              Vec3 r = tip - m.p;
              if (std::fabs(dot(r, forward(m.yaw))) < 0.5f * m.len && std::fabs(dot(r, right(m.yaw))) < 0.5f * m.beam) fouled++;
            }
          }
        still[i] = stopped;
      }
      last = M;
    }
    for (size_t i = 0; i < stops.size(); i++) CHECK(stops[i] >= 3, "launch %zu stopped only %d times", i, stops[i]);
    std::printf("launches: largest step %.3f m and %.3f rad in 0.05 s, %d samples ashore, %d in a moored hull\n", maxMove, maxTurn, ashore, fouled);
    CHECK(maxMove < 0.15f && maxTurn < 0.05f, "launch jumps: %.3f m, %.3f rad", maxMove, maxTurn);
    CHECK(ashore == 0 && fouled == 0, "launch swing: %d ashore, %d in a moored hull", ashore, fouled);
  }
  // ---- people
  auto P0 = streetlife::people(10.f);
  {  // every field is a pure function of time, whatever was asked for before
    const float when[] = {10.f, 0.f, 333.3f, 47.05f, 128.6f};
    std::map<float, std::vector<streetlife::Body>> first;
    for (float t : when) first[t] = streetlife::people(t);
    auto same = [](Vec3 a, Vec3 b) { return a.x == b.x && a.y == b.y && a.z == b.z; };
    for (float t : {128.6f, 333.3f, 10.f, 47.05f, 0.f}) {
      const auto& A = first[t]; auto B2 = streetlife::people(t);
      size_t differ = A.size() == B2.size() ? 0 : 1;
      for (size_t i = 0; i < std::min(A.size(), B2.size()); i++) {
        const auto &a = A[i], &b = B2[i];
        differ += !(same(a.pelvis, b.pelvis) && same(a.sole[0], b.sole[0]) && same(a.sole[1], b.sole[1]) && a.yaw == b.yaw && a.ground == b.ground &&
                    a.walking == b.walking && a.stance[0] == b.stance[0] && a.stance[1] == b.stance[1] && a.outfit == b.outfit && a.route == b.route);
      }
      CHECK(differ == 0, "people not deterministic at t=%.2f (%zu differ)", t, differ);
    }
  }
  CHECK(P0.size() >= 40 && P0.size() <= 260, "%zu people (credible, not crowded)", P0.size());
  bool tshirt = false, onRise = false;
  const Way *slip = nullptr, *street100 = nullptr;
  for (const auto& way : map.ways) {
    if (way.id == abraj::slip) slip = &way;
    if (way.id == abraj::street100) street100 = &way;
  }
  CHECK(slip && street100, "Street 100 median missing");
  int inPlanting = 0, onWaterside = 0, beyondRail = 0;
  int bad = 0, slipBad = 0, floatBad = 0, samples = 0;
  std::vector<streetlife::Body> prev;
  // rotation gathered over each pause, up to and including the first step away: one half turn at a route end, none at a chat
  std::vector<float> turned(P0.size(), 0.f);
  int resumed = 0, turnedBack = 0, turnBad = 0;
  for (float t = 0; t < 240.f; t += 0.05f) {
    auto P = streetlife::people(t);
    for (size_t i = 0; i < P.size(); i++) {
      const auto& b = P[i];
      if (slip && street100 && b.pelvis.x > -1890 && b.pelvis.x < -1600) {
        const Vec3 edge = abraj::medianEdge(*slip, *street100, b.pelvis.x);
        const float distance = edge.z - b.pelvis.z;
        if (distance > .2f && distance < 2.9f) ++inPlanting;
        if (b.pelvis.x > -1880 && b.pelvis.x < -1736 && distance < -10.8f && distance > -16.f) {
          const Vec3 rail = abraj::lineAt(*street100, b.pelvis.x, abraj::streetHalf + 2);
          if (rail.z - b.pelvis.z < .32f) ++beyondRail;
          if (b.route >= 0) ++onWaterside;
        }
      }
      if (b.outfit == 3 && b.route >= 0 && std::fabs(b.pelvis.x + 372) < 12 && b.pelvis.z < -745 && b.pelvis.z > -815) {
        tshirt = true;
        if (b.pelvis.z < -804 && b.pelvis.z > -810 && b.ground > .38f && b.ground < .82f) onRise = true;
      }
      if (int(t * 20) % 20 == 0) {
        int why = streetlife::inBuilding(b.pelvis.x, b.pelvis.z) ? 1 : streetlife::water(b.pelvis.x, b.pelvis.z) ? 2 : fp.onCarriageway(b.pelvis.x, b.pelvis.z, b.ground + 0.5f) ? 3 : 0;
        if (why) { if (bad++ < 6) std::printf("  person %zu (route %d) at %.1f,%.1f off walkable ground (%s)\n", i, b.route, b.pelvis.x, b.pelvis.z, why == 1 ? "building" : why == 2 ? "water" : "carriageway"); }
      }
      float low = std::min(b.sole[0].y, b.sole[1].y) - b.ground;
      samples++;
      if (std::fabs(low) > 0.035f) { if (floatBad++ < 3) std::printf("  person %zu lowest sole %.3f above ground\n", i, low); }
      if (!prev.empty() && b.route >= 0 && !prev[i].walking) {
        turned[i] += std::fabs(std::remainder(b.yaw - prev[i].yaw, 2 * 3.14159265f));
        if (b.walking) {
          resumed++;
          if (turned[i] > 2.4f) turnedBack++;
          if (turned[i] > 4.7f && turnBad++ < 3) std::printf("  person %zu (route %d) turned %.0f degrees in one pause at t=%.2f\n", i, b.route, turned[i] * 57.29578f, t);
          turned[i] = 0;
        }
      }
      if (!prev.empty() && b.walking && prev[i].walking)
        for (int k = 0; k < 2; k++)
          if (b.stance[k] && prev[i].stance[k]) {
            float slip = std::hypot(b.sole[k].x - prev[i].sole[k].x, b.sole[k].z - prev[i].sole[k].z) / 0.05f;
            if (slip > 0.45f) slipBad++;
          }
    }
    prev = P;
  }
  std::printf("people: %d off-ground, %d sole errors, %d slipping stance samples of %d\n", bad, floatBad, slipBad, samples);
  CHECK(bad == 0, "%d people off walkable ground", bad);
  CHECK(floatBad == 0, "%d floating or sunk feet", floatBad);
  CHECK(slipBad < samples / 40, "feet slide: %d", slipBad);
  std::printf("pauses: %d walkers set off again, %d after a turn, %d turned twice or snapped round\n", resumed, turnedBack, turnBad);
  CHECK(turnedBack > 0 && turnBad == 0, "%d of %d route-end turns repeat or snap round", turnBad, turnedBack);
  CHECK(tshirt, "no white T-shirt stroller on the right park path at Street 201");
  CHECK(onRise, "the Street 201 walker never climbed the raised garden path");
  CHECK(inPlanting == 0, "%d pedestrian samples inside the Street 100 planting", inPlanting);
  CHECK(onWaterside > 1200, "Street 100 footway empty (%d pedestrian samples)", onWaterside);
  CHECK(!beyondRail, "%d pedestrian samples touch or cross the waterside rail", beyondRail);
  {  // full cycles at 20 Hz: nobody jumps or spins on the spot, and talking pairs pass clear of each other
    std::vector<int> stops(P0.size(), 0); std::vector<char> inStep(P0.size(), 1), met(P0.size(), 0);
    std::vector<float> gap(P0.size(), 1e9f);
    float maxMove = 0, maxTurn = 0, corner = 0, unexplained = 0, highest = 0; int shifted = 0, slid = 0;
    auto last = streetlife::people(0);
    for (int k = 1; k <= 30000; k++) {
      auto P = streetlife::people(k * 0.05f);
      for (size_t i = 0; i < P.size(); i++) {
        const auto &b = P[i], &a = last[i];
        float mv = std::hypot(b.pelvis.x - a.pelvis.x, b.pelvis.z - a.pelvis.z), tn = std::fabs(std::remainder(b.yaw - a.yaw, 6.2831853f));
        if (a.walking && b.walking) {   // under way the line itself bends: a side step belongs to the bend, and no bend is a turn back
          corner = std::max(corner, tn); unexplained = std::max(unexplained, mv - 2 * std::sin(tn / 2));
        } else { maxMove = std::max(maxMove, mv); maxTurn = std::max(maxTurn, tn); }
        if (!a.walking && !b.walking && mv > 0.02f) {   // stepping aside or turning: on one foot at a time, never sliding on both
          shifted++; slid += b.stance[0] == b.stance[1]; highest = std::max(highest, std::fabs(b.sole[0].y - b.sole[1].y));
        }
        if (a.walking && !b.walking) stops[i]++;
        if (i + 1 == P.size() || b.route < 0 || P[i + 1].route != b.route) { inStep[i] = 0; continue; }
        const auto& c = P[i + 1];
        float d = std::hypot(b.pelvis.x - c.pelvis.x, b.pelvis.z - c.pelvis.z);
        gap[i] = std::min(gap[i], d);
        if (b.walking != c.walking) inStep[i] = 0;
        if (!b.walking && !c.walking && d < 1.f && dot(forward(b.yaw), forward(c.yaw)) < -0.5f) met[i] = 1;   // face to face, not a couple side by side
      }
      last = P;
    }
    int pairs = 0; float closest = 1e9f; int fewest = 1 << 30;
    for (size_t i = 0; i < P0.size(); i++) {
      if (P0[i].route >= 0) fewest = std::min(fewest, stops[i]);
      if (inStep[i] && met[i]) { pairs++; CHECK(stops[i] >= 4, "talking pair %zu stopped only %d times", i, stops[i]); closest = std::min(closest, gap[i]); }
    }
    std::printf("full cycles: largest step %.3f m and %.3f rad in 0.05 s, %d talking pairs no closer than %.2f m, at least %d stops each, sharpest bend %.2f rad, %.3f m step beyond it\n", maxMove, maxTurn, pairs, closest, fewest, corner, unexplained);
    std::printf("moves on the spot: %d samples, %d on both feet, highest step %.3f m\n", shifted, slid, highest);
    CHECK(shifted > 0 && slid == 0 && highest > 0.04f, "%d of %d moves on the spot slide on both feet", slid, shifted);
    CHECK(fewest >= 3, "a walker stopped only %d times: less than a full cycle sampled", fewest);
    // the widest line, 0.92 m off the route, swings 0.18 m in a step at the middle of a turn
    CHECK(maxMove < 0.2f && maxTurn < 0.25f, "walkers jump: %.3f m, %.3f rad", maxMove, maxTurn);
    CHECK(corner < 2.2f && unexplained < 0.09f, "walkers under way jump: bend %.3f rad, %.3f m beyond it", corner, unexplained);
    CHECK(pairs >= 5 && closest >= 0.55f, "%d talking pairs, closest %.2f m", pairs, closest);
  }
  // ---- frames at the keys: dynamic budget and visible triangles
  struct Key { const char* name; Vec3 p; float yaw; } keys[] = {{"key1", {-382.65f, 1.6f, -770.f}, 0.2292f}, {"key2", {-1815.4f, 1.6f, -243.8f}, 1.805f},
                                                                   {"porto-arabia", {-900.f, 1.6f, -150.f}, 0.5f}, {"qanat", {-560.f, 1.6f, -860.f}, 1.2f}};
  for (auto& k : keys) {
    Frame f; f.camera.p = k.p; f.camera.yaw = k.yaw;
    for (float t : {0.f, 37.f, 90.f}) {
      f.dynamic.clear();
      auto a0 = std::chrono::steady_clock::now();
      animateStreetLife(f, f.camera, t);
      double ams = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a0).count();
      size_t tri = 0, batches = 0; std::map<uint32_t, size_t> byMesh;
      Vec3 fw = forward(k.yaw);
      auto vis = [&](const Instance& o) {
        Vec3 d = o.p - k.p; d.y = 0; float dist = length(d);
        if (dist < o.nearD || dist >= o.farD) return;
        if (dist > 30 && dot(d, fw) < 0.2f * dist) return;
        tri += sc.meshes[o.mesh].i.size() / 3; batches++; byMesh[o.mesh] += sc.meshes[o.mesh].i.size() / 3;
      };
      for (auto& o : sc.objects) vis(o);
      size_t dynTri = 0;
      for (auto& o : f.dynamic) { CHECK(o.mesh < sc.meshes.size(), "dynamic mesh id"); dynTri += sc.meshes[o.mesh].i.size() / 3; }
      tri += dynTri;
      if (t == 0) std::printf("%s: %zu dynamic instances (%zu tris), ~%zu visible tris, %zu static batches, animate %.2f ms\n", k.name, f.dynamic.size(), dynTri, tri, batches, ams);
      if (t == 0 && tri > 60000) { std::vector<std::pair<size_t, uint32_t>> v; for (auto& [m, n] : byMesh) v.push_back({n, m}); std::sort(v.rbegin(), v.rend());
        for (size_t i = 0; i < std::min<size_t>(5, v.size()); i++) std::printf("    mesh %u: %zu tris\n", v[i].second, v[i].first); }
      CHECK(tri < 100000, "%s t=%.0f: %zu visible triangles", k.name, t, tri);
      CHECK(f.dynamic.size() < 1500, "%s: %zu dynamic instances", k.name, f.dynamic.size());
    }
  }
  if (const char* dir = std::getenv("STREETLIFE_PPM")) {
    lookdev(dir);
    // walk cycle strip: render the dynamic instances of the T-shirt stroller over one stride, side on
    auto P = streetlife::people(0);
    for (int o = 0; o < streetlife::kit::kOutfits; o++) {
      Img im = newImg(900, 320, {0.85f, 0.85f, 0.83f});
      // find a walker of this outfit
      int idx = -1; for (size_t i = 0; i < P.size(); i++) if (P[i].outfit == o && P[i].route >= 0) { idx = int(i); break; }
      if (idx < 0) continue;
      for (int k = 0; k < 5; k++) {
        float t = 20.f + k * 0.2f;
        auto Q = streetlife::people(t);
        const auto& b = Q[idx];
        Frame f; f.camera.p = b.pelvis + Vec3{0, 0, 0};
        animateStreetLife(f, f.camera, t);
        for (auto& in : f.dynamic) {
          if (std::hypot(in.p.x - b.pelvis.x, in.p.z - b.pelvis.z) > 1.2f) continue;
          Vec3 rel = in.p - Vec3{b.pelvis.x, b.ground, b.pelvis.z};
          // re-orient so the walker faces screen right, offset per frame
          float c = std::cos(-b.yaw + 1.5708f), s = std::sin(-b.yaw + 1.5708f);
          Vec3 r2{rel.x * c - rel.z * s, rel.y, rel.x * s + rel.z * c};
          drawMesh(im, sc.meshes[in.mesh], r2 + Vec3{-3.f + k * 1.5f, 0, 0}, in.yaw - b.yaw + 1.5708f, in.pitch, {0, 0.95f, 5.5f}, 0, 0, 560, in.scale.x);
        }
      }
      savePPM(im, std::string(dir) + "/walk" + std::to_string(o) + ".ppm");
    }
  }
  if (fails) { std::printf("streetlife: %d failures\n", fails); return 1; }
  std::printf("streetlife: all checks passed\n");
  return 0;
}
