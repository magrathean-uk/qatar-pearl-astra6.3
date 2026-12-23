#pragma once
// Road conventions shared by the motion code and the road/world builders.
// Everything is metric, planar in x,z. Include only Pearl.hpp types.
//   roadWidth(way)      total carriageway width (both directions), centred on the way polyline
//   laneOffset(way,k)   signed lateral offset of travel lane k from the polyline, +right of travel
//   wayHeight(way,s,L)  deck/ground height at arc length s (bridges and tunnels ramp; flat otherwise)
// Right-hand traffic: a vehicle travelling along the way direction uses lanes with positive offset.
#include "Pearl.hpp"
#include "AbrajRoad.hpp"
#include "LusailGrade.hpp"
#include "MarsaGrade.hpp"
#include "RegisDrive.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
namespace pearl {

inline float motionTagNum(const Way& w, const char* k, float d) {
  std::string s = w.get(k);
  if (s.empty()) return d;
  char* e = nullptr;
  float v = std::strtof(s.c_str(), &e);
  return e == s.c_str() ? d : v;
}

inline bool isDrivable(const Way& w) {
  if (w.pts.size() < 2) return false;
  std::string h = w.get("highway");
  static const char* ok[] = {"motorway", "motorway_link", "trunk", "trunk_link", "primary", "primary_link",
                             "secondary", "secondary_link", "tertiary", "tertiary_link", "unclassified",
                             "residential", "living_street", "service", "road"};
  bool f = false;
  for (const char* o : ok) if (h == o) { f = true; break; }
  if (!f) return false;
  if (w.get("area") == "yes") return false;
  for (const char* k : {"access", "motor_vehicle", "vehicle"}) if (w.get(k) == "no") return false;
  return true;
}

// 0 most important. Used for priority at junctions.
inline int roadRank(const Way& w) {
  std::string h = w.get("highway");
  if (h.rfind("motorway", 0) == 0) return 0;
  if (h.rfind("trunk", 0) == 0) return 1;
  if (h.rfind("primary", 0) == 0) return 2;
  if (h.rfind("secondary", 0) == 0) return 3;
  if (h.rfind("tertiary", 0) == 0) return 4;
  if (h == "unclassified" || h == "residential" || h == "road") return 5;
  if (h == "living_street") return 6;
  return 7;
}

inline bool isRoundabout(const Way& w) { return w.get("junction") == "roundabout"; }

inline bool isOneway(const Way& w) {
  std::string o = w.get("oneway");
  if (o == "yes" || o == "1" || o == "true") return true;
  if (o == "no") return false;
  return isRoundabout(w) || w.get("highway") == "motorway";
}

inline bool isBridge(const Way& w) { std::string b = w.get("bridge"); return !b.empty() && b != "no"; }
// Pearl Boulevard under the Abraj roundabout (both centre ways) runs in a trench; see gradeProfile below.
inline bool isAbrajUnderpass(const Way& w) { return w.id == 151542337 || w.id == 162348035; }
inline bool isTunnel(const Way& w) {
  if (isAbrajUnderpass(w) || lusail::approachCut(w.id)) return true;
  std::string b = w.get("tunnel"); return !b.empty() && b != "no" && b != "building_passage";
}

// Travel lanes in ONE direction.
inline int lanesPerDirection(const Way& w) {
  if (w.id == abraj::street100) return 3;  // two through and the stud-delimited auxiliary
  int total = int(motionTagNum(w, "lanes", 0));
  int rk = roadRank(w);
  bool one = isOneway(w);
  if (total <= 0) total = one ? (rk <= 2 ? 2 : 1) : (rk <= 2 ? 4 : 2);
  int n = one ? total : std::max(1, total / 2);
  return std::clamp(n, 1, 5);
}

inline float laneWidth(const Way& w) {
  float wd = motionTagNum(w, "width", 0);
  int n = lanesPerDirection(w) * (isOneway(w) ? 1 : 2);
  if (wd >= 2.4f) return std::clamp(wd / float(n), 2.4f, 4.2f);
  switch (roadRank(w)) {
    case 0: return 3.65f; case 1: return 3.6f; case 2: return 3.5f; case 3: return 3.4f; case 4: return 3.3f;
    case 5: return isRoundabout(w) ? 3.8f : 3.1f;
    default: return 2.9f;
  }
}

// Total carriageway width, both directions, including hard shoulders.
inline float roadWidth(const Way& w) {
  if (w.id == marsa_span::inbound || w.id == marsa_span::outbound) return marsa_span::edge - marsa_span::divider;
  return abraj::pavedWidth(w.id, laneWidth(w) * float(lanesPerDirection(w) * (isOneway(w) ? 1 : 2)));
}
inline float roadHalfWidth(const Way& w) { return 0.5f * roadWidth(w); }

// Lateral offset of lane k (0 = leftmost in travel direction) from the way polyline, positive to the right of travel.
inline float laneOffset(const Way& w, int lane) {
  int n = lanesPerDirection(w);
  float lw = laneWidth(w);
  return isOneway(w) ? (float(lane) - 0.5f * float(n - 1)) * lw : (float(lane) + 0.5f) * lw;
}

// The pavement that Roads lays beside a way without a mapped one: its width behind the kerb, and the sides that have it,
// seen along the way. Motion keeps parked cars off the same strip.
struct Pavement { float width = 0; bool left = true, right = true; };
inline Pavement pavementOf(const Way& w) {
  Pavement p;
  const std::string h = w.get("highway"), sw = w.get("sidewalk");
  if (h == "motorway" || h == "motorway_link" || h == "trunk" || h == "trunk_link") p.width = 0;
  else if (h == "service") { const std::string sv = w.get("service"); p.width = (sv == "parking_aisle" || sv == "drive-through" || sv == "driveway") ? 0.f : 1.5f; }
  else p.width = roadRank(w) <= 3 ? 1.6f : 2.4f;  // boulevard verges: a narrow paved strip, then Terrain's planted median
  if (isRoundabout(w)) p.width = std::min(p.width, 2.0f);
  if (sw == "no" || sw == "none" || sw == "separate") p.left = p.right = false;
  else if (sw == "left") p.right = false;
  else if (sw == "right") p.left = false;
  return p;
}

constexpr int64_t kGewanDeck = 1034237765, kGewanEntry = 1034237764, kGewanExit = 1050980426;
// m/s
inline float speedLimit(const Way& w) {
  if (w.id == kGewanEntry) return 30 / 3.6f;  // the surveyed 30 board at the fork; the map has no limit here
  float ms = motionTagNum(w, "maxspeed", 0);
  if (ms > 5) return std::min(ms, 130.0f) / 3.6f;
  switch (roadRank(w)) {
    case 0: return 27.8f; case 1: return 22.2f; case 2: return 16.7f; case 3: return 13.9f; case 4: return 11.1f;
    case 5: return 8.9f; default: return 5.6f;
  }
}

inline float wayLength(const Way& w) {
  float L = 0;
  for (size_t i = 1; i < w.pts.size(); i++) L += std::hypot(w.pts[i].x - w.pts[i - 1].x, w.pts[i].z - w.pts[i - 1].z);
  if (w.closed && w.pts.size() > 2) L += std::hypot(w.pts[0].x - w.pts.back().x, w.pts[0].z - w.pts.back().z);
  return L;
}

// Surveyed grade corrections from the reference drives (multi-view reconstruction), keyed by OSM way id.
// Street 201 over the Qanat: one crest 2.35 m at z=-858 between the crossings at z=-793.07 and z=-920.48, across
// 256499053, 256498981 and 256499042; the two short side ways at each end taper back to pavement level.
// Pearl Boulevard at Abraj: both centre ways dive to -6.1 m under the roundabout, 125 m ramps; its bridges stay at grade.
inline bool isQanatCrest(const Way& w) { return w.id == 256499053 || w.id == 256498981 || w.id == 256499042; }
// Gewan uses the surveyed deck stations. kGewanEntryL is the original grade
// station of the abutment. Referencing from the deck keeps its entire
// profile (including the pylons and exit) fixed as the approach length changes.
constexpr float kGewanPylonS[2] = {88.f, 174.f}, kGewanDeckY = 8.80f, kGewanEntryL = 114.5f, kGewanDeckL = 208.6f, kGewanExitL = 201.9f;
inline bool isGewanRamp(const Way& w) { return w.id == kGewanEntry || w.id == kGewanExit; }
inline float gewanGrade(float c) {
  const float a = kGewanEntryL + kGewanPylonS[0], b = kGewanEntryL + kGewanPylonS[1], e = kGewanEntryL + kGewanDeckL + kGewanExitL;
  auto ss = [](float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3 - 2 * t); };
  // Original vertical control used by the deck and unadjusted survey.
  constexpr float nose = 14.f;
  if (c <= nose) return abraj::bed(-1981.9f + .78f * std::max(c,0.f));
  if (c <= a) return abraj::interpolate(abraj::bed(-1981.9f+.78f*nose), kGewanDeckY,
                                         .0085f * (a-nose), 0, (c-nose)/(a-nose));
  if (c >= b) return kGewanDeckY * ss((e - c) / (e - b));
  float q = std::sin(3.14159265f * (c - a) / (b - a));
  return kGewanDeckY + 0.15f * q * q;
}
inline bool hasGradeProfile(const Way& w) {
  if (lusail::graded(w.id) || regis::graded(w.id) || abraj::onBed(w.id) || abraj::onForecourt(w.id)) return true;
  switch (w.id) {
    case marsa_span::inbound: case marsa_span::outbound:
    case 256499053: case 256498981: case 256499042: case 1301449579: case 771916795: case 1301449674: case 772666892:
    case 151530852: case 151530860: case kGewanEntry: case kGewanDeck: case kGewanExit: return true;
    default: return false;
  }
}
inline float qanatCrest(float z) {
  const float zA = -793.07f, zP = -858.f, zB = -920.48f;
  if (z >= zA || z <= zB) return 0;
  float u = z > zP ? 0.5f * (zA - z) / (zA - zP) : 0.5f + 0.5f * (zP - z) / (zP - zB);
  return 2.35f * std::pow(std::sin(3.14159265f * u), z > zP ? 1.35f : 1.2f);
}
inline float wayPointZ(const Way& w, float s) {
  for (size_t i = 1; i < w.pts.size(); i++) {
    float l = std::hypot(w.pts[i].x - w.pts[i - 1].x, w.pts[i].z - w.pts[i - 1].z);
    if (s <= l || i + 1 == w.pts.size()) return w.pts[i - 1].z + (w.pts[i].z - w.pts[i - 1].z) * std::clamp(l > 1e-6f ? s / l : 0.f, 0.f, 1.f);
    s -= l;
  }
  return w.pts.empty() ? 0.f : w.pts.back().z;
}
inline float gradeProfile(const Way& w, float s) {
  if (lusail::graded(w.id)) return lusail::height(w.id, s, wayLength(w));
  if (regis::graded(w.id)) return regis::wayLevel(w,s);
  if (isQanatCrest(w)) return qanatCrest(wayPointZ(w, s));
  auto stub = [&](float jx, float jz, float D) {  // side way: junction height easing to 0 at D metres from the junction
    float d = std::hypot(w.pts[0].x - jx, w.pts[0].z - jz) + s, t = 1.f - std::clamp(d / D, 0.f, 1.f);
    return qanatCrest(jz) * t * t * (3 - 2 * t);
  };
  auto dive = [&](float a, float b) {  // trench floor at -6.1 m over [a,b], smoothstep ramps of 125 m
    float d = s < a ? (a - s) / 125.f : s > b ? (s - b) / 125.f : 0.f, t = 1.f - std::min(d, 1.f);
    return -6.1f * t * t * (3 - 2 * t);
  };
  switch (w.id) {
    // The straight one-way lines start at different cross-sections, and run in opposite directions.
    case marsa_span::inbound: case marsa_span::outbound:
      return marsa_span::height(marsa_span::station(w.pts.front()) + (w.id == marsa_span::inbound ? s : -s));
    case 1301449579: case 771916795: return stub(-369.22f, -815.00f, 25.9f);
    case 1301449674: case 772666892: return stub(-327.21f, -901.63f, 26.8f);
    case 151542337: return abraj::bed(abraj::eastAt(w,s)) + dive(365.f, 488.f);
    case 162348035: return abraj::bed(abraj::eastAt(w,s)) + dive(392.f, 525.f);
    case kGewanEntry: {
      float len = wayLength(w), c = kGewanEntryL-(len-s);
      if (w.pts.empty() || length(w.pts.front()-splitter::junction) > .01f) return gewanGrade(c);
      // One road bed up to the island nose. The wall heights in Q_12784
      // place the ramp toe at the yellow ends, already above the street.
      constexpr float toe = splitter::railS + splitter::cap;
      if (s < toe) return abraj::bed(abraj::eastAt(w,s));
      if (s < splitter::railS) {
        float h = abraj::bed(abraj::eastAt(w,toe));
        return abraj::interpolate(h,splitter::railY,-splitter::cap*.0075f,
                                  -splitter::cap*splitter::railGrade,(toe-s)/splitter::cap);
      }
      // Meet the original height and tangent before the last 14 m of
      // the bend. The bridge, both pillars and the entire far side stay fixed.
      constexpr float join = kGewanEntryL-14.f;
      if (c >= join) return gewanGrade(c);
      float span = len-14.f-splitter::railS;
      float slope = gewanGrade(join+.5f)-gewanGrade(join-.5f);
      return abraj::interpolate(splitter::railY,gewanGrade(join),splitter::railGrade*span,
                                slope*span,(s-splitter::railS)/span);
    }
    case kGewanDeck: return gewanGrade(kGewanEntryL + s);
    case kGewanExit: return gewanGrade(kGewanEntryL + kGewanDeckL + s);
    default:
      if (abraj::onBed(w.id)) return abraj::bed(abraj::eastAt(w,s));
      if (abraj::onForecourt(w.id)) return abraj::forecourt(abraj::eastAt(w,s));
      return 0;  // Abraj roundabout bridges 151530852, 151530860: spans at grade
  }
}

