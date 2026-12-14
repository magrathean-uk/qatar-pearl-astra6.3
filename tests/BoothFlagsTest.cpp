// BoothFlags (docs/BoothFlags.md): the Abraj arrival flags and pennant 13 m and 30 m beyond the booths on the contiguous
// 618291767 -> 615999327 reference, within 1 m, off the carriageway on paving, on the deck, clear of every sign, solid,
// barrier and rail line; nothing clamped or extrapolated without that continuation; every other placement as before.
#include "Landscape.hpp"
#include "MotionRoad.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#include <cstdio>
#include <cstring>
using namespace pearl;
namespace { int fails = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) { if (!ok) std::fprintf(stderr, "FAIL %s (%.3f, %.3f)\n", what, a, b), ++fails; }
Way* way(MapData& m, int64_t id) { for (Way& w : m.ways) if (w.id == id) return &w; return nullptr; }
float gap(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
bool post(const signs::Placement& p) { return p.key == "flagpole" || p.key == "pennant"; }
struct Chain { std::vector<Vec3> p; std::vector<float> c{0};   // the two ways end to end, station from node 0
  void local(Vec3 q, float& s, float& d) const { float best = 1e9f;
    for (size_t i = 1; i < p.size(); ++i) { Vec3 t = unit(p[i] - p[i - 1]); float l = c[i] - c[i - 1], u = std::clamp(dot(q - p[i - 1], t), 0.f, l);
      Vec3 f = p[i - 1] + t * u; if (gap(q, f) < best) best = gap(q, f), s = c[i - 1] + u, d = (q.z - f.z) * t.x - (q.x - f.x) * t.z; } }
  Vec3 at(float s, float d) const { size_t i = 1; while (i + 1 < p.size() && c[i] < s) ++i;
    Vec3 t = unit(p[i] - p[i - 1]); return p[i - 1] + t * (s - c[i - 1]) + Vec3{-t.z, 0, t.x} * d; } };
uint64_t digest(const std::vector<signs::Placement>& plan, size_t& n) {   // FNV-1a over every placement but the three posts
  uint64_t h = 1469598103934665603ull; n = 0;
  for (const auto& p : plan) { if (post(p)) continue; ++n;
    long long v[5] = {std::llround(p.p.x * 1e3), std::llround(p.p.y * 1e3), std::llround(p.p.z * 1e3), std::llround(p.yaw * 1e4), p.way};
    std::string b = p.key; b.append(reinterpret_cast<const char*>(v), sizeof v); for (unsigned char ch : b) h = (h ^ ch) * 1099511628211ull; }
  return h; }
}  // namespace
int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map"); const auto plan = signs::planSigns(map); size_t n = 0;
  std::printf("digest %zu %016llx\n", (n = 0, digest(plan, n), n), (unsigned long long)digest(plan, n));
  if (argc > 2 && !std::strcmp(argv[2], "--digest")) return 0;
  const Way *a = way(map, 618291767), *b = way(map, 615999327);
  check(a && b && a->pts.back().x == b->pts.front().x && a->pts.back().z == b->pts.front().z, "shared node 618291767 -> 615999327");
  if (fails) return 1;
  Chain ch; ch.p = a->pts; ch.p.insert(ch.p.end(), b->pts.begin() + 1, b->pts.end());
  for (size_t i = 1; i < ch.p.size(); ++i) ch.c.push_back(ch.c.back() + gap(ch.p[i], ch.p[i - 1]));
  const float La = ch.c[a->pts.size() - 1], Lb = ch.c.back() - La, hw = roadHalfWidth(*b);
  std::vector<const signs::Placement*> booth, posts; for (const auto& p : plan) (p.key.starts_with("booth_") ? booth : posts).push_back(&p);
  std::erase_if(posts, [](auto* p) { return !post(*p); });
  check(booth.size() == 3, "three kiosks including the one before the arch", double(booth.size()), 3);
  // The flag stations use only the pair flanking the far end of the arch.
  std::erase_if(booth, [](auto* p) { return p->key == "booth_L" && p->p.x < -2160.f; });
  check(booth.size() == 2 && posts.size() == 3, "two downstream booths, two flags and a pennant", double(booth.size()), double(posts.size()));
  if (fails) return 1;
  float sb, db; ch.local((booth[0]->p + booth[1]->p) * .5f, sb, db);   // booth station on the reference
  Scene roads, land; buildRoads(roads, map); buildLandscape(land, map); const RoadFootprint fp(map);
  const auto obs = signs::obstacles(plan); const auto& solids = landscapeSolids();
  for (const auto* p : posts) {
    float s, d; ch.local(p->p, s, d); const bool pen = p->key == "pennant";
    const float want = sb + (pen ? 30.f : 13.f), wantD = (d > 0 ? 1.f : -1.f) * (hw + .24f + (pen ? 1.f : .9f));
    const float err = gap(p->p, ch.at(want, wantD)); std::printf("%s %.3f %.3f %.3f station +%.2f offset %+.2f err %.3f\n", p->key.c_str(), p->p.x, p->p.y, p->p.z, s - sb, d, err);
    check(err < 1.f && s > La && (!pen || d > 0), "true station on the continuation", s - sb, err);
    check(p->way == 615999327 && std::fabs(p->p.y - wayHeight(*b, s - La, Lb) - .1f) < 1e-3f, "deck of 615999327", p->p.y, s - La);
    check(fp.onPaved(p->p.x, p->p.z, 0) && std::fabs(d) < hw + 2.f - .35f, "on the paved verge inside the rail line", d);
    for (int k = 0; k < 16; ++k) { float t = k * .3927f, x = p->p.x + .3f * std::cos(t), z = p->p.z + .3f * std::sin(t);
      check(!fp.onCarriageway(x, z, p->p.y) && !fp.inTrench(x, z), "disc on a carriageway", x, z); }
    for (const auto& o : obs) if (gap(o.p, p->p) > 1e-3f) check(gap(o.p, p->p) >= o.radius + .7f, ("clash with " + o.key).c_str(), gap(o.p, p->p), o.radius);
    for (const auto& q : solids) check(gap(q.p, p->p) >= q.radius + .7f, "clash with a landscape solid", gap(q.p, p->p), q.radius);
    for (const auto& w : roads.barriers) { Vec3 e = w.b - w.a; e.y = 0; float l = std::max(1e-6f, dot(e, e)), u = std::clamp(dot(p->p - w.a, e) / l, 0.f, 1.f);
      check(gap(p->p, w.a + e * u) >= .35f, "pedestal in a road barrier", gap(p->p, w.a + e * u)); }
  }
  check(gap(posts[0]->p, posts[2]->p) > 10.f && gap(posts[1]->p, posts[2]->p) > 10.f, "flag and pennant merged");
  int refused = 0, tried = 0;   // broken continuation: no post anywhere, booths untouched; a control tag changes nothing
  for (int t = 0; t < 4; ++t, ++tried) { MapData m = map; Way* w = way(m, 615999327);
    switch (t) { case 0: w->pts.front().x += .01f; break; case 1: m.ways.erase(m.ways.begin() + (w - m.ways.data())); break;
      case 2: way(m, 618291767)->pts.back().z -= .01f; break; case 3: w->tags["note"] = "control"; break; }
    const auto q = signs::planSigns(m); int k = 0, same = 0;
    for (const auto& p : q) { k += post(p); for (auto* bb : booth) same += p.key == bb->key && gap(p.p, bb->p) < 1e-4f && p.p.y == bb->p.y; }
    refused += t < 3 ? k == 0 && same == 2 : q.size() == plan.size() && k == 3; }
  check(refused == tried, "invalid continuation bypass", refused, tried);
  std::printf("BoothFlags: bypass %d/%d, %zu solids, %zu barriers\n", refused, tried, solids.size(), roads.barriers.size());
  return fails ? std::fprintf(stderr, "%d failures\n", fails), 1 : (std::puts("BoothFlags OK"), 0);
}
