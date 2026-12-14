// Twin Abraj booth checks: template shape, materials, normals, footprint, budgets, determinism and handedness against the
// driver on way 618291767. Build: tests/check-bluebooth.sh (defines BLUEBOOTH_HOOKED once SignsModels.cpp includes the header).
#include "AbrajApron.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "Signs.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <utility>
namespace pearl::signs { namespace {
#include "BlueBooth.hpp"
} }
using namespace pearl;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static Mesh make(bool left) { Geo g; signs::booth(g, left); return g.m; }
static bool near(Color a, Color b) { return std::fabs(a.x - b.x) + std::fabs(a.y - b.y) + std::fabs(a.z - b.z) < 1e-4f; }
struct Centroids { Vec3 glass, door; int ng = 0, nd = 0; };
static Centroids centroids(const Mesh& m) {
  Centroids c;
  for (const Vertex& v : m.v) {
    if (v.mat == Glass) { c.glass += v.p; c.ng++; }
    if (v.mat == Sign && near(v.c, signs::bluebooth::kDoor)) { c.door += v.p; c.nd++; }
  }
  if (c.ng) c.glass = c.glass / float(c.ng);
  if (c.nd) c.door = c.door / float(c.nd);
  return c;
}
static Vec3 toWorld(Vec3 l, float yaw) { float c = std::cos(yaw), s = std::sin(yaw); return {l.x * c - l.z * s, l.y, l.x * s + l.z * c}; }

static void templateChecks(bool left) {
  const char* k = left ? "booth_L" : "booth_R";
  Mesh m = make(left), again = make(left);
  std::string err = Geo::validate(m); CHECK(err.empty(), "%s: %s", k, err.c_str());
  size_t tris = m.i.size() / 3;
  CHECK(tris < 1400, "%s has %zu triangles", k, tris);
  CHECK(again.v.size() == m.v.size() && again.i == m.i && !std::memcmp(again.v.data(), m.v.data(), m.v.size() * sizeof(Vertex)), "%s not deterministic", k);
  float maxY = 0, lipMin = 1e9f, lipMax = 0, bodyR = 0, roofR = 0, stoneTop = 0; size_t badN = 0, badWind = 0, badMat = 0, sill = 0, glassBright = 0;
  for (const Vertex& v : m.v) {
    float r = std::hypot(v.p.x, v.p.z);
    maxY = std::max(maxY, v.p.y);
    if (v.p.y < 3.1f) bodyR = std::max(bodyR, r); else roofR = std::max(roofR, r);
    if (std::fabs(length(v.n) - 1) > 1e-3f) badN++;
    CHECK(v.mat != Sign || v.u < 2.f, "%s: kiosk panel samples an atlas face", k);
    if (v.mat != Stone && v.mat != Sign && v.mat != Glass && v.mat != Metal && v.mat != Chrome && v.mat != Lamp) badMat++;
    if (v.mat == Stone) stoneTop = std::max(stoneTop, v.p.y);
    if (v.mat == Glass && v.c.x + v.c.y + v.c.z > .2f) glassBright++;
    // the old floating window sill: ochre on an upward or outward face below the fascia, other than the upright corner fin
    if (v.mat == Sign && near(v.c, signs::bluebooth::kOchre) && v.p.y < 3.0f && v.n.y > .5f) sill++;
    if (v.mat == Sign && (near(v.c, signs::bluebooth::kOchre) || near(v.c, signs::bluebooth::kOchre * .965f)) && v.p.y > 3.f && std::fabs(v.n.y) < .1f && r > 1.3f) {
      // outer fascia band: track the lip (top) heights
      if (v.p.y > 3.5f) { lipMin = std::min(lipMin, v.p.y); lipMax = std::max(lipMax, v.p.y); }
    }
  }
  for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
    const Vertex &a = m.v[m.i[t]], &b = m.v[m.i[t + 1]], &c = m.v[m.i[t + 2]];
    Vec3 f = cross(b.p - a.p, c.p - a.p);
    if (length(f) > 1e-9f && dot(f, a.n + b.n + c.n) <= 0) badWind++;
  }
  CHECK(badN == 0, "%s: %zu non-unit normals", k, badN);
  CHECK(badWind == 0, "%s: %zu triangles wound against their normals", k, badWind);
  CHECK(badMat == 0, "%s: %zu vertices outside Stone/Sign/Glass/Metal/Chrome/Lamp", k, badMat);
  CHECK(sill == 0, "%s: %zu ochre sill vertices below the fascia", k, sill);
  CHECK(glassBright == 0, "%s: glazing should read dark", k);
  CHECK(std::fabs(stoneTop - .22f) < .005f, "%s: granite plinth top %.3f, want 0.22", k, stoneTop);
  CHECK(bodyR <= 1.56f, "%s: body or plinth reaches %.3f m radial", k, bodyR);
  CHECK(roofR <= 1.75f, "%s: roof reaches %.3f m radial", k, roofR);
  CHECK(maxY > 4.10f && maxY <= 4.2001f, "%s: crown sail top %.3f, want up to 4.20", k, maxY);
  CHECK(lipMin > 3.53f && lipMin < 3.58f && lipMax > 3.82f && lipMax < 3.87f, "%s: fascia lip %.3f..%.3f, want 3.55..3.85", k, lipMin, lipMax);
  Centroids c = centroids(m);
  float e = left ? -1.f : 1.f;
  CHECK(c.ng > 0 && c.nd > 0, "%s: glazing %d / door %d vertices", k, c.ng, c.nd);
  CHECK(c.glass.x * e > .5f, "%s: glazing centroid x %.2f not at the approach end", k, c.glass.x);
  CHECK(c.door.x * e < -.3f && c.door.z > .5f, "%s: door centroid %.2f,%.2f not on the road side at the far end", k, c.door.x, c.door.z);
  std::printf("%s: %zu tris, %zu verts, top %.3f, lip %.3f..%.3f, body r %.3f, roof r %.3f, plinth %.3f, glass x %.2f, door x %.2f z %.2f\n",
              k, tris, m.v.size(), maxY, lipMin, lipMax, bodyR, roofR, stoneTop, c.glass.x, c.door.x, c.door.z);
}

