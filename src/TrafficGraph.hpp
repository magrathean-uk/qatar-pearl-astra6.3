#pragma once
// Road graph rules private to src/Motion.cpp (docs/TrafficGraph.md). Portable C++23.
#include "MotionRoad.hpp"
#include <cmath>
namespace pearl::trafficgraph {

// The extractor writes each closed street and roundabout twice under one OSM id: the carriageway (pearl=road, every
// junction vertex) and its paved surface (pearl=area, without area=yes, a subset of those vertices). Only the
// carriageway is a lane; driving both laid a second, coincident ring with its own connectors at 43 places. Untagged
// (synthetic) ways stay drivable.
inline bool laneWay(const Way& w) { return isDrivable(w) && w.get("pearl") != "area"; }

// A turn sharper than this between two different one-way carriageways is a reversal round the nose of a central
// island (Marina Way 22 at -66,165: 1001042070 into 1001042069 is 145 deg about a 1 m nose). No rig can make it
// inside the paving, so it is not a connector where the junction offers another way on and the outbound carriageway
// another feeder. Ring links are exempt: an exit off a polygonal ring is turned round the ring, not an island.
constexpr float kIslandTurn = 2.4f;  // radians, 137.5 deg
inline bool islandReversal(bool inOneway, bool inRing, bool outOneway, bool outRing, float turn) {
  return inOneway && outOneway && !inRing && !outRing && std::fabs(turn) > kIslandTurn;
}
}
