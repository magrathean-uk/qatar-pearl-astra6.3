#pragma once
// Terrain layer (docs/Terrain.md): base land, sea, canal cuts, shore walls, rock armour, beaches, breakwaters, landuse
// ground, explicit footpaths, path-only footbridges and canal railings. Portable C++26.
// buildTerrain(Scene&, const MapData&) is declared in World.hpp. This header adds a stats variant, a ground probe for
// tests and the coast bake (tools/coast), and the instanced templates for tests. No layer of the app reads the probe.
#include "World.hpp"
#include <memory>
#include <string>
#include <vector>
namespace pearl {

struct TerrainStats {
  size_t meshes = 0, instances = 0, vertices = 0, triangles = 0, bytes = 0;
  size_t waterMeshes = 0, waterBytes = 0, groundChunks = 0, farChunks = 0;
  size_t coastEdges = 0, quayEdges = 0, armourEdges = 0, beachEdges = 0, breakwaters = 0;
  size_t canalCuts = 0, inlandWater = 0, pools = 0, trenchCuts = 0;
  size_t paths = 0, areas = 0, footbridges = 0, railPanels = 0, piers = 0, rocks = 0, balusters = 0;
  float coastKm = 0, quayKm = 0, railKm = 0, pathKm = 0;
  std::vector<std::string> notes;
  std::vector<std::string> rejected;  // surveyed features that do not match this map, with the reason; also in notes
};
// Same as buildTerrain, returns counts. Appends meshes and instances, never touches existing entries.
TerrainStats buildTerrainStats(Scene&, const MapData&, const RoadFootprint* roads = nullptr);  // without roads it makes its own
void buildTerrainOn(Scene&, const MapData&, const RoadFootprint&);  // buildTerrain on a road footprint that already exists

// The topmost ground that the terrain draws at a point: water and trenches first, then the surveyed gardens, footpaths
// and land use from the highest layer down. No roads, buildings, copings, railings, bridges or planting. Off the land it
// answers Sea even where a path or a lawn is drawn past the coastline. Built once from the map, immutable, thread-safe.
enum class Ground : uint8_t { Sea, Canal, Lagoon, Pool, Land, Paved, Grass, Beach, Trench };
class TerrainField {
 public:
  explicit TerrainField(const MapData&);
  ~TerrainField();
  Ground kind(float x, float z) const;
  float height(float x, float z) const;        // surface height of kind() (sea and canals -1.5, a trench -6.1)
  bool water(float x, float z) const;          // Sea, Canal, Lagoon or Pool
  bool sea(float x, float z) const;            // sea-level water (Sea or Canal): boats, pontoons
  bool beach(float x, float z) const;          // mapped beach on dry land, whatever is laid over it
 private:
  struct Impl;
  std::unique_ptr<Impl> m;
};

namespace terrain {
// Instanced templates. Rail panel: cast iron, coffee colour, 2.4 m along local -z from z=0, base at y=0, 1.04 m high.
constexpr float kRailPanel = 2.4f;
Mesh makeRailPanel(int lod);       // 0 near (oval loops and scrolls), 1 far
Mesh makeQuayPier();               // cream stone pier with cap, 0.42 m square, base at y=0
Mesh makeBaluster();               // turned cream stone baluster, 0.62 m
Mesh makeRock(int variant);        // armour boulder about 1.6 m across, centred
}
}
