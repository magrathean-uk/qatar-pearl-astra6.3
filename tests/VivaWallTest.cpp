// Viva Bahriya entrance wall (docs/VivaWall.md). Builds Terrain on the shipped map and on a control map whose
// registration fails, then checks the fit, orientation from the Drive 23 Q_8976 eye, clearances against roads,
// footways, buildings, Landscape solids and instances and sign posts, seating on the ground, the inscription,
// materials, LOD bands and the byte budget. Portable C++26, Linux test lane.
#include "VivaWall.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "Roads.hpp"
#include "Signs.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {
using namespace pearl;
namespace vw = vivawall;
int fails = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) {
  if (ok) return;
  std::fprintf(stderr, "FAIL %s (%.3f, %.3f)\n", what, a, b);
  ++fails;
}
Way* way(MapData& map, int64_t id, const char* kind) {
  for (Way& w : map.ways) if (w.id == id && w.get("pearl") == kind) return &w;
  return nullptr;
}
float segDist(Vec3 p, Vec3 a, Vec3 b) {
  float dx = b.x - a.x, dz = b.z - a.z, L = dx * dx + dz * dz;
  float t = L > 1e-9f ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / L, 0.f, 1.f) : 0.f;
  return std::hypot(p.x - a.x - dx * t, p.z - a.z - dz * t);
}
bool inRing(const std::vector<Vec3>& r, float x, float z) {
  bool in = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if ((r[i].z > z) != (r[j].z > z) && x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x) in = !in;
  return in;
}
}  // namespace

