#ifndef PEARL_BLUE_SKY_METAL_H
#define PEARL_BLUE_SKY_METAL_H
#include <metal_stdlib>
using namespace metal;
// Optional cloudless Gulf daylight (docs/BlueSky.md): Frame.blueSky, key B or
// --blue-sky, carried in ViewData.pad0 bit 12. Applied inside sceneSky after
// the marine rolloff and before scattering, so the sky, windows, water,
// mirrors and road reflections all read the same radiance. It rides on the
// existing clear-day gate: zero under marine haze (H), at night (sceneSky
// returns earlier) and for a low sun, and the fallback sky never reaches it.
// No textures, no CPU state. Fit "breeze" (lowbeam19/blueFlight22) against
// the levelled boulevardRoll22 survey frames.
constant uint pearlBlueSkyFlag = 1u<<12;
inline float pearlBlueSkyWeight(uint flags, float clearDay) {
    return (flags&pearlBlueSkyFlag) ? clearDay : 0.f;
}
// alt = max(0, ray.y), cosS = clamped dot(ray, sun). Operation for operation
// the measured breeze patch, with its clearDay replaced by weight.
inline float3 pearlBlueSky(float3 skyL, float alt, float cosS, float weight) {
    float level=smoothstep(.042f,.133f,alt);
    float3 basic=float3(.012f,.125f,.625f)
       +float3(1.52f,2.f,2.50f)*exp(-max(.077f,alt)*float3(8.078f,4.227f,5.026f));
    basic.z+=2.517f*(1.f-smoothstep(.204f,.609f,alt));
    float3 clear=(1.f+clamp(cosS,-.80f,.54f)*float3(.85f,.728f,.464f))*basic;
    float3 next=mix(float3(.71f,1.32f,2.12f),clear*float3(.745f,.867f,.921f),level);
    return mix(skyL,next,weight*.988f);
}
#endif
