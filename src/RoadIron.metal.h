// Cast iron road covers: kerb slot grates, lane manholes and footway hatches
// (docs/RoadIron.md). Private to Pearl.metal and Roads.cpp (via RoadIron.hpp).
//
// The first block is plain preprocessor data shared by C++ and Metal. Tagged
// iron is Material Metal with u = PEARL_ROADIRON_U + x and
// v = PEARL_ROADIRON_V - PEARL_ROADIRON_STEP*class + y, where (x, y) are the
// cover's local metres about its centre: x across the frame (lateral), y along
// it (forward, on the grade). Classes 1 grate (.42 x .90), 2 manhole (14-gon,
// radius .33), 3 footway hatch (.60 square). The window lies outside the
// island's world coordinates (flatPoly UVs) and every other Metal tag.
// Tagged iron writes roughness 1 into the 10-bit G-buffer. Codes at or above
// PEARL_ROADIRON_BAND_CODE (1017..1023 of 1023) are reserved for it: no other
// Metal writes above .57, so develop() and lighting() recognise iron by
// material plus band and never give it a screen, probe or sky mirror.
#ifndef PEARL_ROADIRON_DATA
#define PEARL_ROADIRON_DATA
#define PEARL_ROADIRON_U 6144.0f
#define PEARL_ROADIRON_V (-6144.0f)
#define PEARL_ROADIRON_STEP 8.0f
#define PEARL_ROADIRON_BAND_CODE 1017.0f
#define PEARL_ROADIRON_GRATE 1u
#define PEARL_ROADIRON_MANHOLE 2u
#define PEARL_ROADIRON_HATCH 3u
#endif

