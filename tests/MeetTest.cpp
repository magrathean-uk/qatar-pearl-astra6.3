// Real, unmodified Qanat start. At 291.367 s a Cruiser turning west into 618352038
// hit a car stopped at its line on the opposite lane. The lane follower saw no leader.
#include "Map.hpp"
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

namespace {
using namespace pearl;

// A separating-axis gap is a lower bound on clearance. Use the complete public footprints,
// so crawling into the other car below the impact threshold cannot pass this check.
float clearance(const Pose& p, const TrafficCar& q, CarDims car = {4.95f, 1.98f}) {
  CarDims dims = carDims(q.style);
  Vec3 f = forward(p.yaw), r = right(p.yaw), g = forward(q.pose.yaw), s = right(q.pose.yaw);
  float gap = -100;
  for (Vec3 a : {f, r, g, s}) {
    float player = 0.5f * (car.length * std::abs(dot(f, a)) + car.width * std::abs(dot(r, a)));
    float other = 0.5f * (dims.length * std::abs(dot(g, a)) + dims.width * std::abs(dot(s, a)));
    gap = std::max(gap, std::abs(dot(q.pose.p - p.p, a)) - player - other);
  }
  return gap;
}
struct Drive {
  int key, seconds;
  float minX, maxX, minZ, maxZ, pastX, metres;
  bool opposing = true;
};

bool check(Motion& m, const Drive& drive) {
  std::ifstream starts("assets/spawns.txt");
  Vec3 start{};
  float yaw = 0;
  int row = 0, wanted = drive.key ? drive.key : 10;
  for (std::string line; std::getline(starts, line);) {
    if ((std::istringstream(line) >> start.x >> start.z >> yaw) && ++row == wanted) break;
  }
  if (row != wanted) return false;
  m.reset(start, yaw * (3.14159265358979323846f / 180.f));
  int held = 0, longest = 0;
  bool past = false, met = false;
  float gap = 100, pairGap = 100;
  for (int i = 1; i <= drive.seconds * 120; ++i) {
    m.step(1.f / 120, m.autopilot());
    Pose p = m.player();
    held = std::abs(p.speed) < 0.3f ? held + 1 : 0;
    longest = std::max(longest, held);
    if (p.p.z > drive.minZ && p.p.z < drive.maxZ && p.p.x > drive.minX && p.p.x < drive.maxX) {
      if (p.p.x < drive.pastX) past = true;
      for (const auto& q : m.traffic()) {
        if (std::abs(q.pose.p.y - p.p.y) > 1.3f || length(q.pose.p - p.p) > 10) continue;
        if (dot(forward(p.yaw), forward(q.pose.yaw)) < -0.5f) met = true;
        gap = std::min(gap, clearance(p, q));
        // A driver clearing a neighbouring merge must keep its rear corner clear too.
        for (const auto& b : m.traffic()) {
          if (b.id <= q.id || std::abs(q.pose.p.y - b.pose.p.y) > 1.3f || length(q.pose.p - b.pose.p) > 7) continue;
          pairGap = std::min(pairGap, clearance(q.pose, b, carDims(q.style)));
        }
      }
    }
  }
  const auto& t = m.telemetry();
  bool encounter = drive.opposing ? met : pairGap < 100;
  std::printf("Key %d %d s, %.1f m, longest stop %.2f s, %d hits, encounter %d, passed %d, minimum player gap %.3f m\n",
              drive.key, drive.seconds, t.odometer, longest / 120.f, t.hits, encounter, past, gap);
  if (!encounter || !past || gap < 0.01f || pairGap < 0 || t.hits || longest > 15 * 120 || t.odometer < drive.metres) {
    std::fputs(m.debugState().c_str(), stdout);
    return false;
  }
  return true;
}
} // namespace

int main() {
  pearl::Motion m;
  m.init(pearl::loadMap("assets/pearl.map"));
  bool bend = check(m, {1, 300, -1605, -1555, -265, -240, -1585, 2040});
  // From Corso Venezia the skew merge caught the corner of a stationary car at
  // (-446,-562). A false leader stopped the player at 969.9 m for over 17 minutes.
  bool merge = check(m, {6, 180, -465, -439, -575, -542, -455, 1000});
  // Al Safliya. A car in the next lane stopped the car ahead of the player
  // on connector 20432 even though the two vehicles' paths were clear.
  bool ring = check(m, {0, 240, -1185, -1150, -130, -105, -1175, 1290, false});
  return bend && merge && ring ? 0 : 1;
}