inline bool wayHasExplicitHeight(const Way& w) {
  if (hasGradeProfile(w)) return true;
  for (const Vec3& p : w.pts) if (std::fabs(p.y) > 1e-3f) return true;
  return false;
}

// Height at arc length s, including the closing segment of a surveyed ring.
// Uses node y if the map carries elevation; else bridges rise and tunnels dive with a 5% grade, smoothstep ends.
inline float wayHeight(const Way& w, float s, float total) {
  if (hasGradeProfile(w)) return gradeProfile(w, s);
  if (wayHasExplicitHeight(w)) {
    float acc = 0;
    for (size_t i = 1; i < w.pts.size(); i++) {
      float l = std::hypot(w.pts[i].x - w.pts[i - 1].x, w.pts[i].z - w.pts[i - 1].z);
      if (s <= acc + l || i + 1 == w.pts.size()) {
        float f = l > 1e-6f ? std::clamp((s - acc) / l, 0.0f, 1.0f) : 0.0f;
        return w.pts[i - 1].y + (w.pts[i].y - w.pts[i - 1].y) * f;
      }
      acc += l;
    }
    return w.pts.back().y;
  }
  bool br = isBridge(w), tn = isTunnel(w);
  if ((!br && !tn) || w.closed || total < 20) return 0;
  float layer = std::max(1.0f, motionTagNum(w, "layer", 1));
  float H = br ? 4.5f + 1.5f * std::min(layer, 3.0f) : -6.0f;
  const float grade = 0.05f;
  float ramp = std::min(std::fabs(H) / grade, total * 0.5f);
  float Heff = (H < 0 ? -1.0f : 1.0f) * std::min(std::fabs(H), ramp * grade);
  float d = std::min(s, total - s);
  float t = std::clamp(d / ramp, 0.0f, 1.0f);
  return Heff * t * t * (3 - 2 * t);
}
}
