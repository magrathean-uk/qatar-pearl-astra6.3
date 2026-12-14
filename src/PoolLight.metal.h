// Beach Centrale pool water (docs/PoolLight.md). Private to Pearl.metal and
// ParkPool.hpp. Tagged water is Material Water with u = PEARL_POOLLIGHT_U +
// depth and v = PEARL_POOLLIGHT_V + distance to the nearest wall, both in
// metres below and along the flat .045 m surface. The window lies far outside
// world coordinates and every other UV tag, so ordinary water never enters it.
#ifndef PEARL_POOLLIGHT_DATA
#define PEARL_POOLLIGHT_DATA
#define PEARL_POOLLIGHT_U (-20480.0f)
#define PEARL_POOLLIGHT_V 20480.0f
#define PEARL_POOLLIGHT_DEPTH 4.0f   // depth stored in [0,4)
#define PEARL_POOLLIGHT_WALL 8.0f    // wall distance clamped to [0,8]
#define PEARL_POOLLIGHT_COS .745476f // pool frame, PoolSite +41.8 degrees
#define PEARL_POOLLIGHT_SIN .6665325f
// Linear water body colours over the pale floor: shallow, deep and tiled side.
#define PEARL_POOLLIGHT_SHALLOW .34f,.80f,.86f
#define PEARL_POOLLIGHT_DEEP .13f,.55f,.78f
#define PEARL_POOLLIGHT_SIDE .30f,.72f,.80f
#endif

// Scalar core, shared with tests/PoolLightTest.cpp (define PEARL_POOLLIGHT_PORTABLE
// after supplying smoothstep, mix, fract, clamp, abs, sin and floor on float).
#if !defined(PEARL_POOLLIGHT_CORE) && (defined(__METAL_VERSION__) || defined(PEARL_POOLLIGHT_PORTABLE))
#define PEARL_POOLLIGHT_CORE
inline bool poolTagged(float u, float v) {
    return u>=PEARL_POOLLIGHT_U-.25f && u<=PEARL_POOLLIGHT_U+PEARL_POOLLIGHT_DEPTH &&
           v>=PEARL_POOLLIGHT_V-.25f && v<=PEARL_POOLLIGHT_V+PEARL_POOLLIGHT_WALL+.25f;
}
inline float poolDepth(float u) { return clamp(u-PEARL_POOLLIGHT_U,0.f,PEARL_POOLLIGHT_DEPTH); }
inline float poolWall(float v) { return clamp(v-PEARL_POOLLIGHT_V,0.f,PEARL_POOLLIGHT_WALL); }
// Keep detail of a given period until a pixel spans a quarter of it.
inline float poolKeep(float period, float fw) { return 1.f-smoothstep(.12f*period,.3f*period,fw); }
// Grout of the .25 m floor mosaic, 0..1, relaxing to its area mean far away.
inline float poolGrout(float x, float y, float fw) {
    const float cell=.25f, w=.011f, mean=1.f-(1.f-2.f*w/cell)*(1.f-2.f*w/cell);
    float gx=abs(fract(x/cell+.5f)-.5f)*cell, gy=abs(fract(y/cell+.5f)-.5f)*cell;
    float line=1.f-smoothstep(w*.5f,w*1.5f,min(gx,gy));
    return mix(mean,line,poolKeep(cell,fw));
}
// Sun ripples focused on the floor: a thin bright web, zero mean over an area,
// moving with time and flattened to zero once a pixel spans the web.
inline float poolCaustic(float x, float y, float t, float fw) {
    float wx=x+.35f*sin(.9f*y+.7f*t), wy=y+.35f*sin(1.1f*x-.6f*t);
    float s=(sin(2.9f*wx+1.3f*wy+1.1f*t)+sin(-1.7f*wx+2.7f*wy-.9f*t)+sin(-.8f*wx-3.1f*wy+.7f*t))*(1.f/3.f);
    float r=1.f-abs(s), web=r*r*r*r*r*r;
    return (web-.241f)*poolKeep(2.f,fw);
}
// Caustic strength from the sun height: none at dusk, night or a buried sun.
inline float poolSunGain(float sunY) { return smoothstep(.06f,.4f,sunY); }
#endif

#ifdef __METAL_VERSION__
namespace poolLight {
inline bool tagged(float2 uv) { return poolTagged(uv.x,uv.y); }
// Replaces the ordinary Water colour, normal and roughness. Lighting,
// reflection, glint and Fresnel downstream stay the ordinary water ones.
inline void apply(float2 uv, float3 rel, float3 p, float grain, constant ViewData& view,
                  texture2d<float> noise, thread float3& base, thread float3& n, thread float& rough) {
    float depth=poolDepth(uv.x), wall=poolWall(uv.y);
    n=water::normal(rel.xz,view.eyeTime,noise,.65f);   // calmer than open water
    rough=.121f+.033f*grain;                            // the ordinary open-water range
    // Refract the view ray to the floor, so ripples bend the tiles and light.
    float3 ray=normalize(rel), t=refract(ray,n,.752f);
    float2 off=t.xz*(depth/max(-t.y,.25f));
    float2 q=p.xz+off;
    q=float2(q.x*PEARL_POOLLIGHT_COS+q.y*PEARL_POOLLIGHT_SIN,-q.x*PEARL_POOLLIGHT_SIN+q.y*PEARL_POOLLIGHT_COS);
    float fw=length(fwidth(p.xz))*(1.f+depth);
    // Clear water over a pale floor: shallow reads light aqua, deep a warm sky blue.
    float path=depth/max(-t.y,.25f);
    float3 body=mix(float3(PEARL_POOLLIGHT_SHALLOW),float3(PEARL_POOLLIGHT_DEEP),smoothstep(.4f,2.4f,path));
    body=mix(body,base*float3(.95f,1.f,1.02f),.2f);     // keep the surveyed tint and edge aqua
    // Near a wall the refracted ray meets the tiled side instead of the floor.
    float side=smoothstep(wall-.25f,wall+.25f,length(off))*(1.f-smoothstep(0.f,1.5f,wall));
    body=mix(body,float3(PEARL_POOLLIGHT_SIDE),.35f*side);
    body*=1.f-.2f*poolGrout(q.x,q.y,fw)*(1.f-.5f*side);
    float sun=poolSunGain(view.sun.y)*(1.f-.6f*smoothstep(.6f,1.6f,depth));
    body*=1.f+.34f*sun*poolCaustic(q.x,q.y,view.eyeTime.w,fw);
    base=body/max(1.f,max(body.r,max(body.g,body.b)));
}
} // namespace poolLight
#endif
