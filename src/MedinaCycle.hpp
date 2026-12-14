#pragma once
#include "Pearl.hpp"

namespace pearl::medinacycle {

enum class Lamp { Red, Amber, Green };

// Gameplay timing, shared by both directions and their left bays.
inline Lamp lamp(bool boulevard, float seconds) {
  float t = std::fmod(seconds, 50.f);
  if (t < 0) t += 50.f;
  if (boulevard) return t < 24 ? Lamp::Green : t < 27 ? Lamp::Amber : Lamp::Red;
  return t < 29 ? Lamp::Red : t < 45 ? Lamp::Green : t < 48 ? Lamp::Amber : Lamp::Red;
}

// Register once at map load. A signal is a node on a particular incoming
// one-way road, upstream of a shared point with a marked foot crossing.
inline bool present(const MapData& map) {
  auto find = [&](int64_t id) -> const Way* {
    const Way* found = nullptr;
    for (const Way& w : map.ways) if (w.id == id) {
      if (found) return nullptr;
      found = &w;
    }
    return found;
  };
  auto same = [](Vec3 p, Vec3 q) { return length(p - q) < .005f; }; // centimetre map
  struct Road {
    int64_t id;
    const char *type, *lanes;
    size_t count;
    Vec3 first, last;
  };
  // The ten MedinaBox arms, the remaining westbound stub and six feeders.
  constexpr Road roads[] = {
    {859076962, "secondary", "2", 2, {98.22f,0,-141.75f}, {105.23f,0,-139.26f}},
    {1299946895,"secondary", "2", 2, {105.23f,0,-139.26f}, {113.98f,0,-136.21f}},
    {1028088151,"secondary", "2", 2, {113.98f,0,-136.21f}, {122.56f,0,-132.97f}},
    {1041978540,"secondary", "2", 2, {128.81f,0,-144.82f}, {122.24f,0,-147.71f}},
    {859076964, "secondary", "2", 2, {122.24f,0,-147.71f}, {112.68f,0,-151.89f}},
    {1028088161,"secondary", "3", 2, {112.68f,0,-151.89f}, {105.47f,0,-155.28f}},
    {859076966, "residential", "2", 4, {130.88f,0,-180.97f}, {112.68f,0,-151.89f}},
    {859076967, "residential", "2", 3, {112.68f,0,-151.89f}, {105.23f,0,-139.26f}},
    {1028088149,"residential", "1", 3, {122.56f,0,-132.97f}, {128.81f,0,-144.82f}},
    {859076961, "secondary_link", "3", 8, {113.98f,0,-136.21f}, {112.68f,0,-151.89f}},
    {1028088152,"secondary", "2", 2, {134.36f,0,-142.45f}, {128.81f,0,-144.82f}},
    {1034261944,"secondary", "2", 4, {39.52f,0,-166.11f}, {98.22f,0,-141.75f}},
    {1028088154,"secondary_link", "1", 12, {-45.62f,0,-222.13f}, {109.15f,0,-145.50f}},
    {1028088156,"secondary_link", "3", 6, {75.35f,0,-74.73f}, {113.98f,0,-136.21f}},
    {1028088157,"residential", "1", 4, {103.96f,0,-100.74f}, {122.56f,0,-132.97f}},
    {1028088160,"secondary_link", "1", 12, {318.26f,0,-125.63f}, {126.10f,0,-139.54f}},
    {1028088162,"secondary", "2", 5, {194.23f,0,-129.61f}, {134.36f,0,-142.45f}}
  };
  for (const Road& r : roads) {
    const Way* w = find(r.id);
    if (!w || w->closed || w->pts.size() != r.count || !same(w->pts.front(), r.first) ||
        !same(w->pts.back(), r.last) || w->get("pearl") != "road" || w->get("highway") != r.type ||
        w->get("lanes") != r.lanes || w->get("oneway") != "yes" || !w->get("bridge").empty() ||
        !w->get("width").empty() || w->get("junction") == "roundabout" ||
        !w->get("tunnel").empty() || w->get("area") == "yes" || w->get("access") == "no" ||
        w->get("motor_vehicle") == "no" || w->get("vehicle") == "no") return false;
    // Both narrow Boulevard left bays lack a surface tag in the extract.
    if (w->get("surface") != ((r.id == 1028088154 || r.id == 1028088160) ? "" : "asphalt")) return false;
  }
  struct Control {
    int64_t node, road, walk;
    size_t signalAt, crossingAt, walkAt;
    Vec3 bar, crossing;
  };
  constexpr Control controls[] = {
    {9568795994,1034261944,771845177, 2,3,1, {83.14f,0,-147.91f}, {98.22f,0,-141.75f}},
    {9568795995,1028088154,771845177, 8,10,2,{85.66f,0,-154.49f}, {101.62f,0,-148.10f}},
    {9568795996,1028088156,771845176, 3,4,2, {105.90f,0,-122.47f},{110.03f,0,-129.60f}},
    {9568795997,1028088157,771845176, 1,2,3, {114.02f,0,-117.83f},{118.91f,0,-126.13f}},
    {9568795998,859076966, 771845178, 1,2,1, {120.58f,0,-165.18f},{117.94f,0,-161.13f}},
    {9568795999,1028088160,914329333, 9,10,1,{134.94f,0,-136.88f},{132.00f,0,-137.65f}},
    {9568796000,1028088162,914329333, 3,4,2, {137.86f,0,-141.55f},{134.36f,0,-142.45f}}
  };
  for (const Control& c : controls) {
    const Way *n = find(c.node), *r = find(c.road), *w = find(c.walk);
    if (!n || n->closed || n->pts.size() != 1 || n->get("pearl") != "signal" || n->get("osm") != "node" ||
        n->get("highway") != "traffic_signals" || n->get("traffic_signals") != "signal" ||
        n->get("traffic_signals:direction") != (c.node == 9568795998 ? "" : "forward") ||
        !same(n->pts[0], c.bar) || !r || r->pts.size() <= c.crossingAt ||
        !same(r->pts[c.signalAt], c.bar) || !same(r->pts[c.crossingAt], c.crossing) ||
        !w || w->closed || w->pts.size() <= c.walkAt || !same(w->pts[c.walkAt], c.crossing) ||
        w->get("pearl") != "path" || w->get("highway") != "footway" ||
        w->get("footway") != "crossing" || w->get("crossing") != "marked")
      return false;
  }
  return true;
}

} // namespace pearl::medinacycle
