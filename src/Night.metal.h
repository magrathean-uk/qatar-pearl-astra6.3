#pragma once
#include "NightTypes.h"
#include "RegisGlow.metal.h"
#include "PaneFilter.metal.h"

// Private to Pearl.metal. All inputs to the light grid are absolute metres.
// The sky, geometry, reflected waterfront and rear views share one exposure.
namespace night {
constant uint flag = 1u << 10;
static_assert(sizeof(NightGrid)==32 && sizeof(NightEmitter)==32 &&
              sizeof(NightRange)==8 && sizeof(RenderUInt)==4, "night light ABI");

struct Lights {
    NightGrid grid;
    device const NightEmitter* emitters;
    device const NightRange* ranges;
    device const uint* indices;

    NightRange cell(float3 world) const {
        float2 q = floor((world.xz-grid.origin.xy)*grid.origin.z);
        if (any(q<0) || any(q>=float2(grid.width,grid.height))) return {0,0};
        return ranges[uint(q.y)*grid.width+uint(q.x)];
    }
    NightEmitter lamp(uint k) const { return emitters[indices[k]]; }
};

// Low city light towards Doha and Lusail, much less over the open Gulf.
// No frame time, photographic sky, solar aureole or screen-space noise.
inline float3 horizonGlow(float3 ray) {
    float west = saturate(.52f-.48f*ray.x);
    float port = sq(saturate(dot(ray.xz,float2(-.67f,.74f))));
    return mix(float3(.018f,.021f,.035f),float3(.042f,.035f,.044f),west)
         + float3(.021f,.013f,.006f)*port;
}
inline float3 sky(float3 ray) {
    float y = max(ray.y,0.f);
    float3 dome = float3(.0025f,.0041f,.011f)+float3(.005f,.007f,.012f)*exp(-3.8f*y);
    return mix(dome,horizonGlow(ray),exp(-9.1f*y));
}
inline float3 air(float3 light, float3 ray, float distance, uint flags) {
    float density = (flags&pearlHazeFlag) ? .00089f : .00048f;
    float tau = density*max(0.f,distance-8.f)*(.73f+.27f*exp(-9.f*abs(ray.y)));
    float3 veil = mix(horizonGlow(ray),sky(ray),smoothstep(.015f,.36f,ray.y));
    return mix(veil,light,exp(-tau));
}
inline float3 develop(float3 radiance) {
    // Lift the darkest road texture gently. The shoulder keeps the tungsten
    // core warm and leaves bright paving well below display white.
    float3 x = max(radiance,float3(0));
    return x*(1.65f*x+.52f)/(x*(1.65f*x+1.12f)+.58f);
}

// Geo's rectangular panels share the first index of both triangles. Select
// the room from that world corner, before projection. The same window stays
// occupied in the rear view and in the clipped water pass. Exclude tagged
// cabins, low objects, shiny lamp covers and moving geometry.
inline uint paneKey(uint flags, uint m, float3 p, float3 n, float2 uv, float3 tint, float fixed) {
    if (!(flags&flag) || fixed<.5f || (m!=Facade && m!=Glass)) return 0;
    if (m==Glass && (uv.x>=1024 || abs(n.y)>.22f || p.y<3.15f ||
                     tint.g<.024f || tint.g>.49f)) return 0;
    if (m==Glass && regisGlow::lobbyGlass(p,n)) return 0;
    int3 a = int3(floor(p*2.f+.371f));
    return 1u | (uint(a.x)*0x8da6b343u ^ uint(a.z)*0xd8163841u ^ uint(a.y)*0xcb1ab31fu);
}

// Lit glass uses bit 5 of the material code (neither glass code is a recess
// receiver). Pack linear radiance / 2 into RGB to keep display detail in the
// existing sRGB G-buffer. Closed rooms keep their ordinary glass reflection.
constant uint litPane = 1u << 5;
inline bool window(uint key, uint m, float2 uv, uint shop, thread float3& base) {
    if (!key) return false;
    bool atlas = m==Facade;
    if (shop || (atlas && uv.y>=.5f && uv.y<=1.f)) {
        float3 c = base*(shop ? 4.1f : 1.86f);
        base = (c/(1.f+.54f*c)+float3(.013f,.009f,.006f))*float3(.61f,.561f,.495f);
        return true;
    }

    // Broad far-LOD glass strips span several rooms and sometimes floors.
    // Their UVs are metres from the lower corner. Only replace rooms with
    // clusters when both the bays and the storeys are losing resolution.
    float2 bay = atlas ? uv*2.f : uv/float2(3.92f,3.48f);
    int2 cell = atlas ? int2(0) : int2(floor(bay));
    float2 pix = fwidth(bay);
    float2 f = fract(bay);
    int2 seed = int2(key&65535u,key>>16);
    bool office = !atlas && ((key>>5)&3u)==0u;
    float wide = max(pix.x,pix.y);
    // Fade in pixels per bay so that coverage settles before the last
    // few pixels of a bright room cross a divider.
    float blend = atlas ? 0.f : 1.f-smoothstep(4.f,12.5f,1.f/max(wide,.001f));
    float far = atlas ? smoothstep(.57f,1.65f,wide) : smoothstep(.85f,1.65f,min(pix.x,pix.y));
    float3 light = 0;
    if (blend<1.f) {
        // Keep near glass and the photographed folds and blinds unchanged.
        paneFilter::Room unit = paneFilter::room(seed+cell,office);
        if (unit.strength==0 && far==0 && blend==0) return false;
        float2 edge = min(f,1-f);
        float2 frame = smoothstep(float2(.017f)-pix*.45f,float2(.073f)+pix*.45f,edge);
        float shade = .36f+.64f*frame.x*frame.y;
        float3 room = atlas ? .084f+base*1.21f :
            (.4f+.53f*base)*(.58f+.44f*f.y+.51f*smoothstep(.73f,.83f,f.y));
        light = room*unit.tint*(unit.strength*shade*.64f);
    }
    if (blend>0 && far<1.f) {
        float3 filtered = paneFilter::filter(seed,cell,office,f,pix);
        light = mix(light,(.4f+.53f*base)*(.64f*filtered),blend);
        if (far==0 && !any(light>0)) return false;
    }
    if (far>0) {
        // At the opposite shore, filter clusters instead of single rooms.
        // Their positions belong to the actual strips of tower glass. Never
        // scatter lights over the sky, a foreground silhouette or open sea.
        float2 block = bay/float2(4,3);
        float2 span = max(pix/float2(4,3),float2(.001f));
        float2 random = hashGrid(seed+int2(floor(block)),65536);
        float2 delta = abs(fract(block)-(.28f+.44f*random));
        float2 pin = saturate(.5f+(.16f-delta)/span)*saturate(.32f/span);
        float3 distant = mix(float3(1,.63f,.31f),float3(.62f,.84f,1),step(.79f,random.x));
        float power = .009f+(.17f+.39f*random.y)*pin.x*pin.y;
        light = mix(light,distant*power,far);
    }
    base = light;
    return true;
}

// Smoothly extinguish each light at its measured horizontal limit. The
// finite source size also bounds close receivers such as the post itself.
inline float attenuation(NightEmitter e, float3 d, float horizontal2) {
    float h = e.energy.w;
    float fade = saturate(1.f-horizontal2/sq(e.centre.w));
    float down = smoothstep(-.81f*h,.21f*h,d.y);
    return sq(fade)*(.075f+.925f*down)/(dot(d,d)+.145f*h*h);
}
inline float3 colour(NightEmitter e) {
    // A minority of the taller fittings have a cooler white lamp. Preserve
    // the surveyed colour ratios and flux as the basis of both treatments.
    float2 variation = hashGrid(int2(floor(e.centre.xz*2.f)),65536);
    bool white = e.energy.w>5.6f && variation.x<.19f;
    float3 tint = white ? float3(.76f,1.f,1.81f) : float3(1.f,.84f,.64f);
    return e.energy.rgb*tint*(1.36f+.32f*variation.y);
}

struct KeyLight { float3 direction; float share; };
// Pick one shadow ray at half resolution. Its effect tends to zero as the
// other light sources take over. No per-light shadow maps or CPU selections.
inline KeyLight dominant(thread const Lights& lights, float3 world, float3 n) {
    NightRange range = lights.cell(world);
    float total=.0001f, best=0;
    float3 delta=0;
    for (uint k=0;k<range.count;++k) {
        NightEmitter e=lights.lamp(range.first+k);
        float3 d=e.centre.xyz-world;
        float r2=dot(d.xz,d.xz);
        if (r2>=sq(e.centre.w) || d.y<.05f) continue;
        float weight=e.energy.x*attenuation(e,d,r2)*saturate(dot(n,safeUnit(d)));
        if (weight>best) { best=weight; delta=d; }
        total+=weight;
    }
    return {delta,best/total};
}

// March the local overhead height field towards the lamp. Only count the
// lower part of the ray so a lantern never casts its own circular shadow.
// Thin cover above a fixture has little bearing on a path underneath it.
inline float shadow(KeyLight key, float3 p, float3 n, constant ViewData& v, depth2d<float> overhead) {
    if (key.share<=0 || n.y<.46f) return 1;
    constant SunMap& s=v.cascades[Overhead];
    float3 q=inLight(p+n*.045f,s);
    float3 d=key.direction;
    float3 step=float3(dot(s.u.xyz,d),dot(s.v.xyz,d),dot(s.z.xyz,d));
    float run=length(d.xz);
    // End short of the fitting. The height field includes the metal shade
    // above its bulb and would project that shade back onto the pavement.
    if (run<=.42f) return 1;
    float span=min(.77f,min(5.6f,run-.42f)/run);
    float blocked=0;
    for (int j=0;j<9;++j) {
        float t=span*sq((float(j)+1.f)/9.f);
        float3 at=q+step*t;
        float edge=max(abs(at.x),abs(at.y));
        if (edge>=1) break;
        float h=(at.z-overhead.sample(bilinear,at.xy*float2(.5f,-.5f)+.5f))*s.size.w;
        float cover=smoothstep(.055f,.18f+.21f*t,h);
        cover*=1.f-smoothstep(.1f,2.7f,h-(1-t)*d.y);
        blocked=max(blocked,cover*(1.f-smoothstep(.76f,.99f,edge)));
    }
    return 1-.77f*blocked*key.share*smoothstep(.46f,.79f,n.y);
}

struct Pool { float3 diffuse, glint, cover; };
inline Pool pools(thread const Lights& lights, float3 world, float3 n, float3 eye,
                  uint m, float rough, float3 base) {
    Pool out={0,0,0};
    NightRange range=lights.cell(world);
    bool paved=m==Asphalt || m==Pavers || m==Tile || m==Stone || m==RoadMark;
    bool glossy=m==Paint || m==Glass || m==Chrome || m==Metal || m==Water || m==Facade;
    float gloss=paved ? (m==Asphalt ? .14f : .23f) : (m==Water ? 1.33f : .68f);
    float width=paved ? mix(.018f,.077f,rough) : .0026f+.09f*rough*rough;
    float nv=saturate(dot(n,eye));
    for (uint k=0;k<range.count;++k) {
        NightEmitter e=lights.lamp(range.first+k);
        float3 d=e.centre.xyz-world;
        float r2=dot(d.xz,d.xz);
        if (r2>=sq(e.centre.w)) continue;
        float3 energy=colour(e);
        // The Victorian lantern and swan-neck bulb sit inside opaque pale
        // Glass. A twin's collected centre lies between the two pendants.
        if (m==Glass && base.g>.58f && r2<2.89f && abs(d.y)<.39f) {
            float core=1.f-smoothstep(.03f,.31f,abs(d.y));
            out.cover=max(out.cover,energy*((1.77f+2.1f*core)/max(e.energy.x,.01f)));
        }
        float3 l=safeUnit(d);
        float nl=dot(n,l);
        float3 irradiance=energy*attenuation(e,d,r2);
        float wrap=m==Leaves ? .22f+.58f*abs(nl) : .047f+.953f*saturate(nl);
        out.diffuse+=irradiance*wrap;
        if ((paved || glossy) && nl>0) {
            float3 h=safeUnit(eye+l);
            float nh=saturate(dot(n,h));
            float lobe=sq(width/(width+1.f-nh));
            // Glancing reflections on aggregate are broad but low energy.
            // On clearcoat the same light is a tighter, brighter point.
            float rim=.24f+.76f*pow5(1.f-nv);
            out.glint+=irradiance*(gloss*rim*lobe*sqrt(nl));
        }
    }
    return out;
}

inline bool ground(uint m) {
    return m==Asphalt || m==Pavers || m==Concrete || m==Stone || m==Sand ||
           m==Grass || m==RoadMark || m==Tile;
}
inline float3 shade(thread const Lights& lights, uint flags, uint m, float3 base,
                    bool lit, float3 world, float3 p, float3 n, float rough,
                    float3 visibility, float shelter) {
    float3 ray=safeUnit(p);
    float dist=length(p);
    if (lit) return air(2.f*base,ray,dist,flags);
    if (m==Lamp) {
        float peak=max(base.r,max(base.g,base.b));
        float gain=1.12f+4.7f*smoothstep(.41f,.94f,peak);
        return air(base*gain,ray,dist,flags);
    }
    Pool pool=pools(lights,world,n,-ray,m,rough,base);
    float ao=visibility.x;
    float direct=visibility.y*mix(.24f,1.f,ao);
    float3 ambient=float3(.039f,.052f,.089f)*(.68f+.32f*n.y)*visibility.z;
    ambient+=float3(.033f,.023f,.014f)*(.73f-.44f*n.y);
    ambient*=shelter*ao;
    float3 albedo=base;
    if (m==Asphalt) {
        ambient+=float3(.023f,.028f,.041f)*ao;
    } else if (m==RoadMark) {
        ambient+=float3(.082f,.085f,.092f)*ao;
    } else if (m==Sign) {
        // Maintain contrast of the atlas lettering in the gaps between poles.
        ambient+=float3(.37f,.382f,.4f);
        direct*=.54f;
    } else if (m==Interior) {
        direct*=.065f;
        ambient*=.61f;
    } else if (m==Grass) albedo*=float3(.32f,.41f,.24f);
    else if (m==Leaves) albedo=mix(base,float3(dot(base,float3(.3f,.57f,.13f))),.11f);
    else if (m==Water) albedo*=.105f;
    else if (m==Chrome) albedo*=.075f;
    else if (m==Metal) albedo*=.42f;
    else if (m==Paint) albedo*=.61f;
    else if (m==Facade || m==Glass) {
        albedo*=m==Facade ? .16f : .38f;
        pool.diffuse*=.33f;
    } else if (m==Stucco || m==Concrete || m==Stone || m==Pavers) direct*=.67f;
    float3 light=albedo*(ambient+pool.diffuse*direct)+pool.glint*direct+pool.cover;
    light+=regisGlow::illuminate(world,n,-ray,base,m,rough,dist)*mix(.42f,1.f,ao)*mix(.65f,1.f,shelter);
    if (m==Interior) {
        // The LC300's leather has very little diffuse reflectance. A low,
        // broad sheen keeps the cowl profile visible against the windscreen.
        float rim=1.f-saturate(dot(n,-ray));
        light+=float3(.0022f,.0027f,.0036f)*ao*(.21f+.79f*rim*rim);
    }
    return air(light,ray,dist,flags);
}
} // namespace night
