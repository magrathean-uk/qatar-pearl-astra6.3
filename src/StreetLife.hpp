#pragma once
// StreetLife layer: pedestrians, waterfront life, street furniture, pontoons, moored boats. Portable C++20.
// buildStreetLife / animateStreetLife are declared in World.hpp; this header adds stats and read-only queries for tests
// and integration. State is process-global (one world per process), rebuilt by each buildStreetLife call.
#include "World.hpp"
#include <string>
#include <vector>
namespace pearl::streetlife {

enum class PropKind : int { Hydrant, Guard, Bin, ChainPost, Cone };
struct Prop { PropKind kind; Vec3 p; float yaw = 0; };
struct Boat { Vec3 p; float yaw = 0, len = 0, beam = 0; int type = 0; float phase = 0; int64_t pier = 0; };
struct Body {                       // one evaluated pedestrian
  Vec3 pelvis, sole[2];             // world pelvis and both sole centres (left, right)
  float yaw = 0, ground = 0;        // heading, ground height under the pelvis
  bool walking = false, stance[2] = {false, false};
  int outfit = 0, route = -1;
};
struct Stats {
  size_t meshes = 0, instances = 0, vertices = 0, triangles = 0, bytes = 0;
  size_t boats = 0, pierWays = 0, people = 0, walkers = 0, routes = 0, props = 0, movingBoats = 0;
  float pontoonM = 0;
  std::vector<std::string> notes;
};
// Same as buildStreetLife (including the trailing buildSigns call); returns counts.
Stats buildStats(Scene&, const MapData&);
// The layer alone, on a road footprint that already exists.
Stats buildLayer(Scene&, const MapData&, const RoadFootprint&);
const std::vector<Prop>& props();
const std::vector<Boat>& boats();
std::vector<Body> people(float time);           // every pedestrian at time t (no distance culling)
bool water(float x, float z);                    // open water (not land, or inside an inland water ring)
bool inBuilding(float x, float z);
// Moving boats at time t (position, heading); also emitted by animateStreetLife.
std::vector<Boat> movingBoats(float time);
}  // namespace pearl::streetlife
