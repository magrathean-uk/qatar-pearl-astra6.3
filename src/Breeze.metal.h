#define PEARL_BREEZE 1
// Onshore breeze for living foliage, vertex stage only (docs/Breeze.md).
// A/B switch: set the line above to 0 and rebuild; pearlBreeze then returns zero
// for every vertex and the compiler drops the arithmetic.
//
// Dual source: Pearl.metal includes it after metal_stdlib; tests/native-breeze.mm
// includes it in C++ after supplying float2/float3 and the Metal-style helpers it
// uses (sin, sqrt, fract, saturate, smoothstep, dot, length). Keep to that subset.
#pragma once

#define PEARL_BREEZE_MAX  0.08f  // hard cap on displacement length, metres
#define PEARL_BREEZE_NEAR 130.f  // full motion inside this eye distance, metres
#define PEARL_BREEZE_FAR  200.f  // none beyond (8 cm is about half a 1080p pixel there)

// sin of a phase given in cycles. Reducing with fract first keeps the fast-math
// sine accurate for absolute world coordinates and long scene times.
inline float pearlBreezeWave(float cycles) { return sin(6.2831853f*fract(cycles)); }

// Where a vertex sits on its leaf. tip: 0 at the stalk/root, rising to the
// leaf-kind amplitude at the free end. lateral: 0 on the rachis or midrib, 1 at
// the pinna edges of an atlas card.
struct PearlBreezeMask { float tip, lateral; };
inline PearlBreezeMask pearlBreezeMask(float2 uv, float worldY) {
    PearlBreezeMask m{0.f,0.f};
    if (uv.x>=2.f && uv.x<=3.f && uv.y>=0.f && uv.y<=1.f) {
        // Branch atlas (docs/CONTRACT.md): root centred at the bottom edge of the
        // quadrant, tip at its top, cells inset .006 to .494 within each half.
        float lu = uv.x-2.f;
        bool right = lu>=.5f, lower = uv.y>=.5f;
        float bottom = lower ? .994f : .494f;
        float along = saturate((bottom-uv.y)/.488f);
        m.lateral = saturate(fabs(lu-(right ? .75f : .25f))/.244f);
        // date palm frond, ficus and sidra twigs, clipped hedge sprigs
        float kind = right ? (lower ? .35f : .8f) : (lower ? .8f : 1.f);
        m.tip = kind*along*sqrt(along);
    } else if (uv.x>=0.f && uv.x<=1.f && uv.y>=0.f && uv.y<=1.f) {
        // Solid Leaves. Fan palm blades run v .05 at the petiole to .95 at the
        // segment tips. Everything solid below a 3 m crown (clipped hedges, box
        // and cone topiary, shrubs, ground cover) stays still.
        m.tip = .6f*uv.y*uv.y*smoothstep(3.f,6.f,worldY);
    }
    return m;
}

// World-space displacement in metres for one vertex.
//   rel     eye-relative world position after the instance transform
//   eye     absolute eye position (ViewData.eyeTime.xyz)
//   anchor  eye-relative instance translation (plant base, or chunk origin)
//   uv, mat the vertex UV and material; only Leaves (12) moves
//   time    absolute scene time, seconds (ViewData.eyeTime.w)
// A pure function of absolute position, anchor and time: every view and pass
// (main, rear view, water mirror, sun cascades, overhead map) agrees, and a
// paused or exported frame at time t is identical at any frame rate.
inline float3 pearlBreeze(float3 rel, float3 eye, float3 anchor, float2 uv, uint mat, float time) {
#if PEARL_BREEZE
    if (mat!=12u) return float3(0.f);
    float dist2 = dot(rel,rel);
    if (dist2>=PEARL_BREEZE_FAR*PEARL_BREEZE_FAR) return float3(0.f);
    float3 p = rel+eye;
    PearlBreezeMask m = pearlBreezeMask(uv,p.y);
    // Rooted motion: nothing at ground level, rising towards tall crowns.
    float h = saturate((p.y-.2f)/7.f);
    float weight = m.tip*sqrt(h*sqrt(h))*(1.f-smoothstep(PEARL_BREEZE_NEAR,PEARL_BREEZE_FAR,sqrt(dist2)));
    if (weight<=0.f) return float3(0.f);
    // Sea breeze off the Gulf from the north-east, travelling south-west.
    const float wx = -.6603f, wz = .7510f;
    float along = p.x*wx+p.z*wz, across = p.z*wx-p.x*wz;
    // Gust envelope: bands 60 and 130 m long advected downwind at 3.2 m/s,
    // bent across the wind so neighbouring rows meet them at different times.
    float gust = saturate(.5f
        +.25f*pearlBreezeWave(.01671f*along-.05348f*time+.0955f*pearlBreezeWave(.004934f*across))
        +.17f*pearlBreezeWave(.00748f*along-.00350f*across-.02393f*time+.207f)
        +.08f*pearlBreezeWave(.01114f*across+.0334f*time));
    // Each plant keeps its own sway phase from its anchor; a gentle spatial term
    // makes long fronds lag along their length instead of moving rigidly.
    float3 o = anchor+eye;
    float ph = fract(.1031f*o.x+.0787f*o.z)+fract(.0557f*(along+1.3f*across));
    float sway = pearlBreezeWave(.45f*time+ph)*(.35f+.65f*gust);
    float side = pearlBreezeWave(.336f*time+1.7f*ph+.175f);
    // Fine flutter at the pinna edges, phase from the vertex itself.
    float fp = fract(.302f*(p.x*.83f+p.z*.56f)+.366f*p.y)+ph;
    float flutter = (.5f*pearlBreezeWave(1.9f*time+fp)+.5f*pearlBreezeWave(3.1f*time+1.37f*fp+.318f))
                  *(.3f+.7f*sqrt(gust))*(.4f+.6f*m.lateral);
    float down = .032f*gust+.022f*sway, cross = .012f*side;
    float3 d = float3(wx*down-wz*cross, .009f*flutter, wz*down+wx*cross)
             + float3(-wz,0.f,wx)*(.0045f*flutter);
    d = d*weight;
    float len = length(d);
    return len>PEARL_BREEZE_MAX ? d*(PEARL_BREEZE_MAX/len) : d;
#else
    (void)rel; (void)eye; (void)anchor; (void)uv; (void)mat; (void)time;
    return float3(0.f);
#endif
}
