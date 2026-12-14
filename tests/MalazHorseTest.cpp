// Focused portable checks for the giant bronze horse (docs/MalazHorse.md).
// --preview DIR writes CPU-shaded PPM views of the horse and its court.
#include "MalazHorse.hpp"
#include "Motion.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "World.hpp"
#include <cstdio>
#include <string>

using namespace pearl;
namespace mz = pearl::landmarks::malaz;
namespace st = pearl::landmarks::malaz::steed;
static int failures = 0;
static void require(bool ok, const std::string& what) {
  if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}
static Vec3 world(const Instance& o, Vec3 p) {
  p = {p.x * o.scale.x, p.y * o.scale.y, p.z * o.scale.z};
  float c = std::cos(o.yaw), s = std::sin(o.yaw);
  return Vec3{p.x * c - p.z * s, p.y, p.x * s + p.z * c} + o.p;
}
static float segDist(Vec3 p, Vec3 a, Vec3 b) {
  float dx = b.x - a.x, dz = b.z - a.z, L = dx * dx + dz * dz;
  float t = L > 0 ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / L, 0.f, 1.f) : 0.f;
  return std::hypot(p.x - a.x - dx * t, p.z - a.z - dz * t);
}
static bool inside(const std::vector<Vec3>& r, float x, float z) {
  bool in = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if ((r[i].z > z) != (r[j].z > z) && x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x) in = !in;
  return in;
}
static float ringDist(const std::vector<Vec3>& r, Vec3 p) {
  float d = 1e9f;
  for (size_t i = 0; i < r.size(); ++i) d = std::min(d, segDist(p, r[i], r[(i + 1) % r.size()]));
  return d;
}

