#pragma once
// From Street 110 through the Via Marsa Arabia arch to the St Regis court.
// The survey fixes a lane to aim for. Only the LC300's controls move the car.
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace pearl::arrival {
// The wider line around the eagle puts the canopy about ten degrees
// left of the bonnet in Q5296. A driver who looks around owns the view
// for the rest of the drive. Ease out on takeover, even if stationary.
struct Glance {
  bool enabled = false;
  float yaw = 0, pitch = 0;

  void step(Vec3 p, bool handsFree, float dt) {
    if (!handsFree) enabled = false;
    if (!enabled && !yaw && !pitch) return;
    float x = p.x + 620.f, z = p.z - 65.f;
    float d2 = x * x + z * z;
    float target = enabled && d2 < 19 * 19 ? -.16f * std::exp(-d2 / 72.f) : 0.f;
    yaw += (target - yaw) * (1 - std::exp(-3.f * dt));
    if (std::abs(yaw) < .00001f) yaw = 0;
    // As the climb levels out, lift the sightline towards the crown.
    // The peak is just before the driver draws alongside the plinth.
    float u = p.x + 620.5f, v = p.z - 63.2f;
    float r2 = u * u + v * v;
    // Fade to exactly level before reaching the final bay.
    float near = std::clamp((19 * 19 - r2) / (19 * 19 - 15 * 15), 0.f, 1.f);
    float lift = enabled && near > 0 ? .12f * std::exp(-r2 / 90.f) * near * near * (3 - 2 * near) : 0.f;
    pitch += (lift - pitch) * (1.f - std::exp(-3.4f * dt));
    if (std::abs(pitch) < .00001f) pitch = 0;
  }
};

class Drive {
  struct Node {
    Vec3 p;
    float pace, s;
  };
  std::vector<Node> road;
  float stop = 0, pedal = 0;
  bool held = false;

  void add(Vec3 p, float pace) {
    p.y = 0;
    float s = road.empty() ? 0 : road.back().s + length(p - road.back().p);
    road.push_back({p, pace, s});
  }

  struct Position {
    float s = 0;
    Vec3 direction{}, offset{};
  };
  Position nearest(Vec3 p) const {
    p.y = 0;
    Position hit;
    float best = 1e9f;
    for (size_t i = 1; i < road.size(); ++i) {
      auto &a = road[i - 1], &b = road[i];
      Vec3 d = p - a.p, axis = b.p - a.p;
      float t = std::clamp(dot(d, axis) / dot(axis, axis), 0.f, 1.f);
      Vec3 off = d - axis * t;
      if (dot(off, off) < best) {
        best = dot(off, off);
        hit.s = a.s + t * (b.s - a.s);
        hit.direction = axis;
        hit.offset = off;
      }
    }
    hit.direction = unit(hit.direction);
    return hit;
  }
  Node at(float s) const {
    for (size_t i = 1; i < road.size(); ++i) {
      auto &a = road[i - 1], &b = road[i];
      if (s <= b.s) {
        float t = (s - a.s) / (b.s - a.s);
        return {a.p + (b.p - a.p) * t, a.pace + (b.pace - a.pace) * t, s};
      }
    }
    return road.back();
  }

  // Project each vehicle's full footprint onto our lane, including drivers
  // coming off the rings or turning across the approach. A crossing car
  // must clear the lane before we can use its space.
  void traffic(const Motion &motion, float here, float &wanted, float &brakeLimit) const {
    constexpr float halfLength = 2.475f;
    Pose p = motion.player();
    float speed = std::max(p.speed, 0.f);
    for (const auto &car : motion.traffic()) {
      Vec3 d = car.pose.p - p.p;
      if (dot(d, d) > 40 * 40) continue;
      Vec3 front = forward(car.pose.yaw), side = right(car.pose.yaw);
      CarDims size = carDims(car.style);
      for (float t : {0.f, .4f, .8f, 1.2f, 1.6f}) {
        Vec3 q = car.pose.p + front * (t * car.pose.speed);
        auto lead = nearest(q);
        if (lead.s <= here) continue;
        float c = dot(front, lead.direction), a = std::abs(c);
        float b = std::abs(dot(side, lead.direction));
        // Oncoming cars follow the other half of the S bend. Extrapolating
        // their current tangent too far puts them across our path spuriously.
        if (c < -.65f && t > .4f) continue;
        float width = .5f * (a * size.width + b * size.length);
        float extent = .5f * (a * size.length + b * size.width);
        if (length(lead.offset) > 1.24f + width) continue;
        float gap = lead.s - here - halfLength - extent;
        if (t > 0 && gap > 4 + (t + .8f) * speed) continue;
        // Leave half a Cruiser length for the corner of a crossing car to
        // swing past our nose. Only reserve it for a near, inward crossing,
        // not a parallel oncoming car or one already clearing the lane.
        if (t <= .4f && c <= .7f && b > .25f && dot(front, lead.offset) < 0)
          gap -= halfLength;
        float pace = c > .7f ? std::max(0.f, car.pose.speed * c) : 0;
        float room = std::max(0.f, gap - 2.f);
        wanted = std::min(wanted, std::sqrt(pace * pace + 3.f * room));
        if (c > .7f)
          wanted = std::min(wanted, std::max(0.f, pace + .38f * (gap - 2.6f - 1.5f * speed)));
        // Reserve harder braking for a close conflict, proportionate to
        // closing speed and available distance. Gravity helps on the climb.
        float need = .5f * (speed * speed - pace * pace) / std::max(.5f, gap - .9f);
        if (t <= .4f)
          brakeLimit = std::max(brakeLimit, std::min(.7f, .11f * need - p.pitch - .03f));
        break;
      }
    }
  }

 public:
  bool load(const MapData &map) {
    road.clear();
    held = false;
    if (!regis::matches(map)) return false;
    auto find = [&](int64_t id, const char *kind = "road") -> const Way * {
      const Way *found = nullptr;
      for (const auto &w : map.ways)
        if (w.id == id && w.get("pearl") == kind) {
          if (found) return nullptr;
          found = &w;
        }
      return found;
    };
    const Way *street = find(135192352), *plaza = find(135192319),
              *passage = find(211254571), *link = find(150117967),
              *span = find(marsa_span::inbound), *back = find(marsa_span::outbound),
              *entry = find(regis::entry), *lower = find(regis::circle),
              *fork = find(regis::fork), *ramp = find(regis::drive), *court = find(regis::court),
              *egress = find(regis::east),
              *gate = find(489870262, "building"), *hotel = find(876258916, "building");
    for (auto w : {street, passage, link, span, back, entry})
      if (!w || !isDrivable(*w) || w->closed || !isOneway(*w)) return false;
    for (auto w : {fork, ramp, egress})
      if (!w || !isDrivable(*w) || w->closed || isOneway(*w)) return false;
    for (auto w : {plaza, lower, court})
      if (!w || !isDrivable(*w) || !w->closed || !isRoundabout(*w) || !isOneway(*w)) return false;
    auto near = [](Vec3 a, Vec3 b) { return length(a - b) < .2f; };
    auto meets = [&](const Way *w, Vec3 q) {
      return std::any_of(w->pts.begin(), w->pts.end(), [&](Vec3 p) { return near(p, q); });
    };
    if (!gate || !gate->closed || gate->pts.size() != 8 || !meets(gate, {-964.47f, 0, -34.33f}) ||
        !meets(gate, {-929.82f, 0, -44.41f}) || !hotel || !hotel->closed ||
        hotel->pts.size() != 33 || !near(hotel->pts[29], {-641.13f, 0, 31.74f}) ||
        !near(hotel->pts[21], {-546.92f, 0, 47.31f}) ||
        street->pts.size() != 10 || !near(street->pts[2], {-1134.60f, 0, -93.10f}) ||
        !meets(plaza, street->pts[7]) || !meets(plaza, street->pts[8]) ||
        !near(street->pts.back(), passage->pts.front()) || !near(passage->pts.back(), link->pts.front()) ||
        !near(link->pts.back(), span->pts.front()) || !isBridge(*span) || !isBridge(*back) ||
        !near(span->pts.front(), {-930.32f, 0, -26.33f}) || !near(span->pts.back(), {-751.32f, 0, 32.69f}) ||
        !near(back->pts.front(), {-748.88f, 0, 27.13f}) || !near(back->pts.back(), {-927.86f, 0, -32.65f}) ||
        !near(span->pts.back(), entry->pts.front()) || !meets(lower, entry->pts.back()) ||
        !meets(lower, fork->pts.front()) || !meets(fork, ramp->pts.front()) ||
        !near(ramp->pts.back(), regis::courtNode(0)) || !near(court->pts.front(), ramp->pts.back()) ||
        !near(egress->pts.back(), regis::courtNode(11)) || !meets(court, egress->pts.back()))
      return false;
    // No duplicate points, turnbacks or detours on the straight one-way
    // approach. Its final clear run before the plaza allows room to brake.
    for (auto w : {street, passage, link})
      for (size_t i = 1; i < w->pts.size(); ++i) {
        Vec3 d = w->pts[i] - w->pts[i - 1];
        if (!(length(d) > .5f && dot(unit(d), marsa_span::axis) > .98f)) return false;
      }
    if (length(street->pts[7] - street->pts[6]) < 26) return false;

    // Q4962 projected onto the single eastbound lane. Both plaza nodes
    // belong to the through carriageway. Stay on it instead of circling.
    const auto &s = street->pts;
    add(s[2] + unit(s[3] - s[2]) * .4f, 7.8f);
    for (int i = 3; i <= 6; ++i) add(s[i], 7.8f);
    // Ease 40 cm towards the median as we pass the walking gardener.
    // Return to the mapped line before the ladder on the opposite side.
    const Vec3 clear = Vec3{.315f, 0, -.949f} * .403f;
    add(s[7] - unit(s[7] - s[6]) * 28 + clear, 7.8f);
    add(s[7] - unit(s[7] - s[6]) * 13 + clear, 7.8f);
    add(s[7], 4.9f);
    add(s[8], 4.8f);
    add(s[9], 4.1f);
    for (size_t i = 1; i < passage->pts.size(); ++i) add(passage->pts[i], 4.f);
    add(span->pts.front(), 4.2f);
    add(marsa_span::point(25, 3.05f), 7.8f);
    add(marsa_span::point(151, 3.05f), 7.8f);
    add(marsa_span::point(181, 3.05f), 4.4f);

    // Plan distances only, never a playback clock or an elevation. Q5196
    // to Q5296 with space for the opposing lane at Q5254..Q5264.
    add(span->pts.back(), 4.2f);
    add({-744.1f, 0, 37.85f}, 4.1f);
    add({-737.5f, 0, 43.15f}, 4.1f);
    add({-730.3f, 0, 48.2f}, 4.3f);
    add({-722.3f, 0, 53.1f}, 4.5f);
    add({-710.1f, 0, 61.1f}, 4.6f);
    add({-703.4f, 0, 64.7f}, 4.6f);
    add({-696.2f, 0, 67.5f}, 4.7f);
    add({-688.6f, 0, 68.9f}, 4.7f);
    add({-680.8f, 0, 68.7f}, 4.7f);
    add({-673.f, 0, 66.7f}, 4.7f);
    add({-665.f, 0, 63.55f}, 4.6f);
    add({-657.8f, 0, 58.9f}, 4.3f);
    add({-651.5f, 0, 54.35f}, 3.9f);
    add({-648.3f, 0, 52.25f}, 3.7f);
    add({-645.f, 0, 50.9f}, 3.6f);
    add({-641.f, 0, 50.9f}, 3.6f);
    add({-637.1f, 0, 52.6f}, 3.6f);
    add({-627.8f, 0, 57.9f}, 3.5f);
    add({-624.f, 0, 60.3f}, 3.4f);
    add({-621.f, 0, 63.15f}, 3.3f);
    add({-619.35f, 0, 66.6f}, 3.2f);
    // Round the eagle, pass the canopy, then tuck in beside the island
    // to let traffic reach the exit on our right. Q5340 is in its mouth.
    // Continue the sight line beyond the stop for steering while braking.
    for (int angle = 168; angle >= -48; angle -= 12) {
      float u = std::clamp((96 - angle) / 120.f, 0.f, 1.f);
      float r = std::max(11.6f, 13.1f - .025f * (angle - 96));
      if (angle < 96) r = 13.1f - 4.45f * u * u * (3 - 2 * u);
      add(regis::upper + regis::radial(float(angle)) * r, 3.2f);
      if (angle == -24) stop = road.back().s;
    }
    return true;
  }

  bool ready() const { return !road.empty(); }
  bool holding() const { return held; }
  bool start(Motion &motion) {
    if (!ready()) return false;
    held = false;
    pedal = 0;
    auto d = road[1].p - road.front().p;
    motion.reset(road.front().p, std::atan2(d.x, -d.z));
    return true;
  }

  Controls step(const Motion &motion, float dt) {
    if (!ready()) return {.brake = .3f};
    Pose p = motion.player();
    const float speed = std::max(0.f, p.speed);
    const float here = nearest(p.p).s, remaining = stop - here;
    if (held || (remaining < .45f && speed < .02f)) {
      held = true;
      pedal = std::clamp(pedal - .4f * dt, -.25f, -.065f);
      return {.brake = -pedal};
    }

    // Pure pursuit at the rear axle. Match Motion's wheelbase and speed-
    // dependent steering lock. The front wheels unwind as the car settles.
    Vec3 to = at(here + 3.f + .55f * speed).p - (p.p - forward(p.yaw) * 1.45f);
    to.y = 0;
    float steer = std::atan2(5.7f * dot(to, right(p.yaw)), dot(to, to));
    Controls c;
    c.turn = std::clamp(steer * 2 * (1 + speed * speed / 49), -1.f, 1.f);

    float wanted = at(here + 1.6f).pace;
    float brakeLimit = .12f;
    traffic(motion, here, wanted, brakeLimit);
    wanted = std::min(wanted, std::sqrt(2.f * std::max(0.f, remaining)));
    float error = wanted - speed;
    float request = std::min(.36f, .108f + 1.45f * p.pitch + .30f * error);
    if (request < 0) request = std::max(.6f * request, -brakeLimit);
    if (wanted < .1f) request = std::min(request, -.08f);
    if (remaining < .5f * speed * speed + .4f)
      request = std::min(request, -.065f);
    // Balance the converter against gravity at a walking-speed uphill
    // yield. The simulated brakes alone allow rollback on steep grades.
    if (p.pitch > .04f && p.speed < .8f)
      request = std::max(request, .06f + 1.1f * p.pitch - .36f * p.speed);
    pedal += std::clamp(request - pedal, (brakeLimit > .17f ? -3.f : -.95f) * dt, .58f * dt);
    c.throttle = std::max(0.f, pedal);
    c.brake = std::max(0.f, -pedal);
    return c;
  }
};
} // namespace pearl::arrival
