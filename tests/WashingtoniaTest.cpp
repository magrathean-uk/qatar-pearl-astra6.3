// Street 201 fan palms in the real landscape, including the wind applied in the vertex stage.
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "VergeTrees.hpp"
#include "World.hpp"
#include <bitset>
#include <cstdio>
#include <cstdlib>
using namespace pearl;

namespace wind {
using float3 = Vec3;
struct float2 { float x, y; };
using uint = unsigned;
using std::fabs;
using std::sin;
using std::sqrt;
inline float fract(float x) { return x - std::floor(x); }
inline float saturate(float x) { return std::clamp(x, 0.f, 1.f); }
inline float smoothstep(float a, float b, float x) {
  float t = saturate((x - a) / (b - a));
  return t * t * (3 - 2 * t);
}
#include "Breeze.metal.h"
}

namespace {
void require(bool ok, const char* message) {
  if (!ok) {
    std::fprintf(stderr, "Washingtonia: %s\n", message);
    std::exit(1);
  }
}

// Orthographic cut across the hanging skirt seen from the approach. Count the
// union of the projected leaf triangles, so double layers cannot hide open gaps.
float coverage(const Mesh& m, float y, float radius, Vec3 centre = {}) {
  std::bitset<128> hits;
  for (size_t j = 0; j < m.i.size(); j += 3) {
    if (m.v[m.i[j]].mat != Leaves) continue;
    float lo = 1e3f, hi = -1e3f;
    for (int e = 0; e < 3; ++e) {
      Vec3 a = m.v[m.i[j + e]].p, b = m.v[m.i[j + (e + 1) % 3]].p;
      if ((a.y < y) == (b.y < y)) continue;
      Vec3 p = a + (b - a) * ((y - a.y) / (b.y - a.y));
      float x = 63.5f + 64 * dot(p - centre, {.96f, 0, .28f}) / radius;
      lo = std::min(lo, x);
      hi = std::max(hi, x);
    }
    for (int x = std::max(0, int(std::ceil(lo))); x < 128 && x <= hi; ++x) hits.set(x);
  }
  return float(hits.count()) / hits.size();
}

// For each road segment take the plane tangent to its clearance envelope
// towards the foot. If every vertex clears it, so does each triangle interior.
float margin(const Mesh& m, Vec3 foot, const Way& road) {
  float best = 1e3f;
  for (size_t j = 1; j < road.pts.size(); ++j) {
    Vec3 v = foot - road.pts[j - 1], d = road.pts[j] - road.pts[j - 1];
    v.y = d.y = 0;
    if (dot(d, d) == 0) continue;
    Vec3 offset = v - d * std::clamp(dot(d, v) / dot(d, d), 0.f, 1.f);
    Vec3 normal = unit(offset);
    for (const auto& vertex : m.v) best = std::min(best, dot(offset + vertex.p, normal));
  }
  return best - roadHalfWidth(road);
}

// The blade starts inside the closed tip of its stalk. A solitary nearby
// vertex on an open tube would still allow light through the join.
bool insideStalk(const Mesh& m, Vec3 root) {
  for (size_t j = 0; j < m.i.size(); j += 3) {
    const Vertex& a = m.v[m.i[j]];
    if (a.mat != Bark || length(a.p - root) > .025f) continue;
    Vec3 b = m.v[m.i[j + 1]].p, c = m.v[m.i[j + 2]].p;
    Vec3 centre = (a.p + b + c) / 3.f - root;
    if (length(centre) < .02f && dot(unit(centre), unit(cross(b - a.p, c - a.p))) > .99f) return true;
  }
  return false;
}

// Check every corner, including the narrowest forks, against the normals used
// for lighting. Use relative positions to retain precision at the smallest cuts.
float breeze(const Mesh& m, Vec3 foot) {
  float worst = 1, motion = 0;
  std::vector<Vec3> p(m.v.size());
  for (float t : {-1.f, 0.f, .37f, 1.56f, 7.32f, 21.83f, 48.f}) {
    for (size_t i = 0; i < p.size(); ++i) {
      const Vertex& v = m.v[i];
      Vec3 delta = t < 0 ? Vec3{} : wind::pearlBreeze(v.p, foot, {}, {v.u, v.v}, v.mat, t);
      if (v.mat == Bark || v.v < .051f) require(length(delta) < .0001f, "moving attachment");
      motion = std::max(motion, length(delta));
      p[i] = v.p + delta;
    }
    for (size_t j = 0; j < m.i.size(); j += 3) {
      Vec3 a = p[m.i[j]], b = p[m.i[j + 1]], c = p[m.i[j + 2]];
      Vec3 n = cross(b - a, c - a);
      require(length(n) > 1e-5f, "collapsed triangle");
      for (int k = 0; k < 3; ++k) worst = std::min(worst, dot(unit(n), m.v[m.i[j + k]].n));
    }
  }
  require(worst > 0, "reversed corner under wind");
  require(motion <= PEARL_BREEZE_MAX && (!PEARL_BREEZE || motion > .003f), "incorrect tip weighting");
  return worst;
}

void check(const Mesh& mesh, const Instance& in, int k, int lod, const Way& road) {
  const auto& stem = verge::kStems[k];
  const auto error = Geo::validate(mesh);
  require(error.empty(), error.c_str());
  Vec3 lo, hi;
  Geo::bounds(mesh, lo, hi);
  float top = hi.y * in.scale.y, reach = (hi.x - lo.x + hi.z - lo.z) * .25f * in.scale.x;
  Geo placed;
  placed.append(mesh, {}, in.yaw, in.scale);
  const auto& m = placed.m;
  std::vector<int> uses(m.v.size());
  for (auto i : m.i) ++uses[i];
  float edge = margin(m, in.p, road), low = top, dark = 1, light = 0;
  int roots = 0, tips = 0, hanging = 0;
  Vec3 heart{};
  for (size_t i = 0; i < m.v.size(); ++i) {
    const auto& v = m.v[i];
    for (float channel : {v.c.x, v.c.y, v.c.z}) require(channel >= 0 && channel <= 1, "invalid colour");
    if (v.mat == Bark) {
      if (v.p.y > .25f * top && v.p.y < .6f * top) {
        dark = std::min(dark, v.c.x);
        light = std::max(light, v.c.x);
      }
      continue;
    }
    require(v.mat == Leaves && v.u >= 0 && v.u <= 1 && v.v >= .05f && v.v <= .95f, "solid leaf UV");
    low = std::min(low, v.p.y);
    if (v.v == .05f) {
      ++roots;
      heart += v.p;
      require(insideStalk(mesh, mesh.v[i].p) && uses[i] >= 4, "unattached blade or unshared root");
    }
    if (v.v == .95f) {
      ++tips;
      require(uses[i] == 1, "tip must taper to a single point");
    }
  }
  for (size_t j = 0; j < m.i.size(); j += 3) {
    for (int e = 0; e < 3; ++e) {
      const auto& v = m.v[m.i[j + e]];
      if (v.mat != Leaves || v.v != .95f) continue;
      Vec3 a = m.v[m.i[j + (e + 1) % 3]].p, b = m.v[m.i[j + (e + 2) % 3]].p;
      Vec3 d = v.p - (a + b) * .5f;
      if (length(a - b) < .15f && d.y < -.24f && unit(d).y < -.85f) ++hanging;
    }
  }
  float fill = coverage(m, low + .24f * (top - low), .70f * reach);
  float alignment = breeze(m, in.p);
  size_t bytes = sizeof(Vertex) * m.v.size() + sizeof(uint32_t) * m.i.size();
  std::printf("stem %d L%d top %.3f reach %.3f road %.3f roots %d tips %d hanging %d fill %.2f "
              "minDot %.3f triangles %zu bytes %zu\n", k + 1, lod, top, reach, edge, roots, tips,
              hanging, fill, alignment, m.i.size() / 3, bytes);
  constexpr float oldReach[] = {2.556f, 2.506f, 2.127f, 2.630f};
  constexpr int minRoots[] = {38, 26, 15}, minTips[] = {1000, 250, 70};
  constexpr size_t oldBytes[][3] = {{276840, 75840, 24288}, {291432, 78336, 24288}};
  constexpr size_t oldTris[][3] = {{4582, 1120, 304}, {4966, 1184, 304}};
  require(bytes <= oldBytes[stem.var == 3][lod] && m.i.size() / 3 <= oldTris[stem.var == 3][lod], "stock budget");
  require(roots >= minRoots[lod] && tips >= minTips[lod], "sparse blades");
  // Probe the heart separately. The lower skirt can be dense even when
  // the distant stalks leave a window straight through the middle.
  heart = heart / float(roots);
  float cover = 0;
  for (int i = -4; i <= 4; ++i) cover += coverage(m, heart.y + i * .042f * reach, .20f * reach, heart);
  cover /= 9;
  std::printf("stem %d L%d heart %.3f lowest leaf %.3f\n", k + 1, lod, cover, low);
  constexpr float minHeart[] = {.95f, .85f, .84f};
  require(cover >= minHeart[lod], "open crown centre");
  require(edge > PEARL_BREEZE_MAX && std::fabs(top - stem.top) < .10f, "road clearance or height");
  if (!lod) {
    require(std::fabs(reach - oldReach[k]) < .14f, "crown spread");
    require(light - dark > .10f, "flat bark");
    require(hanging >= 650 && fill >= .85f, "open skirt or coarse fringe");
  }
}
}  // namespace

int main() {
  MapData map = loadMap("assets/pearl.map");
  auto road = std::find_if(map.ways.begin(), map.ways.end(), [](const Way& w) { return w.id == 256499053; });
  require(road != map.ways.end() && road->pts.size() > 1, "Street 201 missing");
  Scene scene;
  buildLandscape(scene, map);
  std::printf("Landscape %zu bytes\n", landscapeStats().meshBytes);
  require(landscapeStats().meshBytes < 35u * 1048576u, "landscape budget");
  for (int k = 0; k < 4; ++k) {
    const auto& st = verge::kStems[k];
    unsigned levels = 0;
    for (const auto& in : scene.objects) {
      if (std::hypot(in.p.x - st.x, in.p.z - st.z) > .02f) continue;
      int lod = in.nearD == 0 ? 0 : in.nearD < 100 ? 1 : 2;
      check(scene.meshes.at(in.mesh), in, k, lod, *road);
      levels |= 1u << lod;
    }
    require(levels == 7, "missing palm LOD");
  }
}
