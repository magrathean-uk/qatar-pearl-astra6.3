#pragma once
// Player driving (Land Cruiser 300) and autonomous OSM traffic. Portable C++20, no platform deps.
// Planar x,z metres, y up. yaw 0 = north (-z), positive to the right. Pose.p is the ground point under the
// centre of the car footprint. Pose.pitch positive = nose up; Pose.roll positive = right side down.
// Pose.steer = front road-wheel angle (positive right), Pose.spin = wheel roll angle (rad, wraps at 2 pi),
// Pose.speed = signed forward speed in m/s (negative when reversing).
#include "Pearl.hpp"
#include "MotionRoad.hpp"
#include <memory>
#include <string>
#include <vector>
namespace pearl {

struct CarDims { float length, width; };
// Footprint of a traffic/parked style (style = TrafficCar::style). Player Land Cruiser is 4.95 x 1.98.
CarDims carDims(uint32_t style);
constexpr uint32_t kCarStyles = 8;

class Motion {
 public:
  struct Telemetry {
    float rpm = 0, speedKph = 0, longG = 0, latG = 0, throttle = 0, brake = 0;
    int gear = 1;          // 1..10, -1 reverse
    bool onRoad = true;
    bool collided = false; // true for the step in which a hit happened
    float impact = 0;      // m/s closing speed of the last hit
    int hits = 0;          // total hits since reset
    float odometer = 0;    // metres since reset
  };

  Motion();
  ~Motion();
  Motion(Motion&&) noexcept;
  Motion& operator=(Motion&&) noexcept;

  void init(const MapData&);                       // builds road graph, lanes, colliders, parked cars. Call once.
  void reset(Vec3 position, float yaw);            // places the player, clears and repopulates traffic
  void step(float dt, const Controls&);            // dt clamped to 0.1 s, substepped internally
  Pose player() const;
  const std::vector<TrafficCar>& traffic() const;  // moving cars near the player, order is stable while they live
  Pose spawnNear(Vec3 approximate, float bearing) const; // lane centre, heading with the road, on the right lane
  bool onRoad(Vec3) const;
  Controls autopilot() const;                      // call once per frame; keeps small route memory

  // Extras for integration (all optional).
  const std::vector<TrafficCar>& parked() const;   // deterministic parked cars (static, also collide with the player)
  float groundHeight(Vec3 p, float hintY = 0) const; // road deck height near p (bridges, tunnels); else 0
  const Telemetry& telemetry() const;
  void setTrafficDensity(float d);                 // 0..2, default 1
  void setSeed(uint32_t seed);                     // before init/reset
  size_t roadSegmentCount() const;
  const std::vector<uint32_t>& trafficIds() const; // stable id per traffic() entry (for smoothing/interpolation)
  std::string debugState() const;                  // stationary traffic cars and why (diagnostics only)

 private:
  struct Impl;
  std::unique_ptr<Impl> m;
};
}
