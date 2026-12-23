#pragma once
// Four adults talking on the park lawn east of the eastern circle, above the green cycle lane (docs/ParkChat.md).
// Drive 23 Q_9064 to Q_9074, triangulated from five moving cameras (setChat32). Header-only, portable C++23.
// StreetLife registers them as standing people before its walkable sweep; nothing here builds geometry.
#include "Map.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
namespace pearl::parkchat {
constexpr int64_t kPark = 1033522181, kRoad = 151530016;   // leisure=park lawn and the outgoing Pearl Boulevard leg
constexpr float kGround = -0.055f;                      // TerrainField grass height under the group
struct Member { Vec3 p; float yaw = 0; int outfit = 0; int talk = 0; float scale = 1; Vec3 seen; };
inline float lineDist(const std::vector<Vec3>& line, float x, float z) {
  float d = 1e9f;
  for (size_t i = 1; i < line.size(); i++) {
    Vec3 a = line[i - 1], b = line[i]; float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
    float t = l2 > 0 ? std::clamp(((x - a.x) * dx + (z - a.z) * dz) / l2, 0.f, 1.f) : 0.f;
    d = std::min(d, std::hypot(x - a.x - dx * t, z - a.z - dz * t));
  }
  return d;
}
// Members in StreetLife outfits: 0 white thobe, 4 navy polo for the dark suit, 1 cream thobe, 3 white shirt with
// dark trousers. seen is the triangulated point; p moves only the pale shirt, 0.33 m back, for shoulder room.
// Two speak (light gestures), two listen. Empty unless the park ring and the boulevard leg match the survey.
inline std::vector<Member> members(const MapData& map) {
  const Way *park = nullptr, *road = nullptr;
  for (const Way& w : map.ways) { if (w.id == kPark) park = &w; if (w.id == kRoad) road = &w; }
  if (!park || !road || !park->closed || park->pts.size() != 22 || park->get("leisure") != "park" ||
      road->pts.size() != 14 || road->get("highway") != "secondary" || road->get("pearl") != "road" ||
      std::hypot(park->pts[0].x - 869.43f, park->pts[0].z + 95.99f) > .01f ||
      std::hypot(road->pts[8].x - 963.72f, road->pts[8].z + 147.72f) > .01f) return {};
  std::vector<Member> m = {
    {{942.52f, 0, -140.96f}, 0, 0, 1, 1.03f, {942.52f, 0, -140.96f}},   // white thobe, speaking
    {{941.66f, 0, -140.71f}, 0, 4, 0, .98f, {941.66f, 0, -140.71f}},    // dark suit, listening
    {{942.21f, 0, -139.74f}, 0, 1, 1, 1.01f, {942.21f, 0, -139.74f}},   // second thobe behind, replying
    {{941.08f, 0, -139.98f}, 0, 3, 0, .96f, {941.32f, 0, -140.21f}},    // pale shirt and dark trousers, listening
  };
  const float turn[] = {.18f, -.12f, .26f, -.2f};                       // nobody squarely faces the middle
  Vec3 c{}; for (auto& q : m) c += q.p * .25f;
  for (size_t i = 0; i < m.size(); i++) {
    Vec3 d = c - m[i].p; m[i].yaw = std::atan2(d.x, -d.z) + turn[i];
    m[i].p.y = m[i].seen.y = kGround;
    if (!pointInRing(park->pts, m[i].p.x, m[i].p.z) || lineDist(road->pts, m[i].p.x, m[i].p.z) < 14.f) return {};
  }
  return m;
}
}  // namespace pearl::parkchat
