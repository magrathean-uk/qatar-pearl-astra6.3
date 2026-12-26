#pragma once
// Player contact against the vertical road wall faces (Scene::barriers, pearl::RoadBarrier). Private to Motion.cpp.
// Portable C++26, header only, no allocation per query. Planar x,z metres, y up. docs/BarrierContact.md.
//
// A face is a vertical quad: top edge a..b, lower edge at the same x,z from lowA to lowB. It blocks from either side,
// so inner and outer faces of a parapet (0.32 m apart) and faces given in either winding work alike. The car is pushed
// back to the side its centre is on. Contact is the body rectangle clipped to the face's own span, so the push is
// always along the face normal (no snagging on the joints of a wall built from short pieces); a free end of a wall
// inside the body pushes the body off along the body axes instead, whichever is shallower.
#include "Pearl.hpp"
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace pearl::wall {

struct P2 { float x = 0, z = 0; };
inline P2 sub(P2 a, P2 b) { return {a.x - b.x, a.z - b.z}; }
inline P2 add(P2 a, P2 b) { return {a.x + b.x, a.z + b.z}; }
inline P2 mul(P2 a, float s) { return {a.x * s, a.z * s}; }
inline float dotp(P2 a, P2 b) { return a.x * b.x + a.z * b.z; }

// Vertical reach of the Land Cruiser body above the ground under it: a wall top lower than kStep is driven over
// (kerb, plinth, a tapered wall end), a wall whose lower edge is above kRoof is driven under (a raised deck).
constexpr float kStep = 0.25f, kRoof = 1.95f, kMinHeight = 0.05f;
constexpr float kMinLen = 0.02f, kFar = 1.0e6f, kJoin = 0.05f;

struct Face {
  P2 a, b, t, n;                     // ends, unit direction a->b, unit normal (left of t, either side blocks)
  float len = 0;
  float topA = 0, topB = 0, lowA = 0, lowB = 0;
  bool freeA = true, freeB = true;   // an end not shared with another face (a real wall end)
  float top(float s) const { float f = len > 0 ? s / len : 0; f = f < 0 ? 0 : (f > 1 ? 1 : f); return topA + (topB - topA) * f; }
  float low(float s) const { float f = len > 0 ? s / len : 0; f = f < 0 ? 0 : (f > 1 ? 1 : f); return lowA + (lowB - lowA) * f; }
};

// Validates one face. Rejects non-finite or absurd coordinates, planar slivers and faces with no height anywhere.
// A top below its lower edge is taken as swapped.
inline bool makeFace(const RoadBarrier& in, Face& f) {
  const float v[8] = {in.a.x, in.a.y, in.a.z, in.b.x, in.b.y, in.b.z, in.lowA, in.lowB};
  for (float x : v) if (!std::isfinite(x) || std::fabs(x) > kFar) return false;
  f = Face();
  f.a = {in.a.x, in.a.z}; f.b = {in.b.x, in.b.z};
  P2 d = sub(f.b, f.a); f.len = std::sqrt(dotp(d, d));
  if (!(f.len >= kMinLen)) return false;
  f.t = mul(d, 1.0f / f.len); f.n = {-f.t.z, f.t.x};
  f.topA = std::fmax(in.a.y, in.lowA); f.lowA = std::fmin(in.a.y, in.lowA);
  f.topB = std::fmax(in.b.y, in.lowB); f.lowB = std::fmin(in.b.y, in.lowB);
  return std::fmax(f.topA - f.lowA, f.topB - f.lowB) >= kMinHeight;
}

// Marks the ends shared by two faces (a wall polyline or a corner) so only real wall ends push along the body axes.
inline void markJoints(std::vector<Face>& faces) {
  auto key = [](int x, int z) { return (int64_t(x) << 32) ^ int64_t(uint32_t(z)); };
  auto q = [](float v) { return int(std::floor(v / kJoin)); };
  std::unordered_map<int64_t, std::vector<int>> ends;
  ends.reserve(faces.size() * 2);
  for (int i = 0; i < int(faces.size()); i++) {
    ends[key(q(faces[i].a.x), q(faces[i].a.z))].push_back(2 * i);
    ends[key(q(faces[i].b.x), q(faces[i].b.z))].push_back(2 * i + 1);
  }
  for (int i = 0; i < int(faces.size()); i++) for (int e = 0; e < 2; e++) {
    Face& f = faces[i]; P2 p = e ? f.b : f.a; float top = e ? f.topB : f.topA, low = e ? f.lowB : f.lowA;
    bool shared = false;
    for (int dx = -1; dx <= 1 && !shared; dx++) for (int dz = -1; dz <= 1 && !shared; dz++) {
      auto it = ends.find(key(q(p.x) + dx, q(p.z) + dz)); if (it == ends.end()) continue;
      for (int id : it->second) {
        if (id / 2 == i) continue;
        const Face& g = faces[id / 2]; P2 o = (id & 1) ? g.b : g.a; P2 dd = sub(o, p);
        float gt = (id & 1) ? g.topB : g.topA, gl = (id & 1) ? g.lowB : g.lowA;
        if (dotp(dd, dd) <= kJoin * kJoin && gl < top && low < gt) { shared = true; break; }  // same deck: spans overlap
      }
    }
    (e ? f.freeB : f.freeA) = !shared;
  }
}

// Body: centre c, unit forward fw and right rg, half length hl, half width hw. ground(P2) is the car's own ground
// height under a planar point (deck, grade and body pitch). On contact: n pushes the body away, depth is how far,
// at is the touching point on the body before the push.
struct Hit { P2 n, at; float depth = 0; };
template <class Ground>
bool bodyContact(const Face& f, P2 c, P2 fw, P2 rg, float hl, float hw, const Ground& ground, Hit& out) {
  auto blocks = [&](P2 q, float s) {
    float top = f.top(s), low = f.low(s), g = ground(q);
    return top - low >= kMinHeight && top > g + kStep && low < g + kRoof;
  };
  P2 rel = sub(c, f.a);
  float cs = dotp(rel, f.t), cd = dotp(rel, f.n), reach = hl + hw;
  if (cs < -reach || cs > f.len + reach || std::fabs(cd) > reach) return false;
  P2 poly[8], tmp[8]; int np = 4, nt;
  poly[0] = add(c, add(mul(fw, hl), mul(rg, hw))); poly[1] = add(c, sub(mul(fw, hl), mul(rg, hw)));
  poly[2] = sub(c, add(mul(fw, hl), mul(rg, hw))); poly[3] = add(c, sub(mul(rg, hw), mul(fw, hl)));
  // clip the body to the face's span 0 <= s <= len
  auto clip = [&](const P2* in, int n, P2* o, float lim, float sign) {
    int k = 0;
    for (int i = 0; i < n; i++) {
      P2 p = in[i], q = in[(i + 1) % n];
      float sp = sign * (dotp(sub(p, f.a), f.t) - lim), sq = sign * (dotp(sub(q, f.a), f.t) - lim);
      if (sp <= 0) o[k++] = p;
      if ((sp < 0) != (sq < 0) && sp != sq) o[k++] = add(p, mul(sub(q, p), sp / (sp - sq)));
    }
    return k;
  };
  nt = clip(poly, np, tmp, f.len, 1.0f); np = clip(tmp, nt, poly, 0.0f, -1.0f);
  float side = cd >= 0 ? 1.0f : -1.0f, best = 0; P2 at{};
  for (int i = 0; i < np; i++) {
    P2 r = sub(poly[i], f.a); float pen = -side * dotp(r, f.n);
    if (pen > best && blocks(poly[i], dotp(r, f.t))) { best = pen; at = poly[i]; }
  }
  if (best <= 0) return false;
  Hit h{mul(f.n, side), at, best};
  // a free wall end inside the body: out along the shallower body axis when that is less than the face push
  for (int e = 0; e < 2; e++) {
    if (!(e ? f.freeB : f.freeA)) continue;
    P2 p = e ? f.b : f.a, d = sub(p, c); float lx = dotp(d, fw), lz = dotp(d, rg);
    float ex = hl - std::fabs(lx), ez = hw - std::fabs(lz);
    if (ex <= 0 || ez <= 0 || !blocks(p, e ? f.len : 0.0f)) continue;
    float dep = std::fmin(ex, ez);
    if (dep >= h.depth) continue;
    P2 n = ex < ez ? mul(fw, lx > 0 ? -1.0f : 1.0f) : mul(rg, lz > 0 ? -1.0f : 1.0f);
    h = {n, sub(p, mul(n, dep)), dep};  // at: the body face, which meets the wall end after the push
  }
  out = h; return true;
}

}  // namespace pearl::wall
