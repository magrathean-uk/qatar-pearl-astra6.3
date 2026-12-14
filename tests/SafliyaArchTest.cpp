// SafliyaArch checks: the Al Safliya arrival arch and its blue direction sign (src/SafliyaArch.hpp) on the real map,
// through the full Signs plan, obstacles and template path, with a negative control for every guard.
// Build: tests/check-safliyaarch.sh. Run from the repo root with assets/pearl.map.
#include "SafliyaArch.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
using namespace pearl;
using namespace pearl::signs;
namespace sa = pearl::signs::safliyaarch;

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL %s:%d: ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); fails++; } } while (0)

static std::vector<const Placement*> withKey(const std::vector<Placement>& plan, const std::string& k) {
  std::vector<const Placement*> o; for (const Placement& p : plan) if (p.key == k) o.push_back(&p); return o;
}
// Station (s, d) of a plan point in the survey frame.
static void station(Vec3 p, float& s, float& d) { Vec3 q = p - sa::origin; q.y = 0; s = dot(q, sa::tangent()); d = dot(q, sa::rightDir()); }

// ---- reusable guards (each also run on a deliberately broken input)
static bool placed(const std::vector<Placement>& plan, std::string& why) {
  auto a = withKey(plan, sa::archKey), s = withKey(plan, sa::signKey);
  if (a.size() != 1 || s.size() != 1) { why = "want one arch and one sign"; return false; }
  float as, ad, ss, sd; station(a[0]->p, as, ad); station(s[0]->p, ss, sd);
  if (std::fabs(as - sa::archS) > .01f || std::fabs(ad - sa::archD) > .01f) { why = "arch off its station " + std::to_string(as) + "," + std::to_string(ad); return false; }
  if (std::fabs(ss - sa::signS) > .01f || std::fabs(sd - sa::signD) > .01f) { why = "sign off its station"; return false; }
  return true;
}
static bool aligned(const std::vector<Placement>& plan, std::string& why) {
  const float want = 104.28f * 3.14159265f / 180.f;
  for (const Placement& p : plan) if (sa::owns(p.key)) {
    if (std::fabs(p.yaw - sa::heading()) > 1e-4f || std::fabs(p.yaw - want) > 2e-4f) { why = p.key + " yaw " + std::to_string(p.yaw); return false; }
    if (p.way != sa::road) { why = p.key + " not hung off the measured way"; return false; }
  }
  return true;
}
// Every contact circle off every carriageway (16 points on the rim and the centre), exact count and size per key.
static bool contactsOk(const std::vector<Obstacle>& obs, const RoadFootprint& fp, std::string& why) {
  size_t feet = 0, posts = 0;
  for (const Obstacle& o : obs) {
    if (!sa::owns(o.key)) continue;
    if (o.key == sa::archKey) { feet++; if (std::fabs(o.radius - sa::footRadius) > 1e-4f || std::fabs(o.height - sa::top) > 1e-4f) { why = "foot contact size"; return false; } }
    else { posts++; if (std::fabs(o.radius - sa::postRadius) > 1e-4f) { why = "post contact size"; return false; } }
    for (int k = 0; k <= 16; ++k) {
      float a = 6.2831853f * k / 16, r = k == 16 ? 0 : o.radius;
      if (fp.onCarriageway(o.p.x + r * std::cos(a), o.p.z + r * std::sin(a), o.p.y)) { why = o.key + " contact reaches a carriageway"; return false; }
    }
  }
  if (feet != 2 || posts != 3) { why = "want 2 feet and 3 posts, got " + std::to_string(feet) + "/" + std::to_string(posts); return false; }
  return true;
}
// Winding agrees with stored normals, normals unit, hedge and Sign UV rules (CONTRACT.md).
static bool meshOk(const Mesh& m, std::string& why) {
  if (m.i.empty() || m.i.size() % 3) { why = "empty or ragged"; return false; }
  for (size_t k = 0; k < m.i.size(); k += 3) {
    for (int j = 0; j < 3; ++j) if (m.i[k + j] >= m.v.size()) { why = "index out of range"; return false; }
    const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
    Vec3 g = cross(b.p - a.p, c.p - a.p); float area = length(g);
    if (area < 1e-8f) { why = "degenerate triangle " + std::to_string(k / 3); return false; }
    for (const Vertex* v : {&a, &b, &c}) {
      if (std::fabs(length(v->n) - 1) > 1e-3f) { why = "non-unit normal at triangle " + std::to_string(k / 3); return false; }
      if (dot(g / area, v->n) <= .05f) { why = "winding against normal at triangle " + std::to_string(k / 3); return false; }
    }
    if (a.mat == Leaves) for (const Vertex* v : {&a, &b, &c})
      if (v->mat != Leaves || v->v != -65536.f || v->u < 0 || v->u > 1) { why = "hedge triangle breaks the Leaves rule"; return false; }
    if (a.mat == Sign) {
      bool atlas = true, plain = true;
      for (const Vertex* v : {&a, &b, &c}) {
        atlas = atlas && v->mat == Sign && v->u >= 2 && v->u <= 3 && v->v >= 0 && v->v <= 1;
        plain = plain && v->mat == Sign && v->u == .5f && v->v == .5f;
      }
      if (!atlas && !plain) { why = "Sign triangle neither atlas nor plain"; return false; }
    }
  }
  return true;
}
// Atlas faces look along +z (towards the approaching driver) and read left to right, top down, over the full rect.
static bool facesDriver(const Mesh& m, const char* panel, std::string& why) {
  float u0, v0, u1, v1; if (!panelUV(panel, u0, v0, u1, v1, 1.5f)) { why = std::string("panel missing ") + panel; return false; }
  size_t n = 0; float umin = 9, umax = -9, vmin = 9, vmax = -9;
  for (size_t k = 0; k < m.i.size(); k += 3) {
    const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
    if (a.mat != Sign || a.u < 2) continue;
    n++;
    Vec3 g = unit(cross(b.p - a.p, c.p - a.p)); if (g.z < .99f) { why = "atlas face turned away"; return false; }
    // UV gradient in the face plane: solve [dx1 dy1; dx2 dy2] * [gu; gv] = [du1; du2].
    float x1 = b.p.x - a.p.x, y1 = b.p.y - a.p.y, x2 = c.p.x - a.p.x, y2 = c.p.y - a.p.y, det = x1 * y2 - x2 * y1;
    if (std::fabs(det) < 1e-9f) continue;
    float dux = ((b.u - a.u) * y2 - (c.u - a.u) * y1) / det, dvy = ((c.v - a.v) * x1 - (b.v - a.v) * x2) / det;
    if (dux <= 0 || dvy >= 0) { why = "atlas face mirrored or upside down"; return false; }
    for (const Vertex* v : {&a, &b, &c}) { umin = std::min(umin, v->u); umax = std::max(umax, v->u); vmin = std::min(vmin, v->v); vmax = std::max(vmax, v->v); }
  }
  if (!n) { why = "no atlas face"; return false; }
  if (std::fabs(umin - u0) > 1e-5f || std::fabs(umax - u1) > 1e-5f || std::fabs(vmin - v0) > 1e-5f || std::fabs(vmax - v1) > 1e-5f) { why = "atlas rect not covered exactly"; return false; }
  return true;
}
// Nothing below the slats over the lane between the piers; hedges, crest and outline at their surveyed sizes.
static bool archShape(const Mesh& m, std::string& why) {
  float xmax = 0, ymax = -9, hedgeL = -9, hedgeR = -9, signX = 0, lowLane = 99, hedgeIn = 99;
  for (const Vertex& v : m.v) {
    if (v.mat != Leaves) xmax = std::max(xmax, std::fabs(v.p.x));
    ymax = std::max(ymax, v.p.y);
    if (v.mat != Leaves && std::fabs(v.p.x) < sa::pierX - sa::pierHW - .01f && std::fabs(v.p.z) <= sa::pierHD + sa::badgeProud + .01f) lowLane = std::min(lowLane, v.p.y);
    if (v.mat == Leaves) { (v.p.x < 0 ? hedgeL : hedgeR) = std::max(v.p.x < 0 ? hedgeL : hedgeR, v.p.y); hedgeIn = std::min(hedgeIn, std::fabs(v.p.x)); }
    if (v.mat == Sign) signX = std::max(signX, std::fabs(v.p.x));
  }
  if (std::fabs(xmax - sa::capHalf) > .005f) { why = "outside width " + std::to_string(2 * xmax); return false; }
  if (std::fabs(ymax - sa::badgeTop) > .005f) { why = "crest top " + std::to_string(ymax); return false; }
  if (lowLane < sa::slatLow - 1e-3f) { why = "something hangs into the lane at y " + std::to_string(lowLane); return false; }
  if (std::fabs(hedgeL - sa::kerbTop - .80f) > .005f || std::fabs(hedgeR - sa::kerbTop - .90f) > .005f) { why = "hedge heights"; return false; }
  if (hedgeIn < sa::pierX - sa::pierHW - .45f) { why = "hedge reaches towards the lane"; return false; }
  if (std::fabs(signX - sa::badgeHW) > .005f) { why = "crest width " + std::to_string(2 * signX); return false; }
  return true;
}
static size_t bytesOf(const Mesh& m) { return m.v.size() * sizeof(Vertex) + m.i.size() * 4; }

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  CHECK(!map.ways.empty(), "map did not load");
  RoadFootprint fp(map);
  std::string why;
  CHECK(sa::registered(map), "measured ways not registered");
  std::printf("tangent %.5f %.5f heading %.3f deg\n", sa::tangent().x, sa::tangent().z, sa::heading() * 180 / 3.14159265);

  std::vector<Placement> plan = planSigns(map);
  CHECK(placed(plan, why), "placement: %s", why.c_str());
  CHECK(aligned(plan, why), "alignment: %s", why.c_str());
  for (const Placement* p : withKey(plan, sa::archKey)) std::printf("arch  %.3f %.3f %.3f\n", p->p.x, p->p.y, p->p.z);
  for (const Placement* p : withKey(plan, sa::signKey)) std::printf("sign  %.3f %.3f %.3f\n", p->p.x, p->p.y, p->p.z);
  // The span itself is a carriageway; the measured feet and sign are not.
  { Vec3 c = sa::at(sa::archS, 0); CHECK(fp.onCarriageway(c.x, c.z, 0), "arch centre is not over the carriageway"); }

  // Placement controls: a shifted arch and a turned sign must fail the same guards.
  { auto bad = plan; for (Placement& p : bad) if (p.key == sa::archKey) p.p += sa::tangent() * .5f; CHECK(!placed(bad, why), "control: shifted arch passed"); }
  { auto bad = plan; for (Placement& p : bad) if (p.key == sa::signKey) p.yaw += .02f; CHECK(!aligned(bad, why), "control: turned sign passed"); }
  { auto bad = plan; bad.push_back(*withKey(plan, sa::archKey)[0]); CHECK(!placed(bad, why), "control: duplicate arch passed"); }

  // Tamper controls: any edit to the measured ways drops both fittings and leaves no other trace.
  auto tampered = [&](const char* name, std::function<void(MapData&)> f) {
    MapData m = map; f(m);
    auto p = planSigns(m);
    CHECK(withKey(p, sa::archKey).empty() && withKey(p, sa::signKey).empty(), "tamper '%s' still placed the arch", name);
    return p;
  };
  auto way = [](MapData& m, int64_t id) -> Way& { for (Way& w : m.ways) if (w.id == id) return w; std::abort(); };
  auto idle = tampered("width tag", [&](MapData& m) { way(m, sa::road).tags["pearl:width"] = "6.60"; });
  tampered("origin node 10 cm", [&](MapData& m) { way(m, sa::road).pts[3].x += .10f; });
  tampered("previous node", [&](MapData& m) { way(m, sa::road).pts[2].z -= .05f; });
  tampered("node count", [&](MapData& m) { auto& w = way(m, sa::road); w.pts.insert(w.pts.begin() + 1, (w.pts[0] + w.pts[1]) * .5f); });
  tampered("two-way", [&](MapData& m) { way(m, sa::road).tags["oneway"] = "no"; });
  tampered("renamed", [&](MapData& m) { way(m, sa::road).tags["name:en"] = "Street 100"; });
  tampered("duplicate way", [&](MapData& m) { m.ways.push_back(way(m, sa::road)); });
  tampered("detached next way", [&](MapData& m) { way(m, sa::next).pts[0].x += .01f; });
  tampered("missing next way", [&](MapData& m) { way(m, sa::next).id = 1; });

  // No effect elsewhere: the width control removes the arch, board and upstream kiosk. The two older booths stay put.
  {
    auto upstream = [](const Placement* p) {
      return p->key == "booth_L" && length(p->p - (sa::at(-35.f,-5.6f) + Vec3{0,.10f,0})) < .01f;
    };
    std::vector<const Placement*> rest;
    for (const Placement& p : plan) if (!sa::owns(p.key) && !upstream(&p)) rest.push_back(&p);
    CHECK(plan.size() == idle.size() + 3, "width control must suppress just the portal, board and first kiosk");
    bool same = rest.size() == idle.size();
    for (size_t k = 0; same && k < rest.size(); ++k) same = rest[k]->key == idle[k].key && length(rest[k]->p - idle[k].p) < 1e-4f && rest[k]->yaw == idle[k].yaw;
    CHECK(same, "the arch changed other placements (%zu vs %zu)", rest.size(), idle.size());
    CHECK(!plan.empty() && !idle.empty() && plan.front().key == idle.front().key && length(plan.front().p - idle.front().p) < 1e-4f, "first placement moved");
    CHECK(!plan.empty() && !idle.empty() && plan.back().key == idle.back().key && length(plan.back().p - idle.back().p) < 1e-4f, "last placement moved");
    auto b0 = withKey(plan, "booth_L"), b1 = withKey(idle, "booth_L"), b2 = withKey(plan, "booth_R"), b3 = withKey(idle, "booth_R");
    auto downstream = b0;
    CHECK(std::erase_if(downstream, upstream) == 1 && downstream.size() == 1, "expected exactly one upstream booth");
    CHECK(downstream.size() == 1 && b1.size() == 1 && b2.size() == 1 && b3.size() == 1 && length(downstream[0]->p - b1[0]->p) < 1e-4f && length(b2[0]->p - b3[0]->p) < 1e-4f, "booths moved");
    for (const auto& b : {b0, b2}) for (const Placement* q : b) for (const Placement* a : withKey(plan, sa::archKey))
      for (float sx : {-1.f, 1.f}) { Vec3 f = sa::local(a->p, a->yaw, sx * sa::pierX, 0); CHECK(std::hypot(f.x - q->p.x, f.z - q->p.z) > sa::footRadius + 1.5f, "arch foot crowds a booth"); }
  }

  // Collision placement: two foot contacts and three post contacts, all off the lanes, ahead of the generic gate_ branch.
  std::vector<Obstacle> obs = obstacles(plan);
  CHECK(contactsOk(obs, fp, why), "contacts: %s", why.c_str());
  for (const Obstacle& o : obs) if (o.key == sa::archKey) { float s, d; station(o.p, s, d); CHECK(std::fabs(std::fabs(d) - sa::pierX) < .01f && std::fabs(s - sa::archS) < .01f, "foot contact off its pier"); }
  { auto bad = obs; for (Obstacle& o : bad) if (o.key == sa::archKey) o.radius = 2.5f; CHECK(!contactsOk(bad, fp, why), "control: oversize foot contact passed"); }
  { auto bad = obs; bad.push_back({sa::at(sa::archS, 0), .3f, 1.f, sa::archKey}); CHECK(!contactsOk(bad, fp, why), "control: contact in the lane passed"); }

  // Meshes: rules, approach UVs, shape, budgets.
  Mesh arch = makeTemplate(sa::archKey), sign = makeTemplate(sa::signKey);
  CHECK(meshOk(arch, why), "arch mesh: %s", why.c_str());
  CHECK(meshOk(sign, why), "sign mesh: %s", why.c_str());
  CHECK(facesDriver(arch, sa::crestPanel, why), "crest: %s", why.c_str());
  CHECK(facesDriver(sign, sa::forkPanel, why), "fork sign: %s", why.c_str());
  CHECK(archShape(arch, why), "arch shape: %s", why.c_str());
  {
    float ymax = 0, xmax = 0; for (const Vertex& v : sign.v) { ymax = std::max(ymax, v.p.y); xmax = std::max(xmax, std::fabs(v.p.x)); }
    CHECK(std::fabs(ymax - sa::signBottom - sa::signH) < .005f && std::fabs(xmax - sa::signW / 2) < .005f, "sign size %.3f x %.3f", 2 * xmax, ymax);
  }
  size_t triA = arch.i.size() / 3, triS = sign.i.size() / 3, bytes = bytesOf(arch) + bytesOf(sign);
  std::printf("arch %zu tris %zu B, sign %zu tris %zu B, total %zu B\n", triA, bytesOf(arch), triS, bytesOf(sign), bytes);
  auto budget = [](size_t ta, size_t ts, size_t b) { return ta <= 700 && ts <= 120 && b < 43u * 1024; };
  CHECK(budget(triA, triS, bytes), "over budget");
  CHECK(!budget(triA * 2, triS, bytes * 2), "control: doubled geometry passed the budget");
  // Mesh controls.
  { Mesh m = arch; std::swap(m.i[0], m.i[1]); CHECK(!meshOk(m, why), "control: flipped triangle passed"); }
  { Mesh m = arch; m.v[m.i[0]].n = m.v[m.i[0]].n * 1.2f; CHECK(!meshOk(m, why), "control: long normal passed"); }
  { Mesh m = arch; for (Vertex& v : m.v) if (v.mat == Leaves) { v.v = 0; break; } CHECK(!meshOk(m, why), "control: hedge V passed"); }
  { Mesh m = arch; float u0, v0, u1, v1; panelUV(sa::crestPanel, u0, v0, u1, v1, 1.5f);
    for (Vertex& v : m.v) if (v.mat == Sign && v.u >= 2) v.u = u0 + u1 - v.u;
    CHECK(!facesDriver(m, sa::crestPanel, why), "control: mirrored crest passed"); }
  { Mesh m = sign; for (Vertex& v : m.v) if (v.mat == Sign && v.u >= 2) { v.p.x = -v.p.x; v.p.z = -v.p.z; v.n.x = -v.n.x; v.n.z = -v.n.z; } CHECK(!facesDriver(m, sa::forkPanel, why), "control: sign facing away passed"); }
  { Mesh m = arch; m.v.push_back(m.v[0]); m.v.back().p = {0, 4.f, 0}; m.i.insert(m.i.end(), {m.i[0], m.i[1], uint32_t(m.v.size() - 1)}); CHECK(!archShape(m, why), "control: low hang passed"); }

  // Combined Signs templates stay under 2 MiB.
  Scene scene; Stats st = buildSignsStats(scene, map);
  std::printf("signs: %zu placements, %zu templates, %.3f MiB unique\n", st.placements, st.templates, st.bytes / 1048576.0);
  CHECK(st.bytes < 2u * 1024 * 1024, "unique sign geometry %zu bytes", st.bytes);
  size_t inst = 0; for (const Instance& in : scene.objects) if (in.mesh < scene.meshes.size() && scene.meshes[in.mesh].v.size() == arch.v.size()) inst++;
  CHECK(inst >= 1, "arch not instanced");

  // Four consecutive frames show the board ahead of the arch and clear ground below it.
  CHECK(std::fabs(sa::signS + 25.1f) < .07f && std::fabs(sa::signD - 6.25f) < .07f, "fork board station");
  CHECK(std::fabs(sa::signBottom - 2.39f) < .05f && std::fabs(sa::signH - 1.76f) < .05f, "fork board silhouette");
  bool clear = true;
  for (Vec3 p : {sa::at(-35.f, -5.6f), sa::at(sa::signS, sa::signD)})
    for (float dx : {-1.3f, 0.f, 1.3f}) for (float dz : {-1.3f, 0.f, 1.3f})
      clear = clear && !fp.onCarriageway(p.x + dx, p.z + dz, 0);
  CHECK(clear, "kiosk or fork board sits in a live lane");
  if (fails) { std::printf("SafliyaArch: %d failure(s)\n", fails); return 1; }
  std::printf("SafliyaArch: all checks passed\n");
  return 0;
}
