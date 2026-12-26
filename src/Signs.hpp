#pragma once
// Road signs and roadside fittings (Signs worker). Portable C++26; depends on Pearl.hpp, World.hpp, MotionRoad.hpp, Geo.hpp,
// Roads.hpp (RoadFootprint) and the generated SignsAtlas.hpp. See docs/Signs.md.
//   buildSigns(Scene&, const MapData&)      World.hpp; appends shared template meshes and one Instance per placement.
//   planSigns(map)                          the placement list buildSigns uses; deterministic, no Scene needed (tests, Motion).
//   makeTemplate(key)                       the mesh for one placement key (empty when unknown).
//   obstacles(plan)                         round collision footprints for Motion; optional, signs never block a carriageway.
// Template frame: origin on the ground, +y up, the sign face looks along local +z, so an Instance with yaw = the heading of
// the traffic it faces stands facing that traffic. Textured faces use Material Sign with u in [2,3], v in [0,1]
// (CONTRACT.md); every other Sign primitive keeps u = v = 0.5.
#include "World.hpp"
#include <string>
#include <vector>
namespace pearl::signs {

struct Placement {
  std::string key;      // template: ped_post, ped_plain, round_post, yield, speed_NN, blade_xxx, arrow_left, arrow_right, gantry_SPAN,
                        // shelter, signal_off, signal_r, signal_g, gate_closed_W, gate_open_W, booth_L, booth_R, flagpole, pennant, camera
  Vec3 p{};             // base on the ground (y includes the surveyed deck grade)
  float yaw = 0;        // heading of the traffic the front faces (radians, contract yaw)
  int64_t way = 0;      // road way the placement hangs off (0 = none)
  int64_t node = 0;     // mapped node it represents (0 = none)
  std::string why;      // short reason, for tests and docs
};
struct Obstacle { Vec3 p{}; float radius = 0.2f; float height = 2.5f; std::string key; };

struct Stats {
  size_t placements = 0, templates = 0, instances = 0, vertices = 0, triangles = 0, bytes = 0, atlasTriangles = 0;
  std::vector<std::pair<std::string, size_t>> byKey;
};

// The ten reference starts (same values as assets/spawns.txt; tests compare). The plan guarantees signage ahead of each.
struct SpawnPose { float x, z, yawDeg; };
extern const SpawnPose kSpawns[10];

std::vector<Placement> planSigns(const MapData&, const RoadFootprint* roads = nullptr);  // without roads it makes its own
Mesh makeTemplate(const std::string& key);
std::vector<Obstacle> obstacles(const std::vector<Placement>&);
Stats buildSignsStats(Scene&, const MapData&);
Stats buildSignsStats(Scene&, const std::vector<Placement>& plan);

// Atlas helpers (UV rect of a named panel, inset by the bleed margin). Returns false if the panel is missing.
bool panelUV(const std::string& name, float& u0, float& v0, float& u1, float& v1, float insetPx = 4.f);
}