// Minimal z-buffered rasteriser for anatomy review.
struct View { const char* name; Vec3 eye; float yawDeg, pitchDeg, vfovDeg; };
static void renderMonument(const Scene& sc, const std::vector<size_t>& objs, const View& v, const std::string& path) {
  const int W = 960, H = 540;
  std::vector<float> zb(W * H, 1e30f);
  std::vector<unsigned char> img(W * H * 3);
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x) {
      float t = float(y) / H;
      unsigned char* px = &img[(y * W + x) * 3];
      px[0] = (unsigned char)(170 + 60 * t); px[1] = (unsigned char)(190 + 40 * t); px[2] = (unsigned char)(215 + 20 * t);
    }
  float yaw = v.yawDeg * 3.14159f / 180, pit = v.pitchDeg * 3.14159f / 180;
  Vec3 f{std::sin(yaw) * std::cos(pit), std::sin(pit), -std::cos(yaw) * std::cos(pit)}, r{std::cos(yaw), 0, std::sin(yaw)};
  Vec3 u = cross(r, f);
  float th = std::tan(v.vfovDeg * 3.14159f / 360), aspect = float(W) / H;
  Vec3 sun = unit(Vec3{.878f, .413f, -.219f});
  for (size_t oi : objs) {
    const Instance& o = sc.objects[oi];
    const Mesh& m = sc.meshes[o.mesh];
    std::vector<Vec3> sp(m.v.size()), wn(m.v.size());
    std::vector<float> dep(m.v.size());
    for (size_t k = 0; k < m.v.size(); ++k) {
      Vec3 w = world(o, m.v[k].p), d = w - v.eye;
      float z = dot(d, f);
      dep[k] = z;
      sp[k] = {(dot(d, r) / (z * th * aspect) * .5f + .5f) * W, (.5f - dot(d, u) / (z * th) * .5f) * H, z};
      float c = std::cos(o.yaw), s = std::sin(o.yaw);
      Vec3 n = m.v[k].n;
      wn[k] = {n.x * c - n.z * s, n.y, n.x * s + n.z * c};
    }
    for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
      uint32_t a = m.i[t], b = m.i[t + 1], c = m.i[t + 2];
      if (dep[a] < .3f || dep[b] < .3f || dep[c] < .3f) continue;
      Vec3 A = sp[a], B = sp[b], C = sp[c];
      float area = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x);
      if (std::fabs(area) < 1e-6f) continue;
      int x0 = std::max(0, int(std::floor(std::min({A.x, B.x, C.x})))), x1 = std::min(W - 1, int(std::ceil(std::max({A.x, B.x, C.x}))));
      int y0 = std::max(0, int(std::floor(std::min({A.y, B.y, C.y})))), y1 = std::min(H - 1, int(std::ceil(std::max({A.y, B.y, C.y}))));
      for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
          float px = x + .5f, py = y + .5f;
          float w0 = ((B.x - px) * (C.y - py) - (B.y - py) * (C.x - px)) / area;
          float w1 = ((C.x - px) * (A.y - py) - (C.y - py) * (A.x - px)) / area;
          float w2 = 1 - w0 - w1;
          if (w0 < 0 || w1 < 0 || w2 < 0) continue;
          float z = w0 * A.z + w1 * B.z + w2 * C.z;
          if (z >= zb[y * W + x]) continue;
          zb[y * W + x] = z;
          Vec3 n = unit(wn[a] * w0 + wn[b] * w1 + wn[c] * w2);
          Vec3 toEye = unit(v.eye - (world(o, m.v[a].p)));
          if (dot(n, toEye) < 0) n = -n;
          Color col = m.v[a].c * w0 + m.v[b].c * w1 + m.v[c].c * w2;
          float l = .32f + .68f * std::max(0.f, dot(n, sun)) + .12f * std::max(0.f, n.y);
          unsigned char* p = &img[(y * W + x) * 3];
          auto g = [](float c) { return (unsigned char)std::clamp(std::pow(std::max(0.f, c), 1 / 2.2f) * 255.f, 0.f, 255.f); };
          p[0] = g(col.x * l * 1.25f); p[1] = g(col.y * l * 1.25f); p[2] = g(col.z * l * 1.25f);
        }
    }
  }
  FILE* fp = std::fopen(path.c_str(), "wb");
  if (!fp) return;
  std::fprintf(fp, "P6 %d %d 255\n", W, H);
  std::fwrite(img.data(), 1, img.size(), fp);
  std::fclose(fp);
}

