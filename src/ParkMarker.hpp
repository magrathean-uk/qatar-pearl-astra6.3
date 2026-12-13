#pragma once
// Street 201, Q_0936 and Q_4142. Private to the sign planner and its two meshes.
#include "Pearl.hpp"
#include <array>

namespace pearl::signs::parkmarker {
constexpr int64_t street = 256499042, zebra = 7213686202, drive = 772666893;
constexpr Vec3 crossing{-315.41f,0,-920.48f};
constexpr float grass = -.055f, face = .088f;
constexpr float panelLow = 1.382f-grass, apex = 3.736f-grass, finial = apex+.265f;

// Distances from the crossing, along and right of the northbound centreline.
// The walk ends at 5.34 m. Clear it with the full plate and the bent rail.
constexpr float markerS = 2.01f+face, markerR = 5.835f;
constexpr float screenS = 9.45f, screenR = 5.63f;

// Local +z looks back towards the crossing. Start at the kerbside fold A,
// go to B, return inside the garden path and chamfer the near end at C.
// Both the cloth and the contact perimeter follow these same joins.
struct Corner { Vec3 top; int bays; };
constexpr std::array<Corner,5> wrap{{
    {{0,    2.929f-grass, 0},      4},
    {{.30f, 2.884f-grass,-9.10f},  1},
    {{2.70f,2.948f-grass,-8.93f},  5},
    {{1.91f,3.064f-grass, 1.90f},  1},
    {{.75f, 3.012f-grass, 1.64f},  1}
}};

// Overlapping discs follow the wrap, including the two short returns.
constexpr float radius=.185f;
template<class F> bool perimeter(F visit) {
  for (size_t i=0; i<wrap.size(); ++i) {
    Vec3 a=wrap[i].top, b=wrap[(i+1)%wrap.size()].top;
    int steps=int(std::ceil(length(b-a)/.35f));
    for (int j=0; j<steps; ++j)
      if (!visit(a+(b-a)*(float(j)/steps))) return false;
  }
  return true;
}
} // namespace pearl::signs::parkmarker
