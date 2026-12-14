#pragma once
// Via Marsa Arabia Way. Both lane centrelines share this transverse datum.
#include "Pearl.hpp"

namespace pearl::marsa_span {
inline constexpr int64_t inbound = 618658227, outbound = 135192368;
inline constexpr Vec3 origin{-929.09f,0,-29.49f}, axis{.9490925f,0,.3149975f}, across{-axis.z,0,axis.x};
inline constexpr float edge = 5.42f, divider = .39f, walkY = .14f, end = 188.6f;
inline constexpr float nose=9.f, tail=185.9f; // the first nine metres are flush across the two lanes
inline float station(Vec3 p) { return dot(p-origin,axis); }
inline float lateral(Vec3 p) { return dot(p-origin,across); }

// Surveyed height above the two level landings. Average the grades on
// either side of each sample, with a horizontal tangent at each extremum.
struct Level { float s, h; };
inline constexpr Level profile[] = {
    {0,0}, {39,0}, {42,.041f}, {48.58f,.231f}, {54.87f,.558f},
    {61.29f,1.029f}, {67.77f,1.526f}, {73.96f,2.004f}, {79.685f,2.434f},
    {85.31f,2.663f}, {91.05f,2.73f}, {96.89f,2.597f}, {102.97f,2.294f},
    {109.6f,1.777f}, {116.44f,1.237f}, {124.07f,.627f}, {131.81f,.126f},
    {139.45f,0}, {188.7f,0}
};
inline float tangent(int i) {
    auto a=profile[i-1], b=profile[i], c=profile[i+1];
    float l=(b.h-a.h)/(b.s-a.s), r=(c.h-b.h)/(c.s-b.s);
    return l*r>0 ? (l+r)*.5f : 0;
}
inline float height(float s) {
    if (s<=39 || s>=139.45f) return 0;
    int i=1;
    while (s>profile[i+1].s) ++i;
    auto a=profile[i], b=profile[i+1];
    float d=b.s-a.s, t=(s-a.s)/d, u=1-t;
    return a.h + (b.h-a.h)*t*t*(3-2*t) + d*t*u*(u*tangent(i)-t*tangent(i+1));
}
inline Vec3 point(float s,float offset,float lift=0) {
    return origin+axis*s+across*offset+Vec3{0,height(s)+lift,0};
}
} // namespace pearl::marsa_span
