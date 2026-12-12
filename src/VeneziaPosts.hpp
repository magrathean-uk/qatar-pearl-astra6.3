#pragma once
// Contact data for the twin lion piers at the mouth of Corso Venezia off Street 201 (docs/VeneziaLions.md).
// Portable, header only, depends only on Pearl.hpp. The core registers the two tall piers as round obstacles.
#include "Pearl.hpp"
#include <array>
#include <cmath>
#include <cstdint>

namespace pearl::venezia {
// Corso Venezia (Street 213) and its two one-way slips into Street 201.
inline constexpr int64_t kCorso = 256498978, kSlipEast = 1029062025, kSlipNorth = 1029062026;
// Mapped node where the Corso splits into the slips; the piers stand either side of it.
inline constexpr Vec3 kMouth{-302.14f, 0.f, -965.29f};

// Base centres of the two tall piers on the local grade (TerrainField height -0.105 at both).
// Triangulated from eight calibrated drive 01 frames: near pier first, then far pier.
inline constexpr std::array<Vec3, 2> posts{{{-305.12f, -0.105f, -956.62f}, {-292.32f, -0.105f, -972.11f}}};
// Collision radius of each tall pier: 1.55 m shaft (inscribed 0.775), 1.75 m plinth (inscribed 0.875,
// circumscribed 1.24). 1.0 keeps the car off the plinth faces without a phantom wall at the corners.
inline constexpr float postRadius = 1.0f;
// Lower stone pillars standing outboard of each tall pier past the folded gate leaf (optional, off every route).
inline constexpr std::array<Vec3, 2> lowPiers{{{-307.86f, -0.105f, -953.31f}, {-289.58f, -0.105f, -975.42f}}};
inline constexpr float lowPierRadius = 0.65f;

// True only for the real map: the Corso ends at the mapped mouth node and both slips are present.
inline bool present(const MapData& map) {
  bool corso = false, east = false, north = false;
  for (const Way& w : map.ways) {
    if (w.pts.size() < 2) continue;
    auto near = [](Vec3 p) { return std::hypot(p.x - kMouth.x, p.z - kMouth.z) < 1.0f; };
    if (w.id == kCorso) corso = near(w.pts.back());
    else if (w.id == kSlipEast) east = near(w.pts.back());
    else if (w.id == kSlipNorth) north = near(w.pts.front());
  }
  return corso && east && north;
}
}  // namespace pearl::venezia
