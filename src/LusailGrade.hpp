#pragma once
// Vertical controls for the mainland approach. Distances are plan metres
// along each way, in map order. See docs/LusailGrade.md.
#include <algorithm>
#include <cstdint>

namespace pearl::lusail {
inline constexpr int64_t flyApproach = 321137033, flyRamp = 479805773, flyDeck = 321101060;
inline constexpr int64_t firstApproach = 859080704, firstIn = 321115330,
    firstOut = 321130354, firstExit = 321115331, loopOut = 321115333, loop = 321137034;
inline constexpr int64_t eastBore = 321115328, eastExit = 321115329,
    trunkIn = 1029847476, trunkOut = 321130348;
inline constexpr int64_t southIn = 26137569, southMain = 618291785, southSlip = 26137567,
    mainExit = 1305713648, slipExit = 1033926120, northMain = 26137568,
    northLocal = 618291775, northSlip = 944199539, northOut = 618291772;
inline constexpr int64_t feeder = 547965032, entry = 1030203800, bore = 563391869, mouth = 563391868;
inline constexpr float trunkSpan = 54.f, trunkHeight = 2.9f, boxForkLength = 77.f;

// End the common slab where both cross-sections fit and there is room for
// a wall between them. The south slip has travelled further at that line.
struct Fork {
  int64_t stem, main, slip;
  float mainCut, slipCut;
  constexpr float cut(int64_t id) const {
    return id == stem ? 8.f : id == main ? mainCut : id == slip ? slipCut : 0;
  }
};
inline constexpr Fork forks[] = {
    {firstIn,firstOut,loopOut,boxForkLength,boxForkLength},
    {southIn,southMain,southSlip,76,77.25f},
    {northOut,northLocal,northSlip,39,39}
};

// Continue the open cuts on land until the ramp actually meets the ground.
// Terrain and the road builder must agree on which strips need cutting.
inline bool approachCut(int64_t id) {
  return id == firstApproach || id == firstExit || id == loop ||
         id == eastExit || id == entry || id == mouth;
}
inline bool graded(int64_t id) {
  switch (id) {
    case flyApproach: case flyRamp: case flyDeck: case trunkIn: case trunkOut:
    case firstIn: case firstOut: case loopOut: case eastBore: case bore:
    case southIn: case southMain: case southSlip: case mainExit: case slipExit:
    case northMain: case northLocal: case northSlip: case northOut: return true;
    default: return approachCut(id);
  }
}

// A constant grade between two parabolic transitions. The derivative is
// continuous at all four joins, including the level landings.
inline float rise(float s, float run, float easing) {
  float d = std::clamp(s, 0.f, run);
  if (d < easing) return .5f*d*d/(easing*(run-easing));
  if (d > run-easing) return 1.f-.5f*(run-d)*(run-d)/(easing*(run-easing));
  return (d-.5f*easing)/(run-easing);
}

inline float height(int64_t id, float s, float len) {
  constexpr float over = 9.5f, below = -6.f, canal = 2.1f, landing = -4.55f;
  constexpr float east = -4.9f;
  switch (id) {
    // Reach full height before the skew crossing on the western ramp.
    // There is no far abutment inside the map.
    case flyApproach: return over*rise(s-len+130,190,48);
    case flyRamp: return over*rise(s+130,190,48);
    case flyDeck: return over;

    // The westbound First Street fork is inside the box. Both exits
    // stay level until they have cleared one another under the flyover.
    case firstApproach: return below*rise(s-len+148,148,48);
    case firstIn: case firstOut: case loopOut: return below;
    case firstExit: return below*(1-rise(s-40,148,48));
    // Share the second crossing between a raised trunk road and the
    // shorter eastbound cut. The clipped trunk is already on the raised
    // landing. The loop reaches that level before the two edges overlap.
    case loop: return below*(1-rise(s-40,148,48)) + trunkHeight*rise(s-len+128,66,22);
    case trunkIn: return trunkHeight;
    case trunkOut: return trunkHeight*(1-rise(s-trunkSpan,90,32));
    // The final 18 m of the box and the 66.73 m exit share one climb.
    case eastBore: return east*(rise(s,88,13)-rise(s-len+18,84.73f,16));
    case eastExit: return east*(1-rise(s+18,len+18,16));

    // The two forks sit on the canal span. The southbound taper finishes
    // on land. Northbound through traffic has a separate uninterrupted deck.
    case southIn: return canal*rise(s,68,26);
    case southMain: case southSlip: return canal*(1-rise(s-len+16,62,24));
    case mainExit: case slipExit: return canal*(1-rise(s+16,62,24));
    case northMain: return canal*std::min(rise(s,62,24),rise(len-s,68,26));
    case northLocal: case northSlip: return canal*rise(s,62,24);
    case northOut: return canal*rise(len-s,68,26);

    // Get under the parallel approach before its near edge crosses the
    // right lane. A level landing under the skew crossing precedes the
    // final climb. Return to street level just before the Pearl gantry.
    case entry: return below*rise(s-len+65,148,48);
    case bore: return below*rise(s+65,148,48) + (landing-below)*rise(s-len+96,76,28)
                    - landing*rise(s-len+8,94,17);
    case mouth: return landing*(1-rise(s+8,94,17));
    default: return 0;
  }
}
} // namespace pearl::lusail
