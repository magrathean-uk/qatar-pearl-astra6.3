#pragma once
#include "Motion.hpp"

namespace pearl::parking {

// Motion also links without the vehicle meshes. Keep the three dimensions it
// needs here, checked against vehicles::wheelCentre for every style in the test.
struct RunningGear { float frontOverhang, wheelbase, tyreWidth; };
inline constexpr RunningGear gear[kCarStyles] = {
    {1.f, 2.82f, .215f}, {.97f, 2.85f, .265f}, {1.05f, 3.2f, .205f}, {.88f, 2.6f, .205f},
    {1.f, 3.f, .275f}, {.78f, 2.45f, .185f}, {1.f, 3.2f, .255f}, {1.f, 2.95f, .235f}
};

inline Vec3 patch(uint32_t style, int wheel) {
    auto d = carDims(style);
    auto g = gear[style % kCarStyles];
    float x = .5f * (d.width - g.tyreWidth) + .012f;
    float z = g.frontOverhang - .5f * d.length;
    return {wheel & 1 ? x : -x, 0, wheel & 2 ? z + g.wheelbase : z};
}

} // namespace pearl::parking