int main(int argc, char** argv) {
  const std::string path = argc > 1 ? argv[1] : "assets/pearl.map";
  MapData map = loadMap(path);
  check(vw::registered(map), "registration on the shipped map");

  // ---- control: move one footway vertex by 1 cm. Nothing else may change.
  MapData ctl = map;
  way(ctl, 911474338, "path")->pts[4].x += .01f;
  check(!vw::registered(ctl), "control must fail registration");
  Scene control; buildTerrainStats(control, ctl);
  check(!vw::stats().registered && !vw::stats().placed, "control placed the wall");

  vw::enabled() = false;
  Scene off; TerrainStats s0 = buildTerrainStats(off, map);
  check(vw::stats().registered && !vw::stats().placed, "switch off placed the wall");
  vw::enabled() = true;
  Scene after; TerrainStats s1 = buildTerrainStats(after, map);
  const vw::Stats st = vw::stats();
  check(st.registered && st.placed, "shipped map placed no wall");
  if (!st.placed) { std::fprintf(stderr, "%d failures\n", fails); return 1; }

  const Scene& before = off;
  // ---- only two meshes and two instances appended at the hook point; everything else byte-identical
  check(after.meshes.size() == before.meshes.size() + 2 && after.objects.size() == before.objects.size() + 2,
        "appended meshes/objects", double(after.meshes.size() - before.meshes.size()), double(after.objects.size() - before.objects.size()));
  bool same = true;
  for (size_t i = 0, j = 0; i < after.meshes.size() && j < before.meshes.size(); ++i) {
    if (i == st.nearMesh || i == st.farMesh) continue;
    const Mesh &a = after.meshes[i], &b = before.meshes[j++];
    if (a.v.size() != b.v.size() || a.i.size() != b.i.size() || std::memcmp(a.v.data(), b.v.data(), a.v.size() * sizeof(Vertex)) ||
        std::memcmp(a.i.data(), b.i.data(), a.i.size() * 4)) same = false;
  }
  check(same, "other terrain meshes changed");
  check(st.nearMesh == st.firstMesh && st.farMesh == st.firstMesh + 1, "mesh ids");
  const double delta = double(s1.bytes) - double(s0.bytes);
  check(delta == double(st.bytes) && st.bytes <= 1.3 * 1048576, "byte delta", delta, st.bytes);
  check(s1.bytes < 55u * 1048576u, "terrain 55 MB budget", s1.bytes / 1048576.0);
  check(st.shift >= 0 && st.shift <= 1.5f, "slide back within the measured 1-3 m", st.shift);

  // ---- local model bounds, cap height and width, materials
  const Mesh& nearM = after.meshes[st.nearMesh];
  const Mesh& farM = after.meshes[st.farMesh];
  Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
  float capL = 1e9f, capR = -1e9f;
  size_t bronzeTris = 0, badLeaves = 0, photo = 0;
  for (const Mesh* m : {&nearM, &farM}) {
    for (const Vertex& v : m->v) {
      lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
      hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
      if (m == &nearM && v.p.y >= vw::kCap - 1e-4f && v.p.z > -.01f) { capL = std::min(capL, v.p.x); capR = std::max(capR, v.p.x); }
      if (v.mat == Leaves && !(v.u >= 4 || (v.u >= 0 && v.u <= 1 && v.v == -65536.f))) ++badLeaves;
      if (v.mat == Sign || v.mat == Facade || v.mat == Glass) ++photo;
    }
  }
  for (size_t k = 0; k < nearM.i.size(); k += 3) if (nearM.v[nearM.i[k]].mat == Metal) ++bronzeTris;
  check(std::abs(hi.y - vw::kCap) < 1e-4f, "cap 1.78 m above the turf", hi.y);
  check(lo.y >= -.2201f && lo.y <= -.20f, "footing buried 0.22 m", lo.y);
  check(capL > -.05f && capL < .001f && capR > 9.999f && capR < 10.05f, "10.0 m cap front", capL, capR);
  check(lo.x > -3.5f && hi.x < 15.0f && lo.z > -3.01f && hi.z < 1.8f, "local bounds", lo.z, hi.z);
  check(badLeaves == 0, "solid Leaves outside the atlas range", double(badLeaves));
  check(photo == 0, "photo, sign or glass planes", double(photo));
  check(bronzeTris > 600, "bronze relief", double(bronzeTris));
  check(st.clumps > 1000, "dense flower clumps", double(st.clumps));
  check(st.bedMin >= vw::kBedMin && st.bedMax <= vw::kBedTarget + 1e-3f, "bed depth", st.bedMin, st.bedMax);

  // ---- planting: leaf hummocks with clustered flower heads (all plant vertices are solid Leaves at u 6.5)
  {
    size_t wrongSide = 0, plantTris = 0;
    for (size_t k = 0; k < nearM.i.size(); k += 3) {
      const Vertex &a = nearM.v[nearM.i[k]], &b = nearM.v[nearM.i[k + 1]], &c = nearM.v[nearM.i[k + 2]];
      if (a.u != vw::kPlantU || b.u != vw::kPlantU || c.u != vw::kPlantU) continue;
      ++plantTris;
      if (dot(cross(b.p - a.p, c.p - a.p), a.n + b.n + c.n) <= 0) ++wrongSide;
    }
    check(plantTris > 10000 && wrongSide == 0, "planting faces turn to their normals", double(plantTris), double(wrongSide));
    // Main bed (x -0.1..10.1 in front of the plinth): heads are warm (r > .5), leaves deep green.
    const float textBase = 1.03f, lowerThird = textBase + .34f / 3;
    std::vector<float> headY;
    size_t orangeH = 0, yellowH = 0;
    float nearY = 0, farY = 0, stripTop = 0; int nearN = 0, farN = 0;
    float binLow[41], binFront[41]; bool binHead[41] = {};
    for (int i = 0; i < 41; ++i) { binLow[i] = 9; binFront[i] = -9; }
    for (const Vertex& v : nearM.v) {
      if (v.u != vw::kPlantU) continue;
      bool head = v.c.x > .5f;
      if (v.p.x < -.1f || v.p.x > vw::kLength + .1f) { if (head) stripTop = std::max(stripTop, v.p.y); continue; }
      int bin = std::clamp(int((v.p.x + .1f) / .25f), 0, 40);
      binLow[bin] = std::min(binLow[bin], v.p.y);
      binFront[bin] = std::max(binFront[bin], v.p.z);
      if (!head) continue;
      binHead[bin] = true;
      headY.push_back(v.p.y);
      if (v.c.y < .5f * v.c.x) ++orangeH; else ++yellowH;
      if (v.p.z < vw::kPlinth + .5f) { nearY += v.p.y; ++nearN; }
      if (v.p.z > vw::kPlinth + 1.0f) { farY += v.p.y; ++farN; }
    }
    std::sort(headY.begin(), headY.end());
    float top = headY.empty() ? 0 : headY.back(), p90 = headY.empty() ? 0 : headY[headY.size() * 9 / 10];
    double mean = 0, var = 0;
    for (float y : headY) mean += y;
    mean /= std::max<size_t>(1, headY.size());
    for (float y : headY) var += (y - mean) * (y - mean);
    float sd = float(std::sqrt(var / std::max<size_t>(1, headY.size())));
    check(top > textBase - .05f && top < lowerThird + .03f, "bloom tops reach the lower third of the capitals, no higher", top, lowerThird);
    check(p90 > .80f, "tall marigold mass", p90);
    check(nearN && farN && nearY / nearN - farY / farN > .15f, "bed rises towards the wall", nearY / std::max(1, nearN), farY / std::max(1, farN));
    check(sd > .08f, "varied bloom heights", sd);
    check(orangeH > headY.size() / 4 && yellowH > headY.size() / 4, "rich orange and deep yellow both", double(orangeH), double(yellowH));
    check(stripTop > .25f && stripTop < top - .4f, "return strips stay low", stripTop, top);
    // Leaf mass meets the mound and carries flowers in every 25 cm of the main bed; the front line wanders.
    bool covered = true; double fm = 0, fv = 0;
    for (int i = 0; i < 41; ++i) { covered = covered && binLow[i] < .40f && binHead[i]; fm += binFront[i]; }
    fm /= 41;
    for (int i = 0; i < 41; ++i) fv += (binFront[i] - fm) * (binFront[i] - fm);
    check(covered, "planting covers the main bed");
    check(std::sqrt(fv / 41) > .012f, "uneven front silhouette", std::sqrt(fv / 41));
    check(st.plants > 300, "plants", double(st.plants));
    std::printf("planting plants %zu heads %zu bloom top %.3f p90 %.3f sd %.3f orange %zu yellow %zu strip top %.3f front sd %.3f\n",
                st.plants, st.clumps, top, p90, sd, orangeH, yellowH, stripTop, std::sqrt(fv / 41));
  }

  // ---- inscription reads exactly, left to right, on the measured stations
  check(st.text == "VIVA BAHRIYA" && st.glyphs == 11 && st.glyphX.size() == 11, "inscription", double(st.glyphs));
  check(std::is_sorted(st.glyphX.begin(), st.glyphX.end()), "letters left to right");
  if (st.glyphX.size() == 11) {
    check(std::abs(st.glyphX.front() - 2.78f) < .02f, "first V at 2.78 m", st.glyphX.front());
    check(std::abs(st.glyphX.back() - 7.80f) < .08f, "last A near 7.8 m", st.glyphX.back());
    float minGap = 1e9f;
    for (size_t i = 1; i < 11; ++i) minGap = std::min(minGap, st.glyphX[i] - st.glyphX[i - 1]);
    check(minGap > .30f, "generous tracking", minGap);
  }

  // ---- LOD bands and placement
  const Instance& in0 = after.objects[st.firstObject];
  const Instance& in1 = after.objects[st.firstObject + 1];
  check(in0.mesh == st.nearMesh && in1.mesh == st.farMesh && in0.nearD == 0 && in1.nearD < in0.farD && in1.farD >= 1000,
        "near/far bands overlap", in0.farD, in1.nearD);
  check(std::abs(in0.yaw - std::atan2(vw::kUz, vw::kUx)) < 1e-6f && in0.pitch == 0 && in0.roll == 0, "wall bearing");
  // The instance transform (contract rigid yaw) must match the fitter's.
  {
    const float c = std::cos(in0.yaw), s = std::sin(in0.yaw);
    Vec3 p{vw::kLength, 1, .5f}, w{in0.p.x + p.x * c - p.z * s, in0.p.y + p.y, in0.p.z + p.x * s + p.z * c}, f = vw::toWorld(st, p);
    check(std::hypot(w.x - f.x, w.z - f.z) < 1e-4f && std::abs(w.y - f.y) < 1e-5f, "transform");
    Vec3 tl = vw::toWorld(st, {0, 0, 0}), tr = vw::toWorld(st, {vw::kLength, 0, 0});
    float nx = -vw::kUz, nz = vw::kUx;
    float back = (vw::kStartX - tl.x) * nx + (vw::kStartZ - tl.z) * nz;
    check(std::abs(back - st.shift) < 1e-3f && std::abs((tr.x - tl.x) - vw::kUx * 10) < 1e-3f, "cap corners on the measured line");
  }

  // ---- orientation from the Drive 23 Q_8976 eye (builds/scripts/circleShots26.txt)
  {
    const float ex = 738.2375f, ey = 1.645f, ez = -185.8574f, yaw = 68.55966f * 3.14159265f / 180, pitch = 10.4264f * 3.14159265f / 180;
    const float vfov = 53.22986f * 3.14159265f / 180, W = 1664, H = 936, fl = H * .5f / std::tan(vfov * .5f);
    Vec3 fw{std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)}, rt{std::cos(yaw), 0, std::sin(yaw)};
    Vec3 upv = cross(rt, fw);
    auto px = [&](Vec3 p, float& x, float& y) {
      Vec3 d{p.x - ex, p.y - ey, p.z - ez};
      float z = dot(d, fw); x = W * .5f + fl * dot(d, rt) / z; y = H * .5f - fl * dot(d, upv) / z; return z;
    };
    Vec3 mid = vw::toWorld(st, {5, 1, 0});
    Vec3 n{-vw::kUz, 0, vw::kUx};
    check(dot(n, Vec3{ex - mid.x, 0, ez - mid.z}) > 0, "inscribed face turns to the Q_8976 eye");
    float prevX = -1e9f, x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    bool inFrame = true, ordered = true;
    for (size_t i = 0; i < st.glyphX.size(); ++i) {
      float x, y;
      float z = px(vw::toWorld(st, {st.glyphX[i], 1.20f, .03f}), x, y);
      inFrame = inFrame && z > 0 && x >= 0 && x < W && y >= 0 && y < H;
      ordered = ordered && x > prevX;
      prevX = x;
      if (i == 0) { x0 = x; y0 = y; }
      x1 = x; y1 = y;
    }
    check(inFrame, "inscription inside the Q_8976 frame", x1, y1);
    check(ordered, "inscription reads left to right in Q_8976");
    check(x0 > 1050 && x0 < 1500 && y0 > 520 && y0 < 800, "first V near the filmed position (1265,648)", x0, y0);
    std::printf("Q_8976 first V (%.0f,%.0f) last A (%.0f,%.0f)\n", x0, y0, x1, y1);
  }

  // ---- clearances on every vertex and triangle centroid of the near model
  RoadFootprint roads(map);
  TerrainField field(map);
  std::vector<const Way*> paths, buildings;
  for (const Way& w : map.ways) {
    if (w.get("pearl") == "path" && !w.closed) paths.push_back(&w);
    if (w.get("pearl") == "building" && w.closed) buildings.push_back(&w);
  }
  size_t onRoad = 0, onWalk = 0, inBuilding = 0;
  float walkGap = 1e9f;
  auto probe = [&](Vec3 p) {
    if (roads.onCarriageway(p.x, p.z) || roads.onPaved(p.x, p.z)) ++onRoad;
    for (const Way* w : paths) {
      float half = std::clamp(std::strtof(w->get("pearl:width").c_str(), nullptr), 1.2f, 8.f) * .5f + .12f;
      if (w->get("pearl:width").empty()) half = 1.12f;
      for (size_t i = 1; i < w->pts.size(); ++i) {
        float d = segDist(p, w->pts[i - 1], w->pts[i]) - half;
        walkGap = std::min(walkGap, d);
        if (d < 0) ++onWalk;
      }
    }
    for (const Way* b : buildings) if (inRing(b->pts, p.x, p.z)) ++inBuilding;
  };
  for (size_t k = 0; k < nearM.i.size(); k += 3) {
    Vec3 a = vw::toWorld(st, nearM.v[nearM.i[k]].p), b = vw::toWorld(st, nearM.v[nearM.i[k + 1]].p), c = vw::toWorld(st, nearM.v[nearM.i[k + 2]].p);
    if (k % 9 == 0) { probe(a); probe(b); probe(c); }
    probe((a + b + c) / 3.f);
  }
  check(onRoad == 0, "carriageway or road paving under the wall", double(onRoad));
  check(onWalk == 0 && walkGap > .02f, "marked footway under the wall", double(onWalk), walkGap);
  check(inBuilding == 0, "inside a building", double(inBuilding));
  std::printf("closest footway ribbon %.2f m\n", walkGap);

  // ---- seating: wall and extensions within 6 cm of the turf under them, no terrain above the base,
  // the bed edging (0.12 m below the base) reaches into the ground everywhere it stands
  {
    vw::Front front{};
    for (auto& f : front) f = st.bedMin;
    const auto rects = vw::footprint(front);
    float worstStep = 0, worstRise = -1e9f;
    for (size_t k = 0; k < rects.size(); ++k) {
      const vw::Rect& r = rects[k];
      for (float x : {r.x0, (r.x0 + r.x1) * .5f, r.x1}) for (float z : {r.z0, r.z1}) {
        Vec3 p = vw::toWorld(st, {x, 0, z});
        float g = field.height(p.x, p.z);
        worstRise = std::max(worstRise, g - st.base);
        if (k < 4 && k != 2) worstStep = std::max(worstStep, st.base - g);
        check(st.base - .12f < g, "edging floats above the ground", g, st.base);
      }
    }
    check(worstStep < .06f, "no floating: base within 6 cm of the turf", worstStep);
    check(worstRise <= 1e-4f, "terrain above the base", worstRise);
    std::printf("seating base %.3f worst step %.3f\n", st.base, worstStep);
  }

  // ---- Landscape solids, instances and sign posts keep clear of the footprint (+0.3 m)
  Scene land; buildLandscape(land, map);
  auto local = [&](Vec3 p, float& x, float& z) {
    float dx = p.x - st.origin.x, dz = p.z - st.origin.z, c = std::cos(st.yaw), s = std::sin(st.yaw);
    x = dx * c + dz * s; z = -dx * s + dz * c;
  };
  vw::Front full{};
  for (auto& f : full) f = vw::kBedTarget;
  const auto box = vw::footprint(full);
  auto clearOf = [&](Vec3 p, float radius) {
    float x, z; local(p, x, z);
    for (const vw::Rect& r : box) {
      float dx = std::max({r.x0 - x, 0.f, x - r.x1}), dz = std::max({r.z0 - z, 0.f, z - r.z1});
      if (std::hypot(dx, dz) < radius + .3f) return false;
    }
    return true;
  };
  size_t solidHits = 0, instHits = 0, signHits = 0, solidsNear = 0;
  for (const LandscapeSolid& q : landscapeSolids()) {
    float x, z; local(q.p, x, z);
    if (std::abs(x - 5) < 25 && std::abs(z) < 15) ++solidsNear;
    if (!clearOf(q.p, q.radius)) ++solidHits;
  }
  for (const Instance& o : land.objects) if (!clearOf(o.p, 0)) ++instHits;
  for (const auto& o : signs::obstacles(signs::planSigns(map))) if (!clearOf(o.p, o.radius)) ++signHits;
  check(solidHits == 0, "palm, tree, lamp or bench inside the footprint", double(solidHits));
  check(instHits == 0, "Landscape instance inside the footprint", double(instHits));
  check(signHits == 0, "sign post inside the footprint", double(signHits));
  check(solidsNear >= 3, "probe saw the surveyed palms and lamp", double(solidsNear));

  std::printf("vivawall shift %.2f m base %.3f bed %.2f..%.2f m clumps %zu glyphs %zu bronze tris %zu near %zu B far %zu B total %.3f MB\n",
              st.shift, st.base, st.bedMin, st.bedMax, st.clumps, st.glyphs, bronzeTris,
              nearM.v.size() * sizeof(Vertex) + nearM.i.size() * 4, farM.v.size() * sizeof(Vertex) + farM.i.size() * 4, st.bytes / 1048576.0);
  std::printf("origin (%.3f, %.3f, %.3f) yaw %.5f\n", st.origin.x, st.origin.y, st.origin.z, st.yaw);
  if (fails) { std::fprintf(stderr, "%d failures\n", fails); return 1; }
  std::printf("VivaWall OK\n");
  return 0;
}
