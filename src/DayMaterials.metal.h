#ifndef PEARL_DAY_MATERIALS_METAL_H
#define PEARL_DAY_MATERIALS_METAL_H
// Clear-day material response, prototype tone17e (docs/DayMaterials.md).
// Fitted on 15 paired Qanat shots against the survey stills: brighter, less
// saturated midday canopy with a sunlit wrap, lifted sunlit asphalt, harder
// light on plaster and stone, and paler pavers. Runs inside deferred lighting
// after the recess shelter and before the diffuse sum, so direct (and with it
// the specular term) carries the change.
//
// Both weights shrink with dust and a falling sun but reach zero only at dust 1
// or sun.y <= .04. pearlHazeDust stops at .69 and the low-sun presets stand at
// .137 and .110, so haze keeps 31% of the clear-day response and golden hour
// 26% and 15% of the clear weight. Tuning a gain here moves those looks too.
// Night never gets this far: lighting() returns before it.
// Material ids are the shared G-buffer ids from Pearl.metal; include after them.

struct PearlDayWeights { float midday, clear; };

inline PearlDayWeights pearlDayWeights(float sunY, float dust, float lowSun) {
    float haze = 1.f-dust;
    return {smoothstep(.315f,.725f,sunY)*haze, (1.f-lowSun)*haze};
}

// m: material id; upY: normal.y; shadow: sun visibility after cascades;
// signedNL: dot(n,sun) before clamping (leaves light from both faces).
inline void pearlDayMaterials(thread float3& albedo, thread float3& direct, thread float3& indirect,
                              uint m, float upY, float shadow, float signedNL,
                              float sunY, float dust, float lowSun) {
    PearlDayWeights w=pearlDayWeights(sunY,dust,lowSun);
    if (w.midday<=0.f && w.clear<=0.f) return;
    if (m==Leaves) {
        // Paler, cooler canopy in a high sun; lit faces wrap round the crown,
        // the deep interior keeps a small cool floor.
        float lum=dot(albedo,float3(.27f,.60f,.13f));
        albedo=mix(albedo,float3(lum),.395f*w.midday);
        albedo*=mix(float3(1.f),float3(1.23f,1.12f,1.38f),w.midday);
        direct*=(1.f+1.06f*w.midday)*(1.f+.21f*w.clear);
        indirect*=1.f-.07f*w.clear;
        float wrap=w.midday*shadow*(.35f+.65f*abs(signedNL));
        direct+=wrap*float3(.968f,.998f,.405f);
        indirect+=w.midday*float3(.044f,.041f,.056f);
    } else if (m==Asphalt && upY>.6f) {
        // Sunlit carriageway: lighter, slightly green-grey aggregate.
        albedo*=mix(float3(1.f),float3(1.154f,1.201f,1.164f),mix(w.clear,w.midday,.45f));
        direct*=1.f+.279f*w.clear;
        indirect*=1.f-.035f*w.clear;
    } else if (m==Stucco || m==Stone || m==Concrete) {
        // Harder sun, deeper shade on the walls.
        direct*=1.f+.14f*w.midday;
        indirect*=1.f-.247f*w.midday;
    } else if (m==Pavers) {
        float value=dot(albedo,float3(.3f,.57f,.13f));
        albedo=mix(albedo,float3(value),.51f*w.midday);
    }
}
#endif
