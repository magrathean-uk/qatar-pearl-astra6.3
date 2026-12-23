#pragma once
// The street and the district at a point, for the window title and for the names
// of saved pictures (docs/controls.md). The names come from assets/pearl.map and
// are indexed once. Portable, header only.
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
namespace pearl::appplaces {
inline constexpr float kReach = 60;      // m: a named road farther away is not where the car is
inline constexpr float kCell = 64;       // m: grid cell, at least kReach, so that nine cells are enough
inline constexpr float kAcross = 12;     // m: added to a road at right angles, so a junction keeps the car's street
inline constexpr float kDistrict = 1000; // m: how far the name of a district carries
inline constexpr float kSame = 100;      // m: two district names this close are one place
static_assert(kReach <= kCell);
struct Place {
  std::string street, district; // empty when the map has no name near by
};
// The English name, or a name that needs no other alphabet.
inline std::string label(const Way &w) {
  std::string name = w.get("name:en");
  if (name.empty())
    name = w.get("name");
  const bool latin = std::all_of(name.begin(), name.end(), [](char c) { return (unsigned char)c < 128; });
  return latin ? name : std::string{};
}
class Index {
  struct Segment {
    Vec3 a, b;
    uint32_t name;
  };
  struct District {
    Vec3 p;
    std::string name;
  };
  std::vector<std::string> names;
  std::vector<Segment> segments;
  std::vector<District> districts;
  std::unordered_map<uint64_t, std::vector<uint32_t>> cells;
  static int cell(float v) { return int(std::floor(v / kCell)); }
  static uint64_t key(int x, int z) { return uint64_t(uint32_t(x)) << 32 | uint32_t(z); }

 public:
  void build(const MapData &map) {
    *this = {};
    for (const Way &w : map.ways) {
      const std::string kind = w.get("pearl");
      if (kind == "place") {
        const std::string type = w.get("place"), name = label(w);
        // A few shops carry a place tag with an address in it.
        if (w.pts.empty() || name.empty() || (type != "quarter" && type != "suburb" && type != "neighbourhood"))
          continue;
        const Vec3 p = w.pts[0];
        if (std::none_of(districts.begin(), districts.end(),
                         [&](const District &d) { return std::hypot(d.p.x - p.x, d.p.z - p.z) < kSame; }))
          districts.push_back({p, name});
      } else if (kind == "road") {
        const std::string name = label(w);
        if (name.empty())
          continue;
        names.push_back(name);
        for (size_t i = 1; i < w.pts.size(); ++i) {
          const Vec3 a = w.pts[i - 1], b = w.pts[i];
          for (int x = cell(std::min(a.x, b.x)); x <= cell(std::max(a.x, b.x)); ++x)
            for (int z = cell(std::min(a.z, b.z)); z <= cell(std::max(a.z, b.z)); ++z)
              cells[key(x, z)].push_back(uint32_t(segments.size()));
          segments.push_back({a, b, uint32_t(names.size() - 1)});
        }
      }
    }
  }
  // yaw: where the car points. Either direction along a road counts the same.
  Place at(const Vec3 &p, float yaw) const {
    Place out;
    const Vec3 ahead = forward(yaw);
    float best = 1e30f;
    for (int x = cell(p.x) - 1; x <= cell(p.x) + 1; ++x)
      for (int z = cell(p.z) - 1; z <= cell(p.z) + 1; ++z) {
        const auto found = cells.find(key(x, z));
        if (found == cells.end())
          continue;
        for (uint32_t i : found->second) {
          const Segment &s = segments[i];
          const float dx = s.b.x - s.a.x, dz = s.b.z - s.a.z, span = std::hypot(dx, dz);
          if (!(span > 0))
            continue;
          const float along = std::clamp(((p.x - s.a.x) * dx + (p.z - s.a.z) * dz) / (span * span), 0.f, 1.f);
          const float away = std::hypot(s.a.x + along * dx - p.x, s.a.z + along * dz - p.z);
          const float cost = away + kAcross * std::fabs(ahead.x * dz - ahead.z * dx) / span;
          if (away <= kReach && cost < best) {
            best = cost;
            out.street = names[s.name];
          }
        }
      }
    best = kDistrict;
    for (const District &d : districts) {
      const float away = std::hypot(d.p.x - p.x, d.p.z - p.z);
      if (away < best) {
        best = away;
        out.district = d.name;
      }
    }
    return out;
  }
};
inline std::string title(const Place &p) {
  if (p.street.empty() || p.district.empty() || p.street == p.district)
    return !p.street.empty() ? p.street : !p.district.empty() ? p.district : "The Pearl Qatar";
  return p.street + ", " + p.district;
}
// stamp: local date and time. copy: 1 for the first try, then 2, 3 for a name that is taken.
inline std::string pictureName(const Place &p, const std::string &stamp, int copy) {
  std::string name = (p.street.empty() ? title(p) : p.street) + " " + stamp;
  if (copy > 1)
    name += " " + std::to_string(copy);
  for (char &c : name)
    if (c == '/' || c == ':' || (unsigned char)c < 32)
      c = '-';
  return name + ".png";
}
} // namespace pearl::appplaces