// Portable pattern (Metal, or C++ that defines PEARL_ROADIRON_PORTABLE after
// supplying smoothstep, mix, fract, clamp, abs, max, sqrt and floor on float
// plus "uint"; tests/RoadIronTest.cpp does). Scalars only, local metres in, so a
// portable test checks the very arithmetic the shader runs.
#if !defined(PEARL_ROADIRON_PATTERN) && (defined(__METAL_VERSION__) || defined(PEARL_ROADIRON_PORTABLE))
#define PEARL_ROADIRON_PATTERN
struct RoadIronPattern {
    float height;   // metres, relief about the casting face
    float tone;     // albedo scale about the patina
    float recess;   // 0..1 where grime and sand settle (groove, slot floor, keyholes)
    float raised;   // 0..1 raised, traffic-worn tops
};
// Fade detail of a given size to its mean once a pixel spans a fifth of it.
inline float roadIronKeep(float size, float fw) {
    return 1.f-smoothstep(.2f*size,.55f*size,fw);
}
// 1 inside d<0, filtered over w.
inline float roadIronIn(float d, float w) {
    return 1.f-smoothstep(-w,w,d);
}
// Periodic pulse of a given width and period centred on t=0, box-filtered
// exactly over the footprint w by its running integral: sharp up close, its
// duty cycle once the footprint spans a period (no moire, no shimmer).
inline float roadIronPulseIntegral(float t, float duty) {
    return floor(t)*duty+min(fract(t),duty);
}
inline float roadIronPulse(float t, float period, float width, float w, float fw) {
    float duty=width/period;
    float f=max(max(fw,.5f*w),.0015f)/period;
    float c=t/period+.5f*duty;
    float filtered=(roadIronPulseIntegral(c+.5f*f,duty)-roadIronPulseIntegral(c-.5f*f,duty))/f;
    return mix(duty,filtered,roadIronKeep(4.f*period,fw));
}
inline RoadIronPattern roadIronPattern(float x, float y, uint cls, float fw) {
    RoadIronPattern o={0.f,1.f,0.f,0.f};
    float w=max(.75f*fw,.0015f);
    float ax=abs(x), ay=abs(y);
    float keepFine=roadIronKeep(.03f,fw), keepMid=roadIronKeep(.09f,fw);
    if (cls==PEARL_ROADIRON_GRATE) {
        // Kerb gully grate: cast frame, seat groove, a spine and one cross rib,
        // slim transverse drainage slots. Slots read as dark voids up close and
        // as a darker mean field at distance.
        float d=max(ax-.21f,ay-.45f);
        float groove=roadIronIn(abs(d+.036f)-.003f,w)*keepFine;
        float inner=roadIronIn(d+.043f,w);
        float span=(1.f-roadIronIn(ax-.037f,w))*roadIronIn(ax-.158f,w)*(1.f-roadIronIn(ay-.036f,w))*inner;
        float slot=span*roadIronPulse(y+.031f,.062f,.026f,w,fw);
        float rib=(1.f-span)*inner;
        o.height=-.028f*slot-.004f*groove+.002f*rib*keepMid;
        o.tone=mix(1.08f,1.f,inner)*(1.f-.64f*slot)*(1.f-.36f*groove)*(1.f+.07f*rib*keepMid);
        o.recess=max(slot*.85f,groove);
        o.raised=(1.f-inner)*.6f+rib*.8f*keepMid;
    } else if (cls==PEARL_ROADIRON_MANHOLE) {
        // Round lid inscribed in the 14-sided seat: frame ring, seat groove,
        // two cross ribs, a ring rib, a restrained diamond stud field and
        // two lifting keyholes.
        float r=sqrt(x*x+y*y);
        float lid=roadIronIn(r-.279f,w);
        float groove=roadIronIn(abs(r-.283f)-.0035f,w)*keepFine;
        float cross=max(roadIronIn(ax-.011f,w),roadIronIn(ay-.011f,w))*roadIronIn(r-.262f,w);
        float ring=roadIronIn(abs(r-.15f)-.007f,w);
        float u=(x+y)*.70711f, v=(x-y)*.70711f;
        float stud=roadIronPulse(u,.045f,.022f,w,fw)*roadIronPulse(v,.045f,.022f,w,fw)*lid*(1.f-max(cross,ring));
        float key=roadIronIn(max(abs(ax-.2f)-.025f,ay-.008f),w)*keepFine;
        float rib=max(cross,ring)*lid;
        o.height=-.005f*groove-.012f*key+(.0025f*rib+.0014f*stud)*keepMid;
        o.tone=(1.f+.06f*(1.f-lid))*(1.f-.34f*groove)*(1.f-.5f*key)*(1.f+.08f*rib*keepMid+.05f*stud);
        o.recess=max(groove,key);
        o.raised=max(rib*keepMid,stud*.7f)+(1.f-lid)*.4f;
    } else {
        // Footway hatch: frame, seat groove, inset rows of short raised bars
        // in a staggered chequer and two lifting eyes.
        float d=max(ax,ay)-.30f;
        float lid=roadIronIn(d+.03f,w);
        float groove=roadIronIn(abs(d+.033f)-.0028f,w)*keepFine;
        float field=roadIronIn(max(ax,ay)-.255f,w);
        float row=floor(y/.032f+.5f);
        float bar=roadIronPulse(y,.032f,.012f,w,fw)*roadIronPulse(x+.055f*fract(row*.5f),.11f,.085f,w,fw)*field;
        float eye=roadIronIn(max(ax-.02f,abs(ay-.225f)-.007f),w)*keepFine;
        bar*=1.f-eye;
        o.height=-.004f*groove-.01f*eye+.0016f*bar*keepMid;
        o.tone=(1.f+.05f*(1.f-lid))*(1.f-.3f*groove)*(1.f-.45f*eye)*(1.f+.06f*bar);
        o.recess=max(groove,eye)+.25f*(1.f-bar)*field*keepMid;
        o.raised=bar*.8f+(1.f-lid)*.5f;
    }
    o.recess=clamp(o.recess,0.f,1.f);
    o.raised=clamp(o.raised,0.f,1.f);
    return o;
}
#endif