int main(int argc, char** argv) {
  templateChecks(true); templateChecks(false);
  Mesh L = make(true), R = make(false);
  CHECK(L.i.size() == R.i.size(), "twin booths should share a budget (%zu vs %zu)", L.i.size() / 3, R.i.size() / 3);
#ifdef BLUEBOOTH_HOOKED
  for (bool left : {true, false}) {
    Mesh t = signs::makeTemplate(left ? "booth_L" : "booth_R"), d = make(left);
    CHECK(t.v.size() == d.v.size() && t.i == d.i && !std::memcmp(t.v.data(), d.v.data(), d.v.size() * sizeof(Vertex)), "makeTemplate %s is not the BlueBooth mesh", left ? "booth_L" : "booth_R");
  }
#endif
  // ---- world handedness on the real map
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  const Way* way = nullptr;
  for (const Way& w : map.ways) if (w.id == 618291767 && w.get("pearl") == "road") way = &w;
  CHECK(way && way->pts.size() >= 2, "way 618291767 missing");
  std::vector<signs::Placement> plan = signs::planSigns(map);
  int seen = 0, downL = 0, downR = 0, upL = 0; const abrajapron::Frame af = abrajapron::frame(map); float downYaw = 1e9f, upYaw = -1e9f;
  CHECK(af.ok, "AbrajApron frame missing");
  for (const signs::Placement& p : plan) {
    if (p.key != "booth_L" && p.key != "booth_R" ) continue;
    seen++;
    if (!way) continue;
    // nearest segment and its direction of travel (extractor already reversed oneway=-1)
    float best = 1e30f; Vec3 dir, foot;
    for (size_t i = 1; i < way->pts.size(); i++) {
      Vec3 a = way->pts[i - 1], b = way->pts[i]; Vec3 ab{b.x - a.x, 0, b.z - a.z}; float l2 = dot(ab, ab); if (l2 <= 0) continue;
      float f = std::clamp(((p.p.x - a.x) * ab.x + (p.p.z - a.z) * ab.z) / l2, 0.f, 1.f);
      Vec3 q{a.x + ab.x * f, 0, a.z + ab.z * f}; float d = std::hypot(p.p.x - q.x, p.p.z - q.z);
      if (d < best) { best = d; dir = unit(ab); foot = q; }
    }
    bool left = p.key == "booth_L";
    Centroids c = centroids(make(left));
    Vec3 g = toWorld(c.glass, p.yaw), d = toWorld(c.door, p.yaw), face = toWorld({0, 0, 1}, p.yaw);
    Vec3 toRoad = unit(Vec3{foot.x - p.p.x, 0, foot.z - p.p.z});
    float side = dir.x * (p.p.z - foot.z) - dir.z * (p.p.x - foot.x);   // > 0: right of travel (contract: +x east, +z south)
    CHECK(dot(face, toRoad) > .9f, "%s front does not face the carriageway (%.2f)", p.key.c_str(), dot(face, toRoad));
    CHECK(dot(g - d, dir) < -.8f, "%s glazing is not on the end the driver meets first (%.2f)", p.key.c_str(), dot(g - d, dir));
    CHECK(left == (side < 0), "%s stands on the wrong side of the travel direction (%.2f)", p.key.c_str(), side);
    // glazing the approaching driver can see: glass faces whose world normal points back up the road
    Mesh m = make(left); size_t facing = 0;
    for (const Vertex& v : m.v) if (v.mat == Glass && dot(toWorld(v.n, p.yaw), dir * -1.f) > .5f) facing++;
    CHECK(facing > 0, "%s shows no glazing to the approaching driver", p.key.c_str());
    float fs, fd; af.local(p.p, fs, fd); const bool up = fs < -10.f;   // the upstream kiosk before the arch, else the downstream pair
    (up ? upL : left ? downL : downR) += up ? left : 1;
    if (left) (up ? upYaw : downYaw) = p.yaw;
    if (up) {
      CHECK(left && std::fabs(fs + 35.f) < .01f && std::fabs(fd + 5.6f) < .01f, "upstream %s at s %.3f d %.3f, want booth_L at -35, -5.6", p.key.c_str(), fs, fd);
      CHECK(best > 5.55f && best < 5.65f, "upstream kiosk %.2f m off the centreline, want 5.6", best);
      size_t badN = 0; for (const Vertex& v : m.v) badN += std::fabs(length(toWorld(v.n, p.yaw)) - 1) > 1e-3f;
      CHECK(badN == 0, "upstream kiosk: %zu world normals not unit", badN);
    }
    std::printf("%s%s at %.1f,%.1f yaw %.3f: %.2f m off way, travel %.2f,%.2f, side %s, glass-door along %.2f, front.road %.2f, %zu facing glass verts\n",
                up ? "upstream " : "", p.key.c_str(), p.p.x, p.p.z, p.yaw, best, dir.x, dir.z, side < 0 ? "left" : "right", dot(g - d, dir), dot(face, toRoad), facing);
  }
  CHECK(seen == 3, "want the twin booths plus the upstream kiosk, saw %d", seen);
  CHECK(downL == 1 && downR == 1 && upL == 1, "downstream L %d R %d, upstream L %d: want exactly one each", downL, downR, upL);
  CHECK(std::fabs(std::remainder(upYaw - downYaw, 6.2831853f)) < 1e-5f, "upstream kiosk yaw %.5f differs from booth_L %.5f", upYaw, downYaw);
  if (way) std::printf("way 618291767 oneway=%s, %zu points\n", way->get("oneway").c_str(), way->pts.size());
  std::printf("%s: %d checks, %d failed\n", fails ? "FAIL" : "PASS", checks, fails);
  return fails ? 1 : 0;
}
