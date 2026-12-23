#pragma once
// Drivable road surface layer (Roads worker). Portable C++23, depends on Pearl.hpp, World.hpp, MotionRoad.hpp, Geo.hpp.
// buildRoads(Scene&, const MapData&) is declared in World.hpp; this header adds a stats variant and a footprint query
// that Terrain, Landscape or StreetLife may use to keep clear of carriageways, kerbs and tunnel trenches.
#include "World.hpp"
#include <memory>
#include <string>
#include <vector>
namespace pearl {

struct RoadsStats {
  size_t ways = 0, chains = 0, junctions = 0, roundabouts = 0, crossings = 0, zigzags = 0, arrows = 0, giveWays = 0,
         bumps = 0, bridgeWays = 0, tunnelWays = 0, meshes = 0, instances = 0, vertices = 0, triangles = 0, bytes = 0;
  size_t bytesSurface = 0, bytesMarkings = 0, bytesFar = 0;
  size_t chevrons = 0;  // angled white bars in merge gores
  float km = 0, goreM = 0;  // goreM: edge length turned from kerbed separator into painted asphalt gore
  std::vector<std::string> notes;  // geometric mismatches worth a look (clamped junctions, unmatched crossings)
};
// Same as buildRoads, returns counts. Appends meshes and instances to the scene, never touches existing entries.
RoadsStats buildRoadsStats(Scene&, const MapData&);

// Where the road layer puts hard surface. Built once from the map (about 20 ms), immutable, thread-safe to query.
// A copy shares the finished footprint, so one can serve every layer (WorldBuild.hpp).
class RoadFootprint {
 public:
  explicit RoadFootprint(const MapData&);
  ~RoadFootprint();
  // Carriageway (asphalt incl. junction patches) under (x,z) at deck height near y (|dy| < 2 m).
  bool onCarriageway(float x, float z, float y = 0) const;
  // Carriageway, kerb or implicit pavement within margin metres.
  bool onPaved(float x, float z, float margin = 0) const;
  // Inside an open tunnel trench or ramp below ground (Terrain must not cover it).
  bool inTrench(float x, float z) const;
 private:
  struct Impl;
  std::shared_ptr<const Impl> m;
};
}
