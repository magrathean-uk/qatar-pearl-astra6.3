#pragma once
// Lane clearance of the Landscape layer (docs/VergeClear.md). Portable C++20, header only.
// Counters describe the most recent buildLandscape call; they are diagnostics, not placement inputs.
#include <cstddef>
namespace pearl::vergeclear {
constexpr float kLowCanopy = 3.2f;   // foliage and trunks below this height above their base stay out of every carriageway
constexpr float kCoverY = -4.6f;     // underpass::kYCover: a tunnel road below this level runs under its roof
struct Stats {
  size_t tunnelSegs = 0;   // open tunnel approach pieces indexed as carriageway (ramps and walled trench)
  size_t ownWay = 0;       // candidates refused because they stood in another stretch of their own way (bends, loops)
  size_t regisDeck = 0;    // candidates refused on or beside the raised St Regis deck
  size_t regisRing = 0;    // St Regis rings skipped by the generic roundabout planting
  size_t regisLamps = 0;   // generic roadside lamp stations skipped on the graded St Regis ways
  size_t turned = 0, swapped = 0, trimmed = 0;   // canopies fitted by turning, a crown-lifted family or a smaller size
  size_t canopy = 0;       // trees and palms refused because no fit kept low foliage out of a carriageway
};
const Stats& stats();
}  // namespace pearl::vergeclear