int main(int argc, char** argv) {
  MapData map = loadMap("assets/pearl.map");
  Scene scene;
  mz::giantHorse(scene);
  require(scene.meshes.size() == 4 && scene.objects.size() == 4, "two bronze bands, court and blooms");
  size_t bytes = 0;
  for (const Mesh& m : scene.meshes) {
    bytes += m.v.size() * sizeof(Vertex) + m.i.size() * 4;
    std::string err = Geo::validate(m);
    require(err.empty(), "valid mesh: " + err);
    for (const Vertex& v : m.v)
      if (v.mat == Leaves) require(v.u < 1.0001f || (v.u >= 2 && v.u <= 3) || v.u >= 4, "leaf UV outside the atlas guard");
  }
  const Instance& nearI = scene.objects[0];
  const Instance& farI = scene.objects[1];
  const Mesh& bronze = scene.meshes[nearI.mesh];
  const Mesh& envelope = scene.meshes[farI.mesh];
  size_t nearTris = bronze.i.size() / 3, farTris = envelope.i.size() / 3;
  std::printf("horse: near %zu tris, far %zu tris, court %zu, blooms %zu, %zu bytes, %zu barriers\n", nearTris, farTris,
              scene.meshes[2].i.size() / 3, scene.meshes[3].i.size() / 3, bytes, scene.barriers.size());
  require(nearTris > 15000 && nearTris < 60000, "near bronze is modest but sculpted");
  require(farTris < nearTris / 3, "distant envelope is light");
  require(bytes < 4u * 1024 * 1024, "incremental geometry under 4 MB");
  require(nearI.farD == farI.nearD && farI.farD <= 2600.5f, "bronze bands meet without a gap");
  for (const Instance& o : scene.objects) require(o.farD > o.nearD && o.farD <= 2600.5f, "finite bands");
  require(Geo::volume(bronze) > 0, "bronze winding faces outward");

  // Size, pose and survey marks (model frame).
  Vec3 lo, hi, flo, fhi;
  Geo::bounds(bronze, lo, hi);
  Geo::bounds(envelope, flo, fhi);
  std::printf("bronze bounds x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f\n", lo.x, hi.x, lo.y, hi.y, lo.z, hi.z);
  require(hi.y > 13.2f && hi.y < 15.8f, "ears above 13.2 m, under 15.8 m");
  require(hi.z - lo.z > 15.5f && hi.z - lo.z < 18.5f, "tail tip to muzzle about 16.8 m");
  require(std::fabs(flo.y - lo.y) < .05f && std::fabs(fhi.y - hi.y) < .05f, "far envelope fits the near bounds");
  auto nearest = [&](Vec3 q, bool planeOnly) {
    float best = 1e9f;
    for (const Vertex& v : bronze.v) {
      Vec3 d = v.p - q;
      if (planeOnly) d.x = 0;
      best = std::min(best, length(d));
    }
    return best;
  };
  for (const auto& mk : st::marks) {
    bool plane = std::string(mk.name).find("hoof") != std::string::npos || std::string(mk.name).find("sole") != std::string::npos;
    float d = nearest(mk.p, plane);
    std::printf("  %-18s %.2f m\n", mk.name, d);
    require(d < .9f, std::string("bronze meets the surveyed ") + mk.name);
  }
  // Belly and back heights at the barrel.
  float belly = 1e9f, back = -1e9f;
  for (const Vertex& v : bronze.v)
    if (std::fabs(v.p.z) < .6f && std::fabs(v.p.x) < .5f) { belly = std::min(belly, v.p.y > 4 ? v.p.y : 1e9f); back = std::max(back, v.p.y); }
  std::printf("  belly %.2f back %.2f\n", belly, back);
  require(belly > 5.6f && belly < 6.6f && back > 8.9f && back < 10.1f, "belly about 6.1 m, back 9-10 m");
  // Ear tips near the distant estimate of 14.6 m (docs/MalazBridge.md).
  require(hi.y > 14.5f && hi.y < 15.2f, "ear tips about 14.6-15 m");
  // Tail cast as a broad streaming mass of locks, not a plain tube.
  float tyLo = 1e9f, tyHi = -1e9f, txLo = 1e9f, txHi = -1e9f;
  for (const Vertex& v : bronze.v)
    if (v.p.z > 8.3f && v.p.z < 9.1f && v.p.y > 5) { tyLo = std::min(tyLo, v.p.y); tyHi = std::max(tyHi, v.p.y); txLo = std::min(txLo, v.p.x); txHi = std::max(txHi, v.p.x); }
  std::printf("  tail section %.2f m tall, %.2f m wide\n", tyHi - tyLo, txHi - txLo);
  require(tyHi - tyLo > 1.1f && txHi - txLo > .45f, "tail is a broad mass of locks");
  // Joints read: the planted fore fetlock is clearly wider than its cannon.
  auto legWidth = [&](float y0, float y1) {
    float a = 1e9f, b = -1e9f;
    for (const Vertex& v : bronze.v)
      if (v.p.y > y0 && v.p.y < y1 && v.p.x < -.4f && std::fabs(v.p.z + 4.1f) < .7f) { a = std::min(a, v.p.x); b = std::max(b, v.p.x); }
    return b - a;
  };
  float cannon = legWidth(2.6f, 2.9f), fetlock = legWidth(2.1f, 2.25f);
  std::printf("  off fore cannon %.2f m, fetlock %.2f m\n", cannon, fetlock);
  require(fetlock > cannon * 1.2f, "fetlock joint stands out from the cannon");
  // Chest: one continuous front, no ball ahead of the shoulders.
  float chest = 1e9f;
  for (const Vertex& v : bronze.v) if (v.p.y > 6.5f && v.p.y < 8.5f && std::fabs(v.p.x) < .6f) chest = std::min(chest, v.p.z);
  std::printf("  chest front z %.2f\n", chest);
  require(chest > -5.6f && chest < -4.7f, "chest front in line with the shoulders");
  // Patina: readable in low light and not a flat colour.
  double lum = 0, lum2 = 0;
  for (const Vertex& v : bronze.v) { double l = .2126 * v.c.x + .7152 * v.c.y + .0722 * v.c.z; lum += l; lum2 += l * l; }
  lum /= bronze.v.size();
  double sd = std::sqrt(std::max(0.0, lum2 / bronze.v.size() - lum * lum));
  std::printf("  patina mean %.3f, spread %.3f\n", lum, sd);
  require(lum > .22 && lum < .45 && sd > .03, "warm bronze patina bright enough and varied");

  // Weight-bearing contacts: three soles flat on the plinth, nothing sunk.
  for (Vec3 sole : st::planted) {
    int flat = 0; float lowest = 1e9f;
    for (const Vertex& v : bronze.v)
      if (std::hypot(v.p.x - sole.x, v.p.z - sole.z) < .8f && v.p.y < sole.y + .7f) {
        lowest = std::min(lowest, v.p.y);
        if (std::fabs(v.p.y - st::plinthTop) < .005f) ++flat;
      }
    require(std::fabs(lowest - st::plinthTop) < .005f && flat > 20, "sole flat on the plinth top");
    require(std::fabs(sole.x) + .6f < st::plinthHalf && sole.z - .7f > st::plinthFront && sole.z + .7f < st::plinthBack,
            "hoof wholly on the plinth");
  }
  for (const Vertex& v : bronze.v) require(v.p.y > st::plinthTop - .005f, "no bronze below the plinth top");
  float raised = 1e9f;
  for (const Vertex& v : bronze.v) if (v.p.x > .4f && v.p.z < -1.5f && v.p.z > -3.5f) raised = std::min(raised, v.p.y);
  require(raised > 1.7f, "near fore held clear of the plinth");

  // Site: within the survey tolerance, clear of the hotel, mapped walks, roads and parked cars.
  require(std::hypot(st::site.x - st::survey.x, st::site.z - st::survey.z) <= 3.5f, "site within 3.5 m of the survey fit");
  std::vector<Vec3> bed;
  for (Vec3 q : st::bedRing(8)) bed.push_back(st::toWorld(q));
  const Way* hotel = nullptr;
  for (const Way& w : map.ways) if (w.id == 10705010) hotel = &w;
  require(hotel != nullptr, "hotel ring");
  float wall = 1e9f, walk = 1e9f, cars = 1e9f;
  if (hotel) {
    for (Vec3 q : bed) { require(!inside(hotel->pts, q.x, q.z), "bed outside the hotel"); wall = std::min(wall, ringDist(hotel->pts, q)); }
    for (const Vertex& v : bronze.v) {
      Vec3 q = world(nearI, v.p);
      require(!inside(hotel->pts, q.x, q.z), "bronze outside the hotel");
      wall = std::min(wall, ringDist(hotel->pts, q));
    }
  }
  for (const Way& w : map.ways) {
    if (w.get("pearl") != "path" || w.pts.size() < 2) continue;
    float half = 1;
    for (size_t i = 0; i + 1 < w.pts.size(); ++i)
      for (Vec3 q : bed) {
        float d = segDist(q, w.pts[i], w.pts[i + 1]) - half;
        if (d < walk) walk = d;
      }
    for (const Vec3& q : w.pts) require(!inside(bed, q.x, q.z), "no mapped walk inside the bed");
  }
  RoadFootprint roads(map);
  for (Vec3 q : bed) require(!roads.onCarriageway(q.x, q.z), "bed off the carriageway");
  Motion motion;
  motion.init(map);
  for (const TrafficCar& c : motion.parked()) cars = std::min(cars, ringDist(bed, c.pose.p) - (inside(bed, c.pose.p.x, c.pose.p.z) ? 99.f : 0.f));
  std::printf("clearance: hotel %.2f m, walk edge %.2f m, parked car centre %.2f m\n", wall, walk, cars);
  require(wall > 2.0f, "2 m clear of the hotel footprint");
  require(walk > .2f, "bed clear of the mapped walk edges");
  require(cars > 3.0f, "bed clear of parked cars");

  // Other layers: nothing planted inside the bed; moved palms clear.
  Scene site, marks;
  buildLandscape(site, map);
  buildLandmarks(marks, map);
  int intruders = 0;
  std::vector<Vec3> trunks;
  for (const Scene* sc : {&site, &marks})
    for (const Instance& o : sc->objects) {
      if (o.nearD > 0 || std::hypot(o.p.x - st::site.x, o.p.z - st::site.z) > 45) continue;
      if (sc == &marks && std::hypot(o.p.x - st::site.x, o.p.z - st::site.z) < .01f) continue;
      Vec3 l, h;
      Geo::bounds(sc->meshes[o.mesh], l, h);
      bool small = h.x - l.x < 9 && h.z - l.z < 9;
      if (small && (inside(bed, o.p.x, o.p.z) || ringDist(bed, o.p) < .6f)) { ++intruders; std::printf("  intruder at %.2f %.2f\n", o.p.x, o.p.z); }
      if (small) trunks.push_back(o.p);
    }
  require(intruders == 0, "no plants, lamps or furniture inside the horse bed");
  for (Vec3 palm : {Vec3{-66.0f, 0, -731.6f}, Vec3{-62.4f, 0, -731.3f}}) {
    int close = 0;
    for (Vec3 t : trunks) { float d = std::hypot(t.x - palm.x, t.z - palm.z); if (d > .05f && d < 2.6f) ++close; }
    require(close == 0, "moved palm clear of other trunks and posts");
    float edge = 1e9f;
    for (const Way& w : map.ways)
      if (w.get("pearl") == "path")
        for (size_t i = 0; i + 1 < w.pts.size(); ++i) edge = std::min(edge, segDist(palm, w.pts[i], w.pts[i + 1]) - 1);
    require(edge > 1.15f, "moved palm planter off the walk");
    if (hotel) require(!inside(hotel->pts, palm.x, palm.z) && ringDist(hotel->pts, palm) > 2.5f, "moved palm off the hotel wall");
  }

  // Barriers ring the bed and keep cars out of the plinth.
  size_t own = scene.barriers.size();
  require(own >= 8, "bed kerb barriers");
  for (const RoadBarrier& b : scene.barriers) require(b.a.y >= st::hedgeTop - .01f && b.lowA < 0, "barrier spans hedge height");

  // Sight lines from the documented film eyes: no other object stands between
  // the eye and the barrel, neck and tail of the horse.
  struct Eye { const char* name; Vec3 p; float yaw; };
  Eye eyes[]{{"Q_3202", {-92.0f, 1.24f, -769.5f}, 162.6f}, {"west", {-116, 2.2f, -756}, 118}, {"east", {-71, 6.3f, -757}, -149}};
  Vec3 aims[]{st::toWorld({0, 7.8f, 0}), st::toWorld({0, 11, -4.8f}), st::toWorld({.2f, 7.5f, 9.2f})};
  for (const Eye& e : eyes) {
    int blocked = 0;
    for (Vec3 aim : aims)
      for (Vec3 t : trunks) {
        Vec3 a = e.p, b = aim;
        float along = ((t.x - a.x) * (b.x - a.x) + (t.z - a.z) * (b.z - a.z)) / ((b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z));
        if (along < .05f || along > .8f) continue;
        if (segDist(t, a, b) < 1.4f) ++blocked;
      }
    // The horse must lie inside the view cone.
    float yaw = e.yaw * 3.14159f / 180;
    Vec3 fwd{std::sin(yaw), 0, -std::cos(yaw)};
    Vec3 to = unit(Vec3{st::site.x - e.p.x, 0, st::site.z - e.p.z});
    std::printf("  %s: %d blocked sight lines, %.1f deg off axis\n", e.name, blocked, std::acos(std::clamp(dot(fwd, to), -1.f, 1.f)) * 57.3f);
    require(blocked == 0, std::string("clear sight line from ") + e.name);
    require(dot(fwd, to) > std::cos(.4f), std::string("horse in view from ") + e.name);
  }

  if (argc > 2 && std::string(argv[1]) == "--preview") {
    std::string dir = argv[2];
    std::vector<size_t> all{0, 2, 3}, farOnly{1, 2};
    Vec3 c = st::site;
    auto at = [&](float bearingDeg, float dist, float h) {
      float b = bearingDeg * 3.14159f / 180;
      return Vec3{c.x + std::sin(b) * dist, h, c.z - std::cos(b) * dist};
    };
    auto look = [&](Vec3 e) { return std::atan2(c.x - e.x, -(c.z - e.z)) * 57.2958f; };
    float hd = st::heading * 57.2958f;
    View views[]{{"q3202", {-92.0f, 1.24f, -769.5f}, 162.6f, 5.4f, 26.2f}, {"q3202w", {-92.0f, 1.24f, -769.5f}, 165, 11, 40},
                 {"right", at(hd + 90, 34, 7), 0, 0, 34}, {"left", at(hd - 90, 34, 7), 0, 0, 34},
                 {"rear", at(hd + 180, 30, 8), 0, 0, 40}, {"front", at(hd + 25, 28, 8), 0, 0, 42},
                 {"west", {-116, 2.2f, -756}, 118, 9, 40}};
    for (View& v : views) {
      if (std::string(v.name).find("q3202") == 0 || std::string(v.name) == "west") {}
      else { v.yawDeg = look(v.eye); v.pitchDeg = std::atan2(7.0f - v.eye.y, std::hypot(c.x - v.eye.x, c.z - v.eye.z)) * 57.3f; }
      renderMonument(scene, all, v, dir + "/" + v.name + ".ppm");
    }
    // Close-ups for anatomy review: head, chest and fore legs, tail.
    struct Close { const char* name; Vec3 eye, aim; float vfov; };
    Close closes[]{{"head", st::toWorld({9, 13, -11}), st::toWorld(st::turnHead({0, 12.9f, -6})), 22},
                   {"chest", st::toWorld({11, 6, -9}), st::toWorld({0, 5.5f, -4}), 34},
                   {"tail", st::toWorld({11, 7, 11}), st::toWorld({0, 7, 8.5f}), 34},
                   {"hooves", st::toWorld({7, 2.6f, -7}), st::toWorld({0, 2.2f, -3}), 34}};
    for (const Close& k : closes) {
      Vec3 d = k.aim - k.eye;
      View v{k.name, k.eye, std::atan2(d.x, -d.z) * 57.2958f, std::atan2(d.y, std::hypot(d.x, d.z)) * 57.2958f, k.vfov};
      renderMonument(scene, all, v, dir + "/" + v.name + ".ppm");
    }
    View far{"farlod", at(hd + 90, 34, 7), 0, 0, 34};
    far.yawDeg = look(far.eye);
    renderMonument(scene, farOnly, far, dir + "/farlod.ppm");
  }
  std::printf(failures ? "malaz horse: %d failures\n" : "malaz horse: ok\n", failures);
  return failures ? 1 : 0;
}
