#ifndef PEARL_HAZE_METAL_H
#define PEARL_HAZE_METAL_H
#include <metal_stdlib>
using namespace metal;
// Optional pearl-coloured marine haze (docs/Haze.md). Frame.haze sets
// ViewData.pad0 bit 9. Every helper is guarded by its caller's dust>0 branch,
// so the clear render is bit-for-bit the same code path with the bit off.
constant uint pearlHazeFlag = 1u<<9;
// Dust density. Fitted from the paired Street 201 trial (.69 in daylight
// against Q_0882); kept at about half strength under a low sun so the golden
// deck still reads through a soft, warm veil instead of vanishing.
inline float pearlHazeDust(uint flags, float3 sun) {
    if (!(flags&pearlHazeFlag)) return 0.f;
    float low=1.f-smoothstep(.04f,.33f,sun.y);
    return .69f*mix(1.f,.52f,low);
}
// Sky radiance: a bright pearl veil, slightly darker overhead, replacing the
// clear blue. Under a low sun it takes the warm horizon colour instead.
inline float3 pearlHazeVeil(float3 horizonL, float alt, float amber) {
    float3 day=float3(2.05f,1.96f,1.78f);
    float3 low=horizonL*float3(.92f,.88f,.86f);
    return mix(day,low,amber)*mix(.66f,1.f,exp(-alt*1.9f));
}
// Direct sun loses its blue first; open sky fills the shade (white balance
// fitted with the veil so daylight greys stay neutral on film).
inline float3 pearlHazeSolar(float dust) { return mix(float3(1),float3(.78f,.71f,.655f),dust); }
inline float3 pearlHazeIndirect(float dust) { return mix(float3(1),float3(1.42f,1.388f,1.255f),dust); }
// Luminance-only variants for the cabin, signs and lamps: brighter or
// dimmer light, never a hue shift on the dashboard or legible artwork.
inline float3 pearlHazeNeutral(float3 tint) { return float3(dot(tint,float3(.2126f,.7152f,.0722f))); }
// Optical depth multiplier and path radiance of the suspended dust.
inline float pearlHazeExtinction(float dust) { return 1.f+dust*1.15f; }
constant float3 pearlHazeAir = float3(.703f,.666f,.58f);
// Air for passes without the panorama (rear-view mirrors): the same pearl
// air by day, the warm low-sun air of the main pass at dusk.
inline float3 pearlHazeMirrorAir(float lowSun) {
    return mix(pearlHazeAir,float3(.401f,.309f,.252f),lowSun);
}
#endif
