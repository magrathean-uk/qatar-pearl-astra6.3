#pragma once
// Map reader and helpers for assets/pearl.map (format: docs/map.md).
// Portable C++20, no dependencies beyond the standard library.
#include "Pearl.hpp"
#include <string>
#include <string_view>
#include <vector>
#include <unordered_map>
namespace pearl {
// World origin and local projection (docs/CONTRACT.md): +x east, +z south, metres.
constexpr double kMapOriginLon = 51.5500, kMapOriginLat = 25.3700;
// WGS84 metres per degree at the origin latitude, same constants as tools/survey.py.
double mapMetresPerDegLon();
double mapMetresPerDegLat();
Vec3 lonLatToWorld(double lon, double lat);
void worldToLonLat(Vec3 p, double& lon, double& lat);

// Parse map text. Throws std::runtime_error naming the line on malformed input.
MapData parseMap(std::string_view text);

struct MapStats {
  size_t ways = 0, points = 0, closed = 0;
  float minX = 0, maxX = 0, minZ = 0, maxZ = 0;
  std::unordered_map<std::string, size_t> byKind;  // by tag "pearl"
};
MapStats mapStats(const MapData& m);
// Contract checks: finite coords, rings >=3 points with no repeated closing
// vertex, every way has a "pearl" kind, roads have width and lanes. Empty = valid.
std::vector<std::string> validateMap(const MapData& m, size_t maxErrors = 50);

// Even-odd point-in-polygon on x,z.
bool pointInRing(const std::vector<Vec3>& ring, float x, float z);
// True when (x,z) is inside any pearl=land polygon (linear scan; cache if hot).
bool isLand(const MapData& m, float x, float z);
// Derived values written by the extractor, with safe fallbacks.
float tagFloat(const Way& w, const std::string& key, float fallback);
inline float surveyedRoadWidth(const Way& w) { return tagFloat(w, "pearl:width", 6.5f); }
inline int roadLanes(const Way& w) { return int(tagFloat(w, "pearl:lanes", 2)); }
inline float buildingHeight(const Way& w) { return tagFloat(w, "pearl:height", 12); }
inline float buildingMinHeight(const Way& w) { return tagFloat(w, "pearl:min_height", 0); }
// Nearest point on any way of the given kind ("road", "path", ...). Returns index
// into m.ways or -1; outputs distance, segment index and heading (yaw, radians).
struct WayHit { int way = -1; int seg = -1; float dist = 1e30f; Vec3 p{}; float yaw = 0; };
WayHit nearestWay(const MapData& m, float x, float z, const std::string& kind);
}
