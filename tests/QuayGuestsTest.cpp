// Seated quay guests (docs/QuayGuests.md): on the real map over Terrain, Roads and Landscape, with the Quays terraces.
#include "Quays.hpp"
#include "Terrain.hpp"
#include "World.hpp"
#include "Map.hpp"
#include <chrono>
#include <cstdio>
#include <map>
#include <set>
using namespace pearl;
namespace qg = pearl::quays::guests;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static Vec3 xf(Vec3 v, const Instance& in) { return geo_detail::Rot(in.yaw, in.pitch, in.roll)(Vec3{v.x * in.scale.x, v.y * in.scale.y, v.z * in.scale.z}) + in.p; }
int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Scene sc; buildTerrain(sc, map); buildRoads(sc, map); buildLandscape(sc, map);
  const size_t o0 = sc.objects.size(), m0 = sc.meshes.size();
  std::vector<Instance> prior(sc.objects.begin(), sc.objects.end());
  RoadFootprint fp(map);
  auto t0 = std::chrono::steady_clock::now();
  quays::Stats st = quays::build(sc, map, fp);
  double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  const auto& G = qg::guests(); const auto& items = quays::items(); const auto& venues = quays::venues();
  const qg::Seated& S = qg::seatedRef();
  double occN = double(S.occupied - S.poiOccupied) / std::max<size_t>(1, S.tables - S.poiTables), occP = double(S.poiOccupied) / std::max<size_t>(1, S.poiTables);
  std::printf("quays+guests: %.0f ms, %zu meshes, %zu instances, %.2f MB; %zu tables, %zu seated (%.0f%% ordinary, %.0f%% at %zu POI tables), %zu guests: %zu pairs, %zu singles, %zu trios\n",
              ms, st.meshes, st.instances, st.bytes / 1048576.0, S.tables, S.occupied, occN * 100, occP * 100, S.poiTables, S.guests, S.pairs, S.singles, S.trios);
  CHECK(st.guests == G.size() && G.size() >= 50, "%zu guests", G.size());
  CHECK(occN >= 0.18 && occN <= 0.38, "ordinary occupancy %.2f outside 0.18..0.38", occN);
  CHECK(S.poiTables == 0 || occP > occN, "POI venues not busier (%.2f vs %.2f)", occP, occN);
  CHECK(st.bytes <= 10u * 1048576u && st.instances <= 3500, "quay budgets with guests: %.2f MB, %zu instances", st.bytes / 1048576.0, st.instances);
  // meshes
  std::set<uint32_t> gm;
  for (auto& g : G) { gm.insert(g.mLower); gm.insert(g.mMid); }
  for (auto& p : qg::parts()) { gm.insert(p.torso); gm.insert(p.head); gm.insert(p.upper); gm.insert(p.fore[0]); gm.insert(p.fore[1]); gm.insert(p.phone); gm.insert(p.cup); }
  size_t gBytes = 0;
  for (uint32_t id : gm) { CHECK(id >= m0 && id < sc.meshes.size(), "mesh id"); std::string e = Geo::validate(sc.meshes[id]); CHECK(e.empty(), "guest mesh %u: %s", id, e.c_str());
    gBytes += sc.meshes[id].v.size() * sizeof(Vertex) + sc.meshes[id].i.size() * 4;
    for (auto& v : sc.meshes[id].v) if (v.mat == Leaves || v.mat == Sign || v.mat == Facade) { CHECK(false, "guest mesh %u uses an atlas material", id); break; } }
  std::printf("guest meshes: %zu, %.2f MB\n", gm.size(), gBytes / 1048576.0);
  { size_t lo = 0, mi = 0, up = 0; for (auto& g : G) { lo += sc.meshes[g.mLower].i.size() / 3; mi += sc.meshes[g.mMid].i.size() / 3; for (auto& in : qg::restInstances(g)) up += sc.meshes[in.mesh].i.size() / 3; }
    size_t n = std::max<size_t>(1, G.size()); std::printf("triangles per guest: lower %zu, upper parts %zu, far figure %zu\n", lo / n, up / n, mi / n);
    CHECK(lo / n + up / n <= 1500 && mi / n <= 400, "guest triangles too high"); }
  CHECK(gBytes < 7u * 1048576u, "guest geometry %.2f MB", gBytes / 1048576.0);
  // variety
  std::set<int> per, pos, legs; std::map<int, std::vector<int>> byTable; size_t sameTable = 0, repeats = 0;
  for (size_t i = 0; i < G.size(); i++) { per.insert(G[i].persona); pos.insert(G[i].posture); legs.insert(G[i].legs); byTable[G[i].table].push_back(int(i)); }
  for (auto& [t, v] : byTable) for (size_t a = 0; a < v.size(); a++) for (size_t b = a + 1; b < v.size(); b++) if (G[v[a]].persona == G[v[b]].persona) sameTable++;
  size_t sharedChair = 0;
  for (auto& [t, v] : byTable) for (size_t a = 0; a < v.size(); a++) for (size_t b = a + 1; b < v.size(); b++) if (length(G[v[a]].p - G[v[b]].p) < 0.3f) sharedChair++;
  CHECK(sharedChair == 0, "%zu pairs of guests share a chair", sharedChair);
  { std::vector<std::pair<int, std::vector<int>>> sig; for (auto& [t, v] : byTable) { std::vector<int> s; for (int i : v) s.push_back(G[i].persona * 10 + G[i].posture); std::sort(s.begin(), s.end()); sig.push_back({items[t].venue, s}); }
    for (size_t k = 1; k < sig.size(); k++) if (sig[k] == sig[k - 1]) repeats++; }
  std::printf("variety: %zu personas, %zu postures, %zu leg poses; %zu twins at a table, %zu repeated neighbour tables\n", per.size(), pos.size(), legs.size(), sameTable, repeats);
  CHECK(per.size() >= 10 && pos.size() == qg::postures().size() && legs.size() == 3, "too little variety");
  CHECK(sameTable == 0 && repeats == 0, "repetition");
  // bodies: inside the table footprint, hips on the seat, feet on the ground, human scale, hands reach their rest targets
  size_t spill = 0, hipBad = 0, feetBad = 0, scaleBad = 0, reachBad = 0, wareN = 0, blockedBad = 0;
  float headMin = 9, headMax = 0;
  for (const auto& g : G) {
    const quays::Item& T = items[g.table];
    if (!quays::blocked(g.p.x, g.p.z, 0.f)) blockedBad++;
    std::vector<Instance> body = qg::restInstances(g); body.push_back(Instance{g.mLower, g.p, g.yaw}); body.push_back(Instance{g.mMid, g.p, g.yaw});
    for (const Instance& in : body) for (auto& v : sc.meshes[in.mesh].v) { Vec3 w = xf(v.p, in); if (std::hypot(w.x - T.p.x, w.z - T.p.z) > T.r - 0.03f) { spill++; break; } }
    float seatMin = 9, footMin = 9, top = 0;
    for (auto& v : sc.meshes[g.mLower].v) { if (std::hypot(v.p.x, v.p.z - 0.03f) < 0.1f && v.p.y > 0.3f) seatMin = std::min(seatMin, v.p.y); footMin = std::min(footMin, v.p.y); }
    for (const Instance& in : body) if (in.mesh != g.mMid) for (auto& v : sc.meshes[in.mesh].v) top = std::max(top, xf(v.p, in).y - g.p.y);
    if (seatMin < 0.46f || seatMin > 0.505f) hipBad++;
    if (footMin < -0.02f || footMin > 0.02f) feetBad++;
    headMin = std::min(headMin, top); headMax = std::max(headMax, top);
    qg::PoseOut r = qg::solve(g, 0, 0);
    float sw = length(r.shoulder[1] - r.shoulder[0]);
    if (top < 1.27f || top > 1.47f || sw < 0.3f || sw > 0.4f) scaleBad++;
    for (int i = 0; i < 2; i++) if (length(r.wrist[i] - qg::postures()[g.posture].wrist[i]) > 0.01f) reachBad++;
  }
  for (size_t i = o0; i < sc.objects.size(); i++) if (sc.objects[i].farD == qg::kWareFar) wareN++;
  std::printf("bodies: %zu spills, %zu hips off seat, %zu feet off ground, %zu out of scale (crown %.2f..%.2f m), %zu unreached hands, %zu unblocked seats, %zu tableware\n",
              spill, hipBad, feetBad, scaleBad, headMin, headMax, reachBad, blockedBad, wareN);
  CHECK(spill == 0 && hipBad == 0 && feetBad == 0 && scaleBad == 0 && reachBad == 0 && blockedBad == 0, "body placement");
  CHECK(wareN >= G.size(), "too little tableware (%zu)", wareN);
  // motion: attached limbs, no pops, hands never through the table top, over 90 s at 30 Hz
  size_t detached = 0, jumps = 0, through = 0; float maxStep = 0;
  for (size_t gi = 0; gi < G.size(); gi += 3) {
    const auto& g = G[gi]; const quays::Item& T = items[g.table]; const auto& P = qg::personas()[g.persona];
    qg::PoseOut prev = qg::solve(g, 0, 1);
    for (int k = 1; k <= 2700; k++) {
      float t = k / 30.f; qg::PoseOut o = qg::solve(g, t, 1);
      for (int i = 0; i < 2; i++) {
        if (length(o.shoulder[i] + forward(0) * 0 - o.upper[i].p) > 1e-4f) detached++;
        Vec3 ue = o.upper[i].p + geo_detail::Rot(o.upper[i].yaw, o.upper[i].pitch, 0)(Vec3{0, 0, -qg::gd::Lu(P)});
        Vec3 fe = o.fore[i].p + geo_detail::Rot(o.fore[i].yaw, o.fore[i].pitch, 0)(Vec3{0, 0, -qg::gd::Lf(P)});
        if (length(ue - o.fore[i].p) > 0.002f || length(fe - o.wrist[i]) > 0.002f) detached++;
        float st2 = std::max({length(o.elbow[i] - prev.elbow[i]), length(o.wrist[i] - prev.wrist[i])});
        maxStep = std::max(maxStep, st2); if (st2 > 0.03f) jumps++;
        for (int s = 0; s <= 6; s++) {   // forearm centreline over the table top
          Vec3 q = o.elbow[i] + (o.wrist[i] - o.elbow[i]) * (s / 6.f);
          Vec3 w = g.p + geo_detail::Rot(g.yaw, 0, 0)(q); Vec3 l = geo_detail::Rot(-T.yaw, 0, 0)(w - T.p);
          if (qg::onTop(T.set, l, 0.0f) && q.y < qg::kTableTop + 0.012f && q.y > qg::kTableTop - 0.06f) { through++; break; }
        }
      }
      if (std::fabs(o.head.yaw - prev.head.yaw) > 0.05f || std::fabs(o.head.pitch - prev.head.pitch) > 0.05f || std::fabs(o.torso.pitch - prev.torso.pitch) > 0.02f) jumps++;
      prev = o;
    }
  }
  std::printf("motion: %zu detached joints, %zu jumps (max wrist/elbow step %.3f m at 30 Hz), %zu forearm samples through a table top\n", detached, jumps, maxStep, through);
  CHECK(detached == 0 && jumps == 0 && through == 0, "motion");
  // LOD swap: at the edge of the dynamic band the moving parts are the static rest copy, vertex for vertex
  size_t swapBad = 0;
  for (size_t gi = 0; gi < G.size(); gi += 7) {
    const auto& g = G[gi]; std::vector<Instance> dyn; qg::emit(dyn, g, qg::solve(g, 123.4f, qg::amplitude(qg::kDyn - 1.f)));
    std::vector<Instance> rest = qg::restInstances(g);
    if (dyn.size() != rest.size()) { swapBad++; continue; }
    for (size_t k = 0; k < dyn.size(); k++) { if (dyn[k].mesh != rest[k].mesh) { swapBad++; break; }
      for (auto& v : sc.meshes[dyn[k].mesh].v) if (length(xf(v.p, dyn[k]) - xf(v.p, rest[k])) > 5e-4f) { swapBad++; break; } }
    // and the scene holds exactly these static copies in the kDyn..kMid band
    size_t found = 0; for (size_t i = o0; i < sc.objects.size(); i++) { const Instance& o = sc.objects[i]; if (o.nearD == qg::kDyn) for (auto& r : rest) if (o.mesh == r.mesh && length(o.p - r.p) < 1e-5f && o.yaw == r.yaw) { found++; break; } }
    if (found != rest.size()) swapBad++;
  }
  CHECK(swapBad == 0, "%zu guests change shape at the dynamic/static swap", swapBad);
  // the hero frame (teaA candidates) and the per frame cost
  const float yaw = qg::kHeroYawDeg * 0.0174533f, tv = std::tan(25 * 0.0174533f), th = tv * 16.f / 9.f;
  const Vec3 eyes[5] = {{-434.5f, 1.65f, -832.5f}, {-437, 1.65f, -828}, {-432, 1.65f, -828}, {-437, 1.65f, -837}, {-432, 1.65f, -837}};
  int goodEyes = 0;
  for (const Vec3& eye : eyes) {
    Vec3 f = forward(yaw), r = right(yaw); int n = 0, faces = 0;
    for (auto& g : G) {
      Vec3 h = g.p + Vec3{0, 1.25f, 0}, d = h - eye; float z = dot(d, f); if (z < 1.5f || z > 45) continue;
      if (std::fabs(dot(d, r)) > z * th || std::fabs(d.y) > z * tv) continue;
      n++; if (dot(forward(g.yaw), unit(Vec3{d.x, 0, d.z})) < -0.2f) faces++;
    }
    Frame fr; fr.camera.p = eye; fr.camera.yaw = yaw;
    auto a0 = std::chrono::steady_clock::now(); size_t dynN = 0, dynTri = 0;
    for (int k = 0; k < 20; k++) { fr.dynamic.clear(); qg::animate(fr, fr.camera, 10.f + k * 0.5f); }
    double am = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a0).count() / 20;
    dynN = fr.dynamic.size(); for (auto& in : fr.dynamic) { dynTri += sc.meshes[in.mesh].i.size() / 3; CHECK(length(in.p - eye) < qg::kDyn + 3, "dynamic part beyond the band"); }
    size_t statTri = 0;
    for (size_t i = o0; i < sc.objects.size(); i++) { const Instance& o = sc.objects[i]; if (!gm.count(o.mesh)) continue; Vec3 lo, hi; Geo::bounds(sc.meshes[o.mesh], lo, hi);
      float d = length(xf((lo + hi) * 0.5f, o) - eye); if (d >= o.nearD && d < o.farD && dot(o.p - eye, f) > -2) statTri += sc.meshes[o.mesh].i.size() / 3; }
    std::printf("hero eye (%.1f, %.1f): %d guests in shot, %d facing the camera; %zu dynamic parts (%zu tris), %zu static guest tris ahead, animate %.3f ms\n",
                eye.x, eye.z, n, faces, dynN, dynTri, statTri, am);
    if (n >= 4 && faces >= 1) goodEyes++;
    if (&eye == &eyes[0]) CHECK(n >= 4 && faces >= 2, "hero centre frame thin: %d guests, %d faces", n, faces);
    CHECK(dynN < 700 && dynTri + statTri < 120000 && am < 1.5, "per frame cost");
  }
  CHECK(goodEyes >= 3, "only %d of 5 hero eyes have four guests in shot", goodEyes);
  // deterministic rebuild
  { std::vector<qg::Guest> a = G; Scene s2; s2.objects = prior; s2.meshes.assign(sc.meshes.begin(), sc.meshes.begin() + long(m0));
    quays::build(s2, map, fp); const auto& b = qg::guests(); bool same = a.size() == b.size();
    for (size_t i = 0; same && i < a.size(); i++) same = a[i].p.x == b[i].p.x && a[i].p.z == b[i].p.z && a[i].persona == b[i].persona && a[i].posture == b[i].posture;
    CHECK(same, "rebuild differs"); }
  (void)venues;
  if (fails) { std::printf("check-diners: %d failure(s)\n", fails); return 1; }
  std::printf("check-diners: ok\n");
  return 0;
}
