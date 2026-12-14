#ifndef PEARL_MARINE_SKY_METAL_H
#define PEARL_MARINE_SKY_METAL_H
#include <metal_stdlib>
using namespace metal;
// Clear-day sky tone rolloff by solar geometry and ray elevation
// (docs/MarineSky.md, trial blueRim20g fitted to the Qanat and Abraj drives).
// Applied to sky radiance in world directions inside sceneSky, after the
// cirrus wisps and before the sun scattering term, so every consumer of the
// sky (background, haze and horizon taps, mirror and water reflections) sees
// the same radiance. No screen-space work, no texture taps.
//
// Blend weight: clear day only (no marine dust, sun.y above .19), easing out
// over roughness .39 to .89. Zero gives the sky back untouched.
inline float pearlMarineSkyWeight(float clearDay, float rough) {
    return clearDay*(1.f-smoothstep(.39f,.89f,rough));
}
// skyL: sky radiance so far; alt = max(0, ray.y); cosS = dot(ray, sun);
// sunY = sun.y; weight from pearlMarineSkyWeight (> 0).
inline float3 pearlMarineSky(float3 skyL, float alt, float cosS, float sunY, float weight) {
    float facing=smoothstep(.18f,.93f,cosS);
    float highSun=smoothstep(.45f,.705f,sunY);
    // Low band: a fixed rim tone rising with elevation, keeping the image
    // sky's own contrast against the plain gradient it was built on.
    float reach=1.f-exp(-alt*28.f);
    float3 low=float3(.209f,.344f,.357f)+float3(.056f,.126f,.24f)*reach+facing*float3(.018f,-.056f,.075f);
    float fall=exp(-alt*11.8f);
    float3 base=float3(2.18f,2.17f,2.743f)*fall+float3(.27f,.47f,.835f)*(1.f-fall);
    float3 contrast=clamp(skyL/base,.35f,1.76f)-1.f;
    float3 slope=low*(1.f+.359f*contrast);
    // Upper band: the sky scaled, bluer and darker away from a high sun.
    float3 mid=mix(float3(1.12f,1.117f,1.161f),float3(.58f,.512f,1.2f),facing);
    float3 top=mix(mid,float3(.404f,.521f,.805f),(1.f-facing)*highSun*smoothstep(.327f,.501f,alt));
    float3 corrected=mix(slope,skyL*top,smoothstep(.131f,.244f,alt));
    return mix(skyL,corrected,weight);
}
#endif
