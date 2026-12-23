// Tyre gap: does the rendered tyre hover over or sink into the ground? The seated wheels the app draws,
// beside wheels held rigid with the body as the comparison.
// Real Motion at a fixed 120 Hz step, real drawVehicles wheel instances, real Terrain+Roads triangles.
// Residual r = lowest wheel-mesh point minus ground under the wheel centre. r>0 hovers, r<0 sinks. Metres.
//   motion: Motion::groundHeight (the C++ query physics uses)   mesh: topmost rendered triangle (vertical ray)
#include "CaptureOptions.hpp"
#include "DriveStarts.hpp"
#include "Motion.hpp"
#include "RenderScene.hpp"
#include "Vehicles.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <unordered_map>
using namespace pearl;
struct Tri { Vec3 a, b, c; uint32_t band; };
struct Ground {  // fine 4 m cells; triangles wider than 128 m go to a coarse 128 m grid
  struct Band { Vec3 centre; float start2, end2; };
  std::vector<Band> bands;
  std::vector<Tri> t; std::unordered_map<int64_t, std::vector<uint32_t>> fine, coarse;
  static int64_t key(int x, int z) { return (int64_t(x) << 32) ^ uint32_t(z); }
  void add(const Scene& s) {
    std::vector<render::Bounds> bounds;
    for (const Mesh& m : s.meshes) bounds.push_back(render::bounds(m));
    for (const Instance& in : s.objects) {
      auto p = render::place(in, bounds[in.mesh]);
      uint32_t band = uint32_t(bands.size());
      bands.push_back({p.world.centre, p.start2, p.end2});
      const Mesh& m = s.meshes[in.mesh]; Pose q; q.p = in.p; q.yaw = in.yaw; q.pitch = in.pitch; q.roll = in.roll;
      auto w = [&](Vec3 v) { return vehicles::carToWorld(q, {v.x * in.scale.x, v.y * in.scale.y, v.z * in.scale.z}); };
      for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
        const Vertex& v0 = m.v[m.i[i]];
        if (v0.mat == Water || v0.mat == Leaves || v0.mat == Glass) continue;
        Tri tr{w(v0.p), w(m.v[m.i[i + 1]].p), w(m.v[m.i[i + 2]].p), band};
        Vec3 n = cross(tr.b - tr.a, tr.c - tr.a); float l = length(n);
        if (l < 1e-8f || std::fabs(n.y) / l < .3f) continue;  // walls and kerb faces cannot carry a tyre
        float x0 = std::min({tr.a.x, tr.b.x, tr.c.x}), x1 = std::max({tr.a.x, tr.b.x, tr.c.x});
        float z0 = std::min({tr.a.z, tr.b.z, tr.c.z}), z1 = std::max({tr.a.z, tr.b.z, tr.c.z});
        bool big = x1 - x0 > 128 || z1 - z0 > 128; float c = big ? 128.f : 4.f; auto& g = big ? coarse : fine;
        uint32_t id = uint32_t(t.size()); t.push_back(tr);
        for (int x = int(std::floor(x0 / c)); x <= int(std::floor(x1 / c)); x++)
          for (int z = int(std::floor(z0 / c)); z <= int(std::floor(z1 / c)); z++) g[key(x, z)].push_back(id);
      }
    }
  }
  // Topmost surface at (x,z) no higher than ref+0.6 m: what the eye sees under a tyre, decks overhead excluded.
  bool height(float x, float z, float ref, Vec3 eye, float& out, float& all) const {
    bool hit = false; out = all = -1e9f;
    auto scan = [&](const auto& g, float c) {
      auto it = g.find(key(int(std::floor(x / c)), int(std::floor(z / c)))); if (it == g.end()) return;
      for (uint32_t id : it->second) {
        const Tri& r = t[id]; float d = (r.b.x - r.a.x) * (r.c.z - r.a.z) - (r.c.x - r.a.x) * (r.b.z - r.a.z);
        if (std::fabs(d) < 1e-9f) continue;
        float u = ((x - r.a.x) * (r.c.z - r.a.z) - (r.c.x - r.a.x) * (z - r.a.z)) / d;
        float v = ((r.b.x - r.a.x) * (z - r.a.z) - (x - r.a.x) * (r.b.z - r.a.z)) / d;
        if (u < -1e-5f || v < -1e-5f || u + v > 1 + 1e-5f) continue;
        float h = r.a.y + u * (r.b.y - r.a.y) + v * (r.c.y - r.a.y);
        if (h > ref + .6f) continue;
        all = std::max(all, h);  // Original all-LOD ray, including hidden coarse chords.
        const Band& band = bands[r.band];
        Vec3 delta = band.centre - eye;
        float d2 = dot(delta, delta);
        if (d2 >= band.start2 && d2 < band.end2 && h > out) { out = h; hit = true; }
      }
    };
    scan(fine, 4.f); scan(coarse, 128.f); return hit;
  }
};
struct Sample { float r, t; Vec3 at; };
struct Series {  // per = samples per frame, so the longest run reads in seconds
  std::vector<Sample> s; int cur = 0, best = 0; float bestEnd = 0, per = 4;
  void add(float r, float t, Vec3 at) { s.push_back({r, t, at}); cur = std::fabs(r) > .02f ? cur + 1 : 0; if (cur > best) { best = cur; bestEnd = t; } }
  void print(const char* label) const {
    if (s.empty()) { std::printf("  %-14s none\n", label); return; }
    std::vector<float> a, sg; for (auto& x : s) { a.push_back(std::fabs(x.r)); sg.push_back(x.r); }
    std::sort(a.begin(), a.end()); std::sort(sg.begin(), sg.end());
    auto mx = *std::max_element(s.begin(), s.end(), [](auto& p, auto& q) { return std::fabs(p.r) < std::fabs(q.r); });
    size_t over = std::count_if(a.begin(), a.end(), [](float v) { return v > .02f; });
    std::printf("  %-14s n %6zu median %+.3f |r| p95 %.3f max %+.3f at t %.2f (%.2f %.2f %.2f) >2cm %5.1f%% longest %.2fs ending t %.2f\n",
                label, s.size(), sg[sg.size() / 2], a[a.size() * 95 / 100], mx.r, mx.t, mx.at.x, mx.at.y, mx.at.z,
                100.f * over / a.size(), best / 120.f / per, bestEnd);
  }
};
// One draw's wheel residuals. "shipped" = seated on groundOf(Motion), as App.mm draws. "rigid" = no ground callback.
struct Stats { Series pm, pr, all, preHit, clean, tm, tr, tbody, first; Stats() { tbody.per = 1; } };
int main() {
  auto map = loadMap("assets/pearl.map");
  Scene world; buildTerrain(world, map); buildRoads(world, map);
  Ground g; g.add(world);
  Scene cars; Fleet fleet; buildVehicles(cars, fleet);
  std::printf("ground triangles %zu\n", g.t.size());
  for (uint32_t s : {1u, 0u}) { float r = 0; for (auto& v : cars.meshes[fleet.wheels[s]].v) r = std::max(r, std::hypot(v.p.y, v.p.z));
    std::printf("style %u spec wr %.3f wheel mesh radius %.3f\n", s, vehicles::spec(s).wr, r); }
  struct Run { const char* name; float x, z, yawDeg; float seconds; int mode; };  // mode 0 autopilot, 1 cruise 50, 2 brake from 90
  const Pose V = capture::startPose(drivestarts::venezia), G = capture::startPose(drivestarts::gateway);
  const Run runs[] = {{"V start", V.p.x, V.p.z, V.yaw * 180 / 3.14159265f, 40, 0}, {"G start", G.p.x, G.p.z, G.yaw * 180 / 3.14159265f, 40, 0},
                      {"Street 201 Qanat deck", -386.56f, -753.32f, 13.31f, 25, 1}, {"Brake from 90 Pearl Blvd", -545.84f, -516.93f, 94.89f, 25, 2},
                      {"Flat Al Safliya", -2110.f, -310.f, 106.f, 25, 1}};
  for (const Run& R : runs) {
    Motion m; m.init(map); m.setRoadBarriers(world.barriers); m.reset({R.x, 0, R.z}, R.yawDeg * 3.14159265f / 180);
    Stats st[2]; Series gdiff, pitchErr; pitchErr.per = 1; uint32_t firstId = 0; float firstT = 0, maxSlope = 0, lastHit = -9; int hits = 0; bool braking = false;
    std::vector<uint32_t> atStart;
    for (int i = 1; i <= int(120 * R.seconds); i++) {
      const float t = i / 120.f; Controls c = m.autopilot(); const float kph = m.telemetry().speedKph;
      if (R.mode == 1) { c.throttle = kph < 50 ? .6f : 0; c.brake = kph > 56 ? .3f : 0; }
      if (R.mode == 2) { if (kph > 90) braking = true; c.throttle = braking ? 0 : 1; c.brake = braking ? 1 : 0; }
      m.step(1 / 120.f, c);
      if (m.telemetry().hits != hits) { hits = m.telemetry().hits; lastHit = t; }
      const bool clean = t - lastHit > 1.f;  // "outside collisions": no wall or car hit in the last second
      const Pose P = m.player(); vehicles::setPlayerBraking(c.brake > .05f);
      std::map<std::pair<float, float>, const TrafficCar*> byPos; for (auto& tc : m.traffic()) byPos[{tc.pose.p.x, tc.pose.p.z}] = &tc;
      if (i == 1) for (auto& tc : m.traffic()) atStart.push_back(tc.id);  // cars already there are not "passing"
      for (int path = 0; path < 2; path++) {
        Stats& S = st[path]; Frame f; f.time = t; f.camera.p = P.p + Vec3{0, 2, 0};
        vehicles::drawVehicles(f, fleet, P, m.traffic(), false, path ? vehicles::groundOf(m) : vehicles::WheelGround{});
        const TrafficCar* car = nullptr; bool player = false; uint32_t style = 0;
        for (const Instance& in : f.dynamic) {
          bool body = false;
          for (uint32_t s = 0; s < kCarStyles; s++) if (in.mesh == fleet.body[s]) {
            body = true; style = s; auto it = byPos.find({in.p.x, in.p.z}); car = it == byPos.end() ? nullptr : it->second;
            player = !car && s == 1 && in.p.x == P.p.x && in.p.z == P.p.z; }
          if (body && car && length(car->pose.p - P.p) < 40) {  // emitted traffic body pitch against its own axle ground
            const auto& T = vehicles::spec(style); Vec3 tf = forward(car->pose.yaw); float th = .5f * T.wheelbase;
            float a = m.groundHeight(car->pose.p + tf * th, car->pose.p.y), b = m.groundHeight(car->pose.p - tf * th, car->pose.p.y);
            S.tbody.add((in.pitch - std::atan2(a - b, T.wheelbase)) * th, t, car->pose.p); }
          if (in.mesh != fleet.wheels[style] || (!player && !car)) continue;
          if (!player && length(car->pose.p - P.p) > 40) continue;  // close enough to read a tyre gap
          const float hintY = player ? P.p.y : car->pose.p.y;
          Pose q; q.yaw = in.yaw; q.pitch = in.pitch; q.roll = in.roll; float low = 1e9f;
          for (auto& v : cars.meshes[in.mesh].v) low = std::min(low, vehicles::carToWorld(q, v.p).y);
          low += in.p.y; float hm = m.groundHeight(in.p, hintY), hg;
          (player ? S.pm : S.tm).add(low - hm, t, in.p); if (player && clean) S.clean.add(low - hm, t, in.p);
          float all;
          if (g.height(in.p.x, in.p.z, low, f.camera.p, hg, all)) {
            (player ? S.pr : S.tr).add(low - hg, t, in.p);
            if (player && !path) gdiff.add(hg - hm, t, in.p);
            if (player && !hits) S.preHit.add(low - hg, t, in.p);
          }
          if (player && all > -1e9f) S.all.add(low - all, t, in.p);
          bool fresh = !player && std::find(atStart.begin(), atStart.end(), car->id) == atStart.end();
          if (!player && fresh && !firstId) { firstId = car->id; firstT = t; }
          if (!player && car->id == firstId) S.first.add(low - hm, t, in.p);
        }
      }
      // Body pitch against the ground plane through the axles: the pitch share of the rigid residual.
      const auto& S = vehicles::spec(1); Vec3 fw = forward(P.yaw); float hb = .5f * S.wheelbase;
      float hf = m.groundHeight(P.p + fw * hb, P.p.y), hr = m.groundHeight(P.p - fw * hb, P.p.y), fit = std::atan2(hf - hr, S.wheelbase);
      pitchErr.add((P.pitch - fit) * hb, t, P.p); maxSlope = std::max(maxSlope, std::fabs(fit));
    }
    std::printf("run %s: start %.2f %.2f yaw %.1f, %.0f s, max grade %.1f%%, end speed %.0f km/h, hits %d, first passing car id %u enters 40 m at t %.2f\n",
                R.name, R.x, R.z, R.yawDeg, R.seconds, 100 * std::tan(maxSlope), m.telemetry().speedKph, m.telemetry().hits, firstId, firstT);
    gdiff.print("mesh-motion"); pitchErr.print("pitch*hb");
    for (int path = 0; path < 2; path++) {
      const Stats& S = st[path]; std::printf(" %s\n", path ? "shipped (seated)" : "rigid (comparison)");
      S.pm.print("player motion"); S.clean.print("player clean"); S.pr.print("player mesh");
      S.all.print("mesh all LODs"); S.preHit.print("mesh pre-hit");
      S.tm.print("traffic motion"); S.tr.print("traffic mesh"); S.tbody.print("traffic p*hb"); S.first.print("first passing");
    }
  }
}
