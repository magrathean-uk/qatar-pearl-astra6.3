#pragma once
// The mapped approach to Isola Dana is a dead end. Follow its through lane
// past the island access roads, without asking the roaming driver to pick an exit.
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace pearl::causeway {
class Drive {
  struct Segment {
    Vec3 a, tangent;
    float start, len;
  };
  std::vector<Segment> lane;
  float total = 0, cruise = 0;
  float pedal = 0; // one foot: positive throttle, negative brake
  bool stopping = false, held = false;

  struct Projection {
    float along = 0, dist2 = 1e20f;
    Vec3 tangent{};
  };

  Projection project(Vec3 p) const {
    p.y = 0;
    Projection hit;
    for (const auto &s : lane) {
      Vec3 d = p - s.a;
      float u = std::clamp(dot(d, s.tangent), 0.f, s.len);
      Vec3 off = d - s.tangent * u;
      float d2 = dot(off, off);
      if (d2 < hit.dist2)
        hit = {s.start + u, d2, s.tangent};
    }
    return hit;
  }

  Vec3 target(float along) const {
    for (const auto &s : lane)
      if (along <= s.start + s.len)
        return s.a + s.tangent * (along - s.start);
    const auto &end = lane.back();
    return end.a + end.tangent * end.len;
  }

 public:
  bool load(const MapData &map) {
    lane.clear();
    total = 0;
    auto way = [&](int64_t id, const char *kind) -> const Way * {
      for (const auto &w : map.ways)
        if (w.id == id && w.get("pearl") == kind)
          return &w;
      return nullptr;
    };
    const Way *west = way(251205918, "road"), *bridge = way(251205915, "road"),
              *ras = way(151514601, "road"), *circle = way(1643270449, "point");
    for (const Way *w : {west, bridge, ras})
      if (!w || !isDrivable(*w) || isOneway(*w) || w->closed)
        return false;
    if (!circle || circle->pts.size() != 1 || circle->get("highway") != "turning_circle" ||
        !isBridge(*bridge) || length(west->pts.front() - bridge->pts.back()) > .01f ||
        length(bridge->pts.front() - ras->pts.back()) > .01f ||
        length(ras->pts.front() - circle->pts.front()) > .01f)
      return false;

    // All three ways run against us. Start on the final west approach
    // segment and join offset lines at their bisectors to keep one lane.
    std::vector<Vec3> road{west->pts[1], west->pts.front()};
    for (const Way *w : {bridge, ras})
      road.insert(road.end(), w->pts.rbegin() + 1, w->pts.rend());
    for (auto &p : road)
      p.y = 0;
    const float offset = laneOffset(*ras, 0);
    cruise = std::min({7.5f, speedLimit(*west), speedLimit(*bridge), speedLimit(*ras)});
    Vec3 last{};
    for (size_t i = 0; i < road.size(); ++i) {
      Vec3 in = unit(i ? road[i] - road[i - 1] : road[1] - road[0]);
      Vec3 out = i + 1 < road.size() ? unit(road[i + 1] - road[i]) : in;
      // Reject duplicate nodes and sharp kinks such as the old boundary
      // detour at 151523695. All surveyed bends here are under five degrees.
      float cosine = dot(in, out);
      if (!(cosine > .9f)) {
        lane.clear();
        return false;
      }
      Vec3 t = in + out;
      Vec3 here = road[i] + Vec3{-t.z, 0, t.x} * (offset / (1 + cosine));
      if (i) {
        float len = length(here - last);
        lane.push_back({last, unit(here - last), total, len});
        total += len;
      }
      last = here;
    }
    return true;
  }

  bool ready() const { return !lane.empty(); }
  bool holding() const { return held; }
  // The only placement. From here on the driver can only read Motion.
  bool start(Motion &motion) {
    if (!ready())
      return false;
    pedal = 0;
    stopping = held = false;
    const auto &s = lane.front();
    motion.reset(s.a, std::atan2(s.tangent.x, -s.tangent.z));
    return true;
  }

  Controls step(const Motion &motion, float dt) {
    if (!ready() || held)
      return {.brake = .3f};
    const Pose p = motion.player();
    const float speed = std::max(0.f, p.speed);
    const float here = project(p.p).along;
    // Leave the nose just inside the end of the asphalt.
    const float remaining = total - here - 3.6f;
    if (remaining < .65f && speed < .02f) {
      held = true;
      return {.brake = .3f};
    }

    Vec3 to = target(here + 5.f + .5f * speed) - p.p;
    float angle = std::atan2(dot(to, right(p.yaw)), dot(to, forward(p.yaw)));
    Controls c;
    c.turn = std::clamp(2.2f * angle, -1.f, 1.f);
    // Leave room for traffic to clear the cul-de-sac. Ease down from
    // 27 to 18 km/h over the final island approach.
    float wanted = std::min(cruise, 5.f + .012f * std::max(0.f, remaining - 80.f));
    // Give leaders space to use the turning area before we enter the
    // final straight. Open the gap progressively over the last bend.
    float space = 3.f + 1.6f * speed + 55.f * std::clamp((340.f - remaining) / 210.f, 0.f, 1.f);
    bool urgent = false;
    for (const auto &car : motion.traffic()) {
      Vec3 d = car.pose.p - p.p;
      if (dot(d, d) > 100.f * 100.f) continue;
      auto lead = project(car.pose.p);
      float gap = lead.along - here;
      if (gap <= 0) continue;
      CarDims dims = carDims(car.style);
      float cosA = dot(forward(car.pose.yaw), lead.tangent);
      float sinA = std::abs(dot(right(car.pose.yaw), lead.tangent));
      float corridor = 1.25f + .5f * (std::abs(cosA) * dims.width + sinA * dims.length);
      if (lead.dist2 > corridor * corridor) continue;
      gap -= 2.475f + .5f * (std::abs(cosA) * dims.length + sinA * dims.width);
      float pace = std::max(0.f, car.pose.speed * cosA);
      // Keep stopping distance for crossing traffic. Only pace vehicles
      // travelling along our lane, not a car turning across it.
      float room = std::max(0.f, gap - 2.5f);
      wanted = std::min(wanted, std::sqrt(pace * pace + 3.f * room));
      if (cosA > .7f)
        wanted = std::min(wanted, std::max(0.f, pace + .3f * (gap - space)));
      if (speed * speed - pace * pace > 5.f * room)
        urgent = true;
    }
    float error = wanted - speed;
    float request = std::clamp(.115f + .34f * error, 0.f, .3f);
    if (error < -.34f)
      request = std::max(.19f * (error + .34f), urgent ? -.65f : -.15f);
    if (wanted < .1f)
      request = std::min(request, -.065f);
    // Recompute braking from actual speed and range. Ease off at walking
    // pace but stay above the torque converter's creep threshold.
    if (remaining < speed * speed / (2 * 1.35f) + .5f)
      stopping = true;
    if (stopping) {
      float need = .5f * speed * speed / std::max(remaining, .25f);
      request = std::min(request, -std::clamp(.10f * (need - .5f), .06f, .30f));
    }
    pedal += std::clamp(request - pedal, (urgent ? -3.f : -.8f) * dt, .48f * dt);
    c.throttle = std::max(pedal, 0.f);
    c.brake = std::max(-pedal, 0.f);
    return c;
  }
};
} // namespace pearl::causeway
