#pragma once
// Player driving (Land Cruiser 300) and autonomous OSM traffic. Portable C++23, no platform deps.
// Planar x,z metres, y up. yaw 0 = north (-z), positive to the right. Pose.p is the ground point under the
// centre of the car footprint. Pose.pitch positive = nose up; Pose.roll positive = right side down.
// Pose.steer = front road-wheel angle (positive right), Pose.spin = wheel roll angle (rad, wraps at 2 pi),
// Pose.speed = signed forward speed in m/s (negative when reversing).
#include "Pearl.hpp"
#include "MotionRoad.hpp"
#include <functional>
#include <memory>
#include <string>
#include <vector>
namespace pearl {

struct CarDims { float length, width; };
// Footprint of a traffic/parked style (style = TrafficCar::style). Player Land Cruiser is 4.95 x 1.98.
CarDims carDims(uint32_t style);
constexpr uint32_t kCarStyles = 8;

// Round roadside fixtures the player's Land Cruiser hits: tree and palm trunks, lamp and sign posts, gantry legs, benches,
// shelters, booths. p is the base on its own ground or deck (y includes the grade). Traffic ignores them. docs/Fixtures.md;
// src/WorldObstacles.hpp builds the set from the Landscape and Signs layers and Scene::rounds.
enum class FixtureKind : uint8_t { Trunk, Palm, Lamp, Bench, Post, Pole, Gantry, Shelter, Booth, Gate };
struct Fixture { Vec3 p{}; float radius = 0.2f, height = 2.5f; FixtureKind kind = FixtureKind::Post; };
struct FixtureStats {
  size_t offered = 0, kept = 0, inLane = 0, invalid = 0;     // last setFixtures; inLane = phantoms dropped from a lane corridor
  uint64_t passes = 0, pairTests = 0, contacts = 0, hits = 0;  // since reset: collide passes, circle tests, resolved contacts, hits
  uint32_t maxPairs = 0;                                       // most fixtures tested in one collide pass since reset
};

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
  void step(float dt, const Controls&);            // dt clamped to 0.1 s; only the player's vehicle is substepped, traffic takes the whole step (the app steps at 1/120 s)
  float medinaSignalTime() const;                  // phase seconds [0,50), zero on reset
  Pose player() const;
  const std::vector<TrafficCar>& traffic() const;  // moving cars near the player; the last car takes a removed car's place, so pair cars by trafficIds()
  Pose spawnNear(Vec3 approximate, float bearing) const; // lane centre, heading with the road, on the right lane
  bool onRoad(Vec3) const;
  Controls autopilot() const;                      // call once per frame; keeps small route memory
  // Read-only trace of the most recent steering decision. A connector
  // records its incoming and outgoing lanes even when roads overlap.
  struct PilotPath {
    struct Lane { int way = -1, edge = -1, lane = -1; bool reverse = false; };
    Lane from, to;                                 // way is an index into the original MapData
    int path = -1;
    float along = 0, length = 0, distance = 0, height = 0;
    bool connector = false, terminal = false;
  };
  PilotPath pilotPath() const;

  // Extras for integration (all optional).
  const std::vector<TrafficCar>& parked() const;   // deterministic parked cars (static, also collide with the player)
  float groundHeight(Vec3 p, float hintY = 0) const; // road deck height near p (bridges, tunnels); else 0
  const Telemetry& telemetry() const;
  void setTrafficDensity(float d);                 // 0..2, default 1
  void setSeed(uint32_t seed);                     // before init/reset
  size_t roadSegmentCount() const;
  const std::vector<uint32_t>& trafficIds() const; // stable id per traffic() entry (for smoothing/interpolation)
  std::string debugState() const;                  // stationary traffic cars and why (diagnostics only)
  // Roadside fixtures, optional: call after init (replaces any earlier set). A fixture reaching into a lane or junction
  // connector corridor at its own deck height is a phantom blocker and is dropped unless keepInLane. Returns the kept count.
  size_t setFixtures(const std::vector<Fixture>&, bool keepInLane = false);
  // Replace the player's bridge and retaining wall contacts after init.
  // Faces follow the mesh at their own elevation. Returns the number accepted.
  size_t setRoadBarriers(const std::vector<RoadBarrier>&);
  // Optional, after init: tells whether a point lies on the drawn carriageway (RoadFootprint::onCarriageway). Rounded
  // junction corners and opening lanes then count as road, for grip, kerb and sound. Mapped lanes count either way.
  void setRoadSurface(std::function<bool(Vec3)>);
  const std::vector<Fixture>& fixtures() const;    // the kept set
  const FixtureStats& fixtureStats() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> m;
};
}
