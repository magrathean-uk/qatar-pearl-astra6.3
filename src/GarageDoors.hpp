#pragma once
// Where service drives open the walls of the multi-storey car parks. Shared by the drawn openings (PearlGarages.hpp)
// and the walls the car meets (Motion.cpp), so a doorway that shows is a doorway that can be driven. docs/GarageKit.md.
#include "MotionRoad.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace pearl::garagedoors {
using Ring = std::vector<Vec3>;
struct Drive { Vec3 a, b; float half; bool first, last; int64_t id; };
// In wall coordinates: crossing point, half width of the opening along the wall and the distance from the wall to the
// nearer end of the drive (below zero when the drive runs on inside).
struct Meeting { float x, half, gap; };

inline bool garage(const Way& w) {
  return w.closed && w.pts.size() > 2 && w.get("pearl") == "building" && w.get("amenity") == "parking" &&
         w.get("parking") == "multi-storey" && motionTagNum(w, "pearl:min_height", 0) == 0 &&
         motionTagNum(w, "pearl:height", 12) >= 7;
}

// Some surveyed service stubs end at the footway, up to 3.28 m before the garage. Only a terminal approach from
// outside is extended to the wall.
inline constexpr float kReach = 3.4f, kShort = .12f;
inline bool meets(const Drive& lane, Vec3 a, Vec3 along, Vec3 out, float width, Meeting& m) {
  Vec3 d = lane.b - lane.a;
  float da = dot(lane.a - a, out), db = dot(lane.b - a, out);
  float span = std::abs(da - db);
  if (span < .01f || span < .52f * length(d)) return false;
  if (std::max(da, db) < -.08f || (da > kShort && db > kShort &&
      (std::min(da, db) > kReach || !(da < db ? lane.first : lane.last)))) return false;
  m.x = dot(lane.a + d * (da / (da - db)) - a, along);
  m.half = (lane.half + .29f) * length(d) / span;
  m.gap = std::min(da, db);
  return m.x >= -.3f && m.x <= width + .3f;
}

// Surface service drives within 4 m of a footprint.
inline std::vector<Drive> nearby(const MapData& map, const Ring& ring) {
  std::vector<Drive> result;
  Vec3 lo = ring[0], hi = lo;
  for (auto p : ring) {
    lo.x = std::min(lo.x, p.x); lo.z = std::min(lo.z, p.z);
    hi.x = std::max(hi.x, p.x); hi.z = std::max(hi.z, p.z);
  }
  for (const auto& r : map.ways) {
    if (r.get("pearl") != "road" || r.get("highway") != "service" ||
        r.get("area") == "yes" || r.get("tunnel") == "yes" || r.get("bridge") == "yes") continue;
    for (size_t j = 1; j < r.pts.size(); ++j) {
      Vec3 a = r.pts[j - 1], b = r.pts[j];
      if (std::max(a.x, b.x) < lo.x - 4 || std::min(a.x, b.x) > hi.x + 4 ||
          std::max(a.z, b.z) < lo.z - 4 || std::min(a.z, b.z) > hi.z + 4) continue;
      result.push_back({a, b, motionTagNum(r, "pearl:width", 6.5f) * .5f, j == 1, j + 1 == r.pts.size(), r.id});
    }
  }
  return result;
}

// Openings at the end of a stub that stops short of its garage. The carriageway itself does not reach these walls, so
// they have to be cut separately. Ends lie on the mapped wall line. in is the way through, from outside.
struct Door { Vec3 a, b, in; float gap; int64_t plot, road; };
inline std::vector<Door> stubs(const MapData& map) {
  std::vector<Door> doors;
  for (const Way& w : map.ways) {
    if (!garage(w)) continue;
    double area = 0;
    const size_t n = w.pts.size();
    for (size_t i = 0; i < n; ++i) {
      Vec3 p = w.pts[i], q = w.pts[(i + 1) % n];
      area += double(p.z) * q.x - double(p.x) * q.z;
    }
    const auto drives = nearby(map, w.pts);
    for (size_t i = 0; i < n; ++i) {
      Vec3 a = w.pts[i], d = w.pts[(i + 1) % n] - a;
      float width = length(d);
      if (width < .01f) continue;
      Vec3 along = d / width, out = cross(along, Vec3{0, 1, 0}) * (area < 0 ? -1.f : 1.f);
      for (const Drive& lane : drives) {
        Meeting m;
        if (!meets(lane, a, along, out, width, m) || m.gap <= kShort) continue;
        Vec3 dir = unit(lane.b - lane.a);
        if (dot(dir, out) > 0) dir = -dir;
        doors.push_back({a + along * std::max(0.f, m.x - m.half), a + along * std::min(width, m.x + m.half),
                         dir, m.gap, w.id, lane.id});
      }
    }
  }
  return doors;
}
}  // namespace pearl::garagedoors
