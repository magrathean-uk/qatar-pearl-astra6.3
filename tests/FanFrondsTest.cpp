// Street 201 fan templates before placement. The map, wind and absolute
// clearance checks stay in WashingtoniaTest.cpp.
#include "Geo.hpp"
#include "Landscape.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace pearl;
using namespace pearl::landscape;

namespace {
void require(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "Fan fronds: %s\n", what);
    std::exit(1);
  }
}

// Each pair of neighbouring radial edges comes from a triangle incident
// on the blade root. Compare real distances and angles in the blade plane,
// independent of the number and length of the terminal teeth.
struct FanShape {
  int notches = 0, divided = 0, uneven = 0, tilted = 0;
};

FanShape fanShape(const Mesh& m) {
  FanShape result;
  std::vector<std::vector<uint32_t>> rims(m.v.size());
  for (size_t j = 0; j < m.i.size(); j += 3) {
    for (int e = 0; e < 3; ++e) {
      uint32_t i = m.i[j + e];
      if (m.v[i].mat != Leaves || m.v[i].v != .05f) continue;
      rims[i].push_back(m.i[j + (e + 1) % 3]);
      rims[i].push_back(m.i[j + (e + 2) % 3]);
    }
  }
  for (size_t i = 0; i < rims.size(); ++i) {
    auto& rim = rims[i];
    if (rim.empty()) continue;
    std::sort(rim.begin(), rim.end(), [&](auto a, auto b) { return m.v[a].u < m.v[b].u; });
    rim.erase(std::unique(rim.begin(), rim.end()), rim.end());
    const Vertex& root = m.v[i];
    auto ray = [&](size_t j) {
      Vec3 p = m.v[rim[j]].p - root.p;
      return p - root.n * dot(p, root.n);
    };
    int notches = 0;
    float small = 10, large = 0;
    for (size_t j = 1; j < rim.size(); ++j) {
      Vec3 a = ray(j - 1), b = ray(j);
      if (j + 1 < rim.size() && length(b) < .6f * std::min(length(a), length(ray(j + 1)))) ++notches;
      // Measure pleat spacing away from the sides of any deep tear.
      if (std::min(length(a), length(b)) < .7f * std::max(length(a), length(b))) continue;
      float angle = std::atan2(length(cross(a, b)), dot(a, b));
      small = std::min(small, angle);
      large = std::max(large, angle);
    }
    // Difference between the vertical components of the two outer rays.
    if (std::abs(unit(ray(0)).y - unit(ray(rim.size() - 1)).y) > .55f) ++result.tilted;
    result.notches += notches;
    if (notches) ++result.divided;
    if (large > 1.45f * small) ++result.uneven;
  }
  return result;
}

// Three Washingtonia draws from Landscape.cpp palmSpecOf. The last is
// limewashed after makePalm. Stems two and four share the tall template.
struct Stock {
  int variant;
  PalmSpec palm;
  float top;
  size_t triangles[3], bytes[3];
};
constexpr Stock stock[] = {
    {2, {.height = 9.6f, .baseR = .3252f, .bend = .4516f, .seed = 562}, 12.08818f,
     {4542, 1110, 301}, {251592, 69384, 22476}},
    {3, {.height = 11.6f, .baseR = .3492f, .bend = .6154f, .seed = 593}, 14.36350f,
     {4884, 1174, 301}, {265200, 71880, 22476}},
    {6, {.height = 9.6f, .baseR = .3252f, .bend = .55f, .seed = 688}, 12.02071f,
     {4472, 1110, 301}, {247392, 69384, 22476}},
};

void check(const Stock& tree) {
  std::vector<Vec3> previous;
  for (int lod = 0; lod < 3; ++lod) {
    Mesh m = makePalm(tree.palm, lod);
    const auto error = Geo::validate(m);
    require(error.empty(), error.c_str());
    if (!lod) {
      // placeKey1 scales the entire stem from this maximum. Checking the
      // surveyed top after that scaling alone would miss a resized trunk.
      Vec3 lo, hi;
      Geo::bounds(m, lo, hi);
      require(std::abs(hi.y - tree.top) < .001f, "changed stem scale");
    }
    size_t bytes = sizeof(Vertex) * m.v.size() + sizeof(uint32_t) * m.i.size();
    std::vector<Vec3> roots;
    for (const Vertex& v : m.v) {
      if (v.mat != Leaves || v.v != .05f) continue;
      roots.push_back(v.p);
      if (lod) require(std::any_of(previous.begin(), previous.end(), [&](Vec3 p) {
        return length(v.p - p) < .0001f;
      }), "stalk jumped or appeared on thinning");
    }
    FanShape shape = fanShape(m);
    std::printf("variant %d L%d: %zu roots, %d deep cuts on %d fans, %d uneven, %d tilted, "
                "%zu triangles, %zu bytes\n", tree.variant, lod, roots.size(), shape.notches,
                shape.divided, shape.uneven, shape.tilted, m.i.size() / 3, bytes);
    // The previous fans had zero deep tears, zero irregularly spaced
    // webs and at most two tilted blades at any level.
    constexpr int cuts[] = {85, 23, 3}, divided[] = {36, 23, 3};
    constexpr int uneven[] = {36, 23, 7}, tilted[] = {4, 3, 2};
    require(shape.notches >= cuts[lod] && shape.divided >= divided[lod], "missing deep tears");
    require(shape.uneven >= uneven[lod], "evenly spaced pleats");
    require(shape.tilted >= tilted[lod], "upright, uniform fans");
    require(m.i.size() / 3 <= tree.triangles[lod] && bytes <= tree.bytes[lod], "larger than previous stock");
    previous = std::move(roots);
  }
}
}  // namespace

int main() {
  for (const auto& tree : stock) check(tree);
}
