// Phoenix crown shape and budgets. The surveyed sites scale the stem from
// the near mesh's peak. The two coarser bands must follow the same ribs.
#include "Geo.hpp"
#include "Landscape.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace pearl;
using namespace pearl::landscape;
namespace {
struct Stock {
  int id;
  float height, peak;
  size_t vertices[3], indices[3];
};
constexpr Stock dates[] = {
  {0, 5.2f, 7.67564f, {1849, 554, 252}, {7128, 1800, 696}},
  {1, 7.4f, 9.90905f, {2534, 650, 279}, {9828, 2184, 768}},
  {4, 8.4f, 11.08723f, {2476, 608, 252}, {9828, 2088, 696}},
  {5, 6.4f, 9.10622f, {2236, 662, 297}, {8736, 2184, 816}},
};

PalmSpec spec(Stock stock) {
  PalmSpec s;
  s.height = stock.height;
  s.baseR = 0.21f + 0.012f * s.height;
  s.bend = 0.25f + 0.07f * float(stock.id % 4) * s.height * 0.15f;
  s.frondLen = 3.3f + 0.045f * s.height;
  s.seed = 500 + 31 * stock.id;
  return s;
}

float radius(Vec3 p) { return std::hypot(p.x, p.z); }
struct Rib { Vec3 base, middle, tip, left, right; };

void check(Stock stock) {
  PalmSpec s = spec(stock);
  std::vector<Rib> previous;
  for (int lod = 0; lod < 3; lod++) {
    auto require = [&](bool ok, const char* what) {
      if (!ok) {
        std::fprintf(stderr, "date %d LOD%d: %s\n", stock.id, lod, what);
        std::exit(1);
      }
    };
    Mesh m = makePalm(s, lod);
    require(Geo::validate(m).empty(), "invalid geometry");
    require(m.v.size() <= stock.vertices[lod] && m.i.size() <= stock.indices[lod], "mesh growth");
    Vec3 lo, hi;
    Geo::bounds(m, lo, hi);
    require(std::abs(hi.y - stock.peak) < (lod ? 0.12f : 0.001f), "survey height changed");

    // The top pole of the solid heart sits on the axis of the crown shaft.
    Vec3 centre{};
    std::vector<Vertex> card;
    for (const auto& v : m.v) if (v.mat == Leaves) {
      if (v.u > 2) {
        require(v.u >= 2.005f && v.u <= 2.495f && v.v >= .005f && v.v <= .495f, "atlas bleed");
        card.push_back(v);
      } else if (v.p.y > centre.y) centre = v.p;
    }
    require(centre.y > s.height && centre.y < s.height + .6f, "solid heart height");
    for (const auto& v : m.v) if (v.mat == Leaves && v.u <= 1 && v.p.y >= s.height) {
      require(radius(v.p - centre) < .85f && v.c.y > .23f, "oversized or dark solid heart");
    }

    const int rows = 8 >> lod, stride = 3 * (rows + 1);
    require(card.size() >= size_t(16 * stride) && card.size() % stride == 0, "missing folded fronds");
    std::vector<Rib> ribs;
    int rising = 0, wide = 0, low = 0, curved = 0;
    float bottom = s.height, reach = 0;
    for (size_t k = 1; k < card.size(); k += stride) {
      const auto &a = card[k], &b = card[k + 3 * rows / 2], &c = card[k + 3 * rows];
      require(std::abs(a.v - .494f) < .001f && std::abs(c.v - .006f) < .001f &&
              std::abs(a.u - 2.25f) < .001f && std::abs(c.u - 2.25f) < .001f, "rib orientation");
      require(radius(a.p - centre) < .72f * s.baseR && std::abs(a.p.y - s.height) < .26f, "unseated stalk");
      Vec3 midpoint = (card[k + 3 * rows / 2 - 1].p + card[k + 3 * rows / 2 + 1].p) * .5f;
      require(length(b.p - midpoint) > .07f, "flat leaf");
      Vec3 tip = c.p - a.p, mid = b.p - a.p;
      curved += std::abs(cross(tip, mid).y) > .015f * radius(tip);
      rising += tip.y > 1.4f && c.c.z > .54f;
      wide += radius(tip) > 2.65f;
      low += c.p.y < s.height - 1.45f && radius(tip) > 1.1f && c.c.x > 1.08f * c.c.y;
      bottom = std::min(bottom, c.p.y);
      reach = std::max(reach, radius(c.p - centre));
      Rib rib{a.p, b.p, c.p, card[k + 3 * rows - 1].p, card[k + 3 * rows + 1].p};
      if (lod) {
        auto match = std::find_if(previous.begin(), previous.end(), [&](const Rib& r) {
          return length(a.p - r.base) + length(b.p - r.middle) + length(c.p - r.tip) < .001f;
        });
        require(match != previous.end(), "distance band moved a rib");
        // Lane fitting uses the near mesh. Two widened tip corners on the
        // short stock used to cut into the road only when seen at range.
        if (stock.id == 0) require(length(rib.left - match->left) + length(rib.right - match->right) < .001f,
                                   "short palm tip escaped the fitted outline");
      }
      ribs.push_back(rib);
    }
    int count = int(ribs.size());
    std::printf("date %d LOD%d: %d ribs, %d rising, %d wide, %d trailing, reach %.2f m, tip drop %.2f m\n",
                stock.id, lod, count, rising, wide, low, reach, s.height - bottom);
    require(curved * 4 >= count * 3, "no lateral bow");
    require(rising * 6 >= count && wide * 5 >= count, "sparse upper spray or short arms");
    require(reach > 3.f && reach < 4.65f, "radial envelope");
    if (stock.id != 0) require(low * 6 >= count && s.height - bottom > 2.f, "missing tawny lower row");
    previous = std::move(ribs);
  }
}
}  // namespace

int main() {
  for (Stock stock : dates) check(stock);
}