#ifdef __METAL_VERSION__
namespace roadIron {
constant float bandLow=(PEARL_ROADIRON_BAND_CODE-.5f)/1023.f;
inline uint classOf(float2 uv) {
    if (abs(uv.x-PEARL_ROADIRON_U)>=1.f) return 0u;
    float k=(PEARL_ROADIRON_V-uv.y)/PEARL_ROADIRON_STEP;
    float c=round(k);
    return (c>=1.f && c<=3.f && abs(k-c)<.125f) ? uint(c) : 0u;
}
inline bool tagged(float2 uv) { return classOf(uv)!=0u; }
// G-buffer roughness of a Metal pixel lies in the reserved iron band.
inline bool band(float rough) { return rough>=bandLow; }
// Day diffuse share in lighting() (ordinary Metal keeps .29 and a mirror),
// with the same sun-neutral cool balance the asphalt takes, and a sun
// highlight weight near the asphalt's (.09) rather than polished Metal's .92.
constant float3 dayAlbedo=float3(.89f,.925f,1.f);
constant float sunGuard=.12f;
struct Surface { float3 base, n; float rough; };
inline Surface surface(float2 uv, float3 tint, float3 world, float3 n, float3 eye,
                       texture2d<float> noise, sampler s, float4 coarse) {
    uint cls=classOf(uv);
    float2 q=float2(uv.x-PEARL_ROADIRON_U,uv.y-(PEARL_ROADIRON_V-PEARL_ROADIRON_STEP*float(cls)));
    float2 g=fwidth(q);
    float fw=max(max(g.x,g.y),1.e-5f);
    RoadIronPattern pat=roadIronPattern(q.x,q.y,cls,fw);
    // Dry cast iron: brown-black patina, lighter where tyres and feet polish
    // the raised tops, pale Gulf sand settling in grooves and slot floors.
    float3 patina=float3(.0152f,.0146f,.0141f);
    float3 worn=float3(.032f,.0315f,.031f);
    float3 sand=float3(.15f,.132f,.11f);
    float ref=cls==1u ? .0100f : (cls==2u ? .0243f : .2346f);
    float lum=dot(tint,float3(.2126f,.7152f,.0722f));
    float lift=(cls==1u ? 1.f : (cls==2u ? 1.1f : 1.35f))*clamp(lum/ref,.75f,1.3f);
    float4 grain=noise.sample(s,q*6.3f+float2(cls)*.37f+world.xz*.011f);
    float stipple=(grain.g-.5f)*.18f*roadIronKeep(.016f,fw);
    float patch=grain.a-.5f;
    float variation=1.f+.16f*(coarse.r-.5f);
    float3 c=mix(patina,worn,pat.raised*saturate(.45f+patch*1.2f))*lift*pat.tone*(1.f+stipple)*variation;
    float dusty=(cls==1u ? .25f : (cls==2u ? .1f : .3f))*pat.recess*saturate(.55f+patch);
    // Sand takes the casting's own shading: slot floors and keyholes stay dark voids.
    c=mix(c,sand*(cls==3u ? .42f : .26f)*pat.tone,dusty);
    // Relief by surface gradient. Already footprint-filtered; further faded
    // with distance so far covers lie flat.
    float h=pat.height*(1.f-smoothstep(9.f,32.f,length(eye)));
    float3 dx=dfdx(eye), dy=dfdy(eye);
    float hx=dfdx(h), hy=dfdy(h);
    float3 r1=cross(dy,n), r2=cross(n,dx);
    float det=dot(dx,r1);
    float3 bumped=n;
    if (abs(det)>1.e-14f) {
        float3 grad=sign(det)*(hx*r1+hy*r2);
        bumped=normalize(abs(det)*n-.7f*grad);
        if (dot(bumped,n)<.6f) bumped=normalize(n+bumped);
    }
    return {c,bumped,1.f};
}
} // namespace roadIron
#endif
