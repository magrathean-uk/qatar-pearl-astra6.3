#pragma once
// Clipped box hedge on the right-hand lawn of Pearl Boulevard slip 162348033, from the welcome garden past Tower 8 to
// the trees at s 320. Drive 23 / boulevardRoll22 Q_7924..Q_8045. Portable; included by BoulevardGarden.hpp after its
// portable section and private to Landscape.cpp and the tests. Evidence and tolerances: docs/SlipHedges.md.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <vector>
namespace pearl::boulevardgarden::sliphedges {
// A node is the front face (the lawn face nearest the slip) at station s and signed offset d, with the clipped top
// in metres above the road. Values: docs/ref/SlipHedges.csv faces, the vertical plane sweep (vsweep.npz, 0.85..1.65 m)
// and the film frames listed in docs/SlipHedges.md.
struct Node { float s, d, top; };
// Q_7940..7953: in front of the first palm stems; measured face s 82..88 at d 6.71..6.76, top 1.27.
inline constexpr Node kA[] = {{57.f, 7.3f, 1.30f}, {66.f, 7.0f, 1.30f}, {76.f, 6.8f, 1.28f}, {82.f, 6.71f, 1.27f},
                              {88.f, 6.76f, 1.27f}, {96.f, 6.7f, 1.30f}};
// Q_7955..7966: tall flowering hedge, measured kink s 130..142 (7.0, 6.4, 6.87), bent back at its east end before the
// open lawn of Q_7979.
inline constexpr Node kB[] = {{102.f, 7.8f, 1.55f}, {106.f, 7.0f, 1.60f}, {110.f, 6.4f, 1.55f}, {118.f, 6.8f, 1.48f},
                              {126.f, 7.1f, 1.45f}, {130.f, 7.0f, 1.45f}, {135.f, 6.4f, 1.40f}, {142.f, 6.87f, 1.35f},
                              {146.f, 8.4f, 1.25f}};
// Q_7979..7996: far back across the open lawn (Tower 8), rounded west end.
inline constexpr Node kC[] = {{166.f, 11.2f, 1.30f}, {170.f, 10.0f, 1.40f}, {180.f, 9.7f, 1.42f}, {190.f, 10.0f, 1.42f},
                              {196.f, 10.6f, 1.35f}};
// Q_8005..8019: back behind the ground cover, then a shoulder forward to d 7 round s 238..250 (sweep 6.6..7.6 low,
// 7.9..8.7 high) and back again.
inline constexpr Node kD[] = {{204.f, 10.2f, 1.42f}, {214.f, 9.6f, 1.48f}, {226.f, 9.2f, 1.50f}, {232.f, 9.3f, 1.50f},
                              {238.f, 7.0f, 1.48f}, {250.f, 7.0f, 1.45f}, {255.f, 9.0f, 1.42f}};
// Q_8032..8045: far back behind the palms (sweep 10.2..12.8), forward under the ficus (6.4..6.8) and out again
// towards the building-side face at s 319..323.
inline constexpr Node kE[] = {{258.f, 11.6f, 1.45f}, {263.f, 12.2f, 1.48f}, {276.f, 12.4f, 1.48f}, {282.f, 9.6f, 1.42f},
                              {288.f, 8.4f, 1.35f}, {293.f, 6.8f, 1.25f}, {300.f, 6.6f, 1.22f}, {304.f, 7.0f, 1.25f},
                              {310.f, 8.6f, 1.35f}, {316.f, 10.0f, 1.45f}, {320.f, 11.2f, 1.55f}};
struct Hedge { const Node* nodes; uint8_t count; };
inline constexpr Hedge kHedges[] = {{kA, uint8_t(std::size(kA))}, {kB, uint8_t(std::size(kB))}, {kC, uint8_t(std::size(kC))},
                                    {kD, uint8_t(std::size(kD))}, {kE, uint8_t(std::size(kE))}};

// Kit template Kit::ab[8]: makeAbrajHedge(2.0, 0.75, 0.9), centred on x and z, foot at y = 0.
inline constexpr float kTemplateL = 2.f, kTemplateH = .75f, kTemplateW = .9f;
inline constexpr float kWidth = 1.15f;        // the depth is not measurable from the road; seen as about one metre
inline constexpr float kStep = 5.f;           // body pieces along the run (BoulevardGarden's instance budget)
inline constexpr float kEndLen = 1.2f;        // chamfered end pieces
inline constexpr float kEndDrop = .16f, kEndNarrow = .80f;
inline constexpr float kOverlap = .05f;       // each piece reaches this far past its neighbour joint
inline constexpr float kSeat = kLawnY - .03f; // foot just under Terrain's lawn
inline constexpr Color kTint{.80f, .88f, .66f};   // deep olive

inline Node at(const Hedge& h, float s) {
  if (s <= h.nodes[0].s) return h.nodes[0];
  for (int i = 1; i < h.count; ++i)
    if (s <= h.nodes[i].s) {
      const Node a = h.nodes[i - 1], b = h.nodes[i]; const float t = (s - a.s) / (b.s - a.s);
      return {s, a.d + (b.d - a.d) * t, a.top + (b.top - a.top) * t};
    }
  return h.nodes[h.count - 1];
}
// Hand-clipped tops wander a few centimetres; deterministic per station.
inline float wander(float s) {
  const uint32_t h = uint32_t(int(std::lround(s * 10.f))) * 2654435761u;
  return .03f * std::sin(s * .83f) + .05f * (float((h >> 13) & 1023u) / 1023.f - .5f);
}
// One instance of the kit hedge. s0..s1 along the slip; end: a chamfered end piece, lower and narrower, front kept.
struct Piece { float s0, s1; uint8_t hedge; bool end; };
struct Placed { Vec3 p; float yaw; Vec3 scale; float front, top; };
inline Placed place(const Piece& k, bool end) {
  const Hedge& h = kHedges[k.hedge];
  const Node a = at(h, k.s0), b = at(h, k.s1), m = at(h, .5f * (k.s0 + k.s1));
  const float w = end ? kWidth * kEndNarrow : kWidth;
  const Vec3 pa = point(k.s0, a.d + .5f * w), pb = point(k.s1, b.d + .5f * w);
  const float len = std::hypot(pb.x - pa.x, pb.z - pa.z) + 2 * kOverlap;
  const float top = m.top + wander(.5f * (k.s0 + k.s1)) - (end ? kEndDrop : 0.f);
  return {{.5f * (pa.x + pb.x), kSeat, .5f * (pa.z + pb.z)}, std::atan2(pb.z - pa.z, pb.x - pa.x),
          {len / kTemplateL, (top - kSeat) / kTemplateH, w / kTemplateW}, m.d, top};
}
// Every run: a chamfered end piece at each end and near-equal body pieces between.
inline std::vector<Piece> pieces() {
  std::vector<Piece> v;
  for (size_t i = 0; i < std::size(kHedges); ++i) {
    const Hedge& h = kHedges[i];
    const float a = h.nodes[0].s, b = h.nodes[h.count - 1].s, in0 = a + kEndLen, in1 = b - kEndLen;
    const int n = std::max(1, int(std::ceil((in1 - in0) / kStep)));
    v.push_back({a, in0, uint8_t(i), true});
    for (int k = 0; k < n; ++k) v.push_back({in0 + (in1 - in0) * k / n, in0 + (in1 - in0) * (k + 1) / n, uint8_t(i), false});
    v.push_back({in1, b, uint8_t(i), true});
  }
  return v;
}
}  // namespace pearl::boulevardgarden::sliphedges
