#pragma once
// Private makeBed markers, read at vertices before interpolation. The solid
// bract has U .1/.9 at the rim and .5 at the tip, so its old V is recoverable.
namespace petalLight {
#ifdef __METAL_VERSION__
constant float redV = -8192.f, yellowV = -16384.f;
#else
inline constexpr float redV = -8192.f, yellowV = -16384.f;
#endif
inline bool tagged(float u, float v) {
    return (v==redV || v==yellowV) && (u==.1f || u==.9f || u==.5f);
}
inline float plainV(float u) { return u==.5f ? .9f : .1f; }

#ifdef __METAL_VERSION__
// Leaves never receive recess coverage. Two spare high bits of their flat
// material code survive RGBA8 exactly, leaving all ten roughness bits intact.
constant uint red = Leaves | 64u, yellow = Leaves | 128u;
constant float dusk = .19f;

// These are the two literal instance tints from boulevardgarden::bloom::tint.
// The same meshes are planted elsewhere with neutral tint. Never infer a
// pigment from a vertex colour, texture sample or shaded pixel.
inline uint code(float v, float3 tint, float sunY, bool night) {
    if (night || sunY<=dusk) return Leaves;
    if (v==redV && all(tint==float3(1.f,.76f,.86f))) return red;
    if (v==yellowV && all(tint==float3(1.03f,1.f,.70f))) return yellow;
    return Leaves;
}

inline void day(thread float3& albedo, thread float3& direct, thread float3& indirect,
                uint pigment, float upY, float shadow, float signedNL, float sunY, float dust, float lowSun) {
    // Clear daylight: gold on red, chrome on yellow. Keep the ordinary leaf
    // transmission, indirect light and the initial .178 mix in lighting().
    float weight=smoothstep(dusk,.36f,sunY)*(1.f-dust);
    float3 a=albedo, d=direct, i=indirect;
    if (pigment==yellow) {
        albedo.b*=.10f;
        direct*=1.38f;
    }
    if (weight>=1.f) return;
    // In the transition only, interpolate from the actual canopy response.
    pearlDayMaterials(a,d,i,Leaves,upY,shadow,signedNL,sunY,dust,lowSun);
    albedo=mix(a,albedo,weight);
    direct=mix(d,direct,weight);
    indirect=mix(i,indirect,weight);
}
#endif
} // namespace petalLight
