#pragma once
// Street 201, looking north across the mouth of 771916794. The scalar
// footprint also runs in tests/VergeWaterTest.cpp. All distances in metres.
#ifndef PEARL_VERGE_WATER
#define PEARL_VERGE_WATER 1
#endif

namespace vergeWater {
struct Station { float u,s; };
inline Station station(float x,float z) {
    x+=383.49f;
    z+=773.20f;
    return {.9738471f*x+.2272042f*z, .2272042f*x-.9738471f*z};
}
inline bool road(uint m) { return m==Asphalt || m==Concrete; }
inline bool eligible(uint m,float y,float up,bool moving,bool dark) {
    if (!PEARL_VERGE_WATER || dark || moving) return false;
    if (m==Stone) return y>=-.001f && y<=.125f;
    if (m==Grass) return y>.11f && y<.16f && up>.85f;
    // Concrete only on the 5 mm gutter decal, never the raised footway.
    return road(m) && up>.99f && abs(y-(m==Concrete ? .005f : 0.f))<.001f;
}
inline bool bounds(float x,float z) {
    return x> -384.25f && x< -373.f && z> -783.f && z< -760.5f;
}

// Quadratic join between the two straight offsets. Zero follows the foot
// of the stone, positive out on the asphalt. Fit to the 40 mm road grid.
inline float join(float a,float b,float run) {
    float h=max(0.f,run-abs(a-b));
    return max(a,b)+(.25f/run)*h*h;
}
inline float kerb(float u,float s) {
    if (s>0.f) return join(3.10f+.042f*s-u,2.91f-.089f*u-s,2.06f);
    return join(3.10f-u,max(s+2.91f+.089f*u,-9.55f-.035f*u-s),1.95f);
}

struct Wet { float damp,film; };
inline Wet footprint(Station q,uint m,float mottle,float pores) {
    float u=q.u,s=q.s;
    if (u<=1.85f || u>=7.75f || s<=-10.9f || s>=9.65f) return {0,0};
    float d=kerb(u,s);
    float variation=.26f*(mottle-.5f)+.094f*(pores-.5f);
    float ends=smoothstep(-10.9f,-9.68f,s)*(1.f-smoothstep(7.94f,9.65f,s))
              *(1.f-smoothstep(s>0.f ? 6.3f : 4.83f,s>0.f ? 7.75f : 5.56f,u));
    if (!road(m)) {
        // Wet turf immediately behind the lip. Stone gets a stronger
        // response at the foot (in apply). Neither is a standing film.
        float bank=s>0.f ? 2.42f : 1.68f;
        float wet=1.f-smoothstep(.42f,bank,abs(d)+variation);
        return {ends*wet,0.f};
    }
    if (d<-.065f) return {0,0};
    // A damp north return beside the nozzles, ending before the crossing.
    if (s>0.f) return {ends*(1.f-smoothstep(.11f,.52f,d+variation)),0.f};

    // Two dark scallops on the lane side of the island. A very thin film
    // rounds the southern tip, interrupted where the aggregate stands proud.
    float lobes=1.f-smoothstep(0.f,1.52f,min(abs(s+5.32f),abs(s+8.17f)));
    float gutter=.095f+.107f*lobes+.072f*smoothstep(3.45f,4.24f,u);
    float ribbon=gutter-d;
    float apron=.42f+.59f*lobes-d;
    // Q_0874–76: a tapered tongue crossing the drive apron between the
    // post feet. Its wide end meets the north-west bend of the island.
    float t=s+2.16f;
    float left=3.68f+.365f*t+.082f*t*t;
    float right=5.25f-.173f*t*t;
    float wedge=min(min(u-left,right-u),-.94f-s-.49f*(u-4.62f)*(u-4.62f));
    float edge=max(ribbon,wedge)+variation;
    float fringe=max(apron,wedge+.45f)+1.45f*variation;
    float damp=1.f-smoothstep(-.05f,.26f,-fringe);
    float film=smoothstep(-.052f,.067f,edge);
    return {ends*damp,ends*film};
}

// Vertical kerb face below the chalky lip touching the lawn: a warm damp
// stain plus black-green irrigation dribbles of uneven length, longest at
// the 1 m joints. along is metres along the face (joints at whole metres),
// span the pixel footprint there. Fine streaks fade to their mean as the
// footprint grows, so the face neither aliases nor flickers.
struct Face { float tint,streak; };
inline Face kerbFace(float along,float y,float damp,float mottle,float pores,float span) {
    float lip=1.f-smoothstep(.098f,.112f,y);
    if (damp<=0.f || lip<=0.f) return {0,0};
    float joint=abs(along-floor(along+.5f));
    float seam=1.f-smoothstep(.04f,.32f,joint);
    float detail=1.f-smoothstep(.006f,.03f,span);
    float comb=.5f+.5f*cos(along*47.f+2.1f*sin(along*9.3f)+3.f*(mottle-.5f));
    comb=.375f+(comb*comb-.375f)*detail;
    float reach=.022f+.05f*(.5f+.5f*sin(along*5.1f+1.3f))+.04f*seam+.02f*(pores-.5f);
    float run=1.f-smoothstep(.55f*reach,reach,.112f-y);
    run=.4f+(run-.4f)*detail;
    float wet=damp*lip;
    return {wet*(.78f+.22f*mottle),min(.7f,wet*comb*run*(.45f+.55f*seam)*1.6f)};
}

inline float sheen(float rough) {
    return 1.f-smoothstep(.16f,.49f,rough);
}
} // namespace vergeWater

#ifdef __METAL_VERSION__
// Defined later in Pearl.metal. Use the same hit validation and daylight
// sky as the rest of the scene, without joining the lagoon mirror path.
float4 traceReflection(float3,float3,float3,float,float,constant ViewData&,
                       depth2d<float>,texture2d<float>,texture2d<float>);
float3 sceneSky(texture2d<float>,texture2d<float>,float3,float3,uint,float);

namespace vergeWater {
inline bool nearby(constant ViewData& v) {
    float3 delta=v.eyeTime.xyz-float3(-379.f,0,-772.f);
    return PEARL_VERGE_WATER && !(v.pad0&night::flag) && dot(delta,delta)<68.f*68.f;
}
inline bool inDepthRange(float z,constant ViewData& v) {
    // Reject road outside the projected survey box before rebuilding its ray.
    float centre=dot(float3(-379.f,0,-772.f)-v.eyeTime.xyz,v.forward.xyz);
    return z<54.f && abs(z-centre)<13.f;
}
inline void apply(Pixel i,constant ViewData& v,float3 p,float4 fine,
                  thread float3& base,thread float3& n,thread float& rough) {
    if (!nearby(v) || !bounds(p.x,p.z) ||
        !eligible(i.mat,p.y,i.n.y,i.dynamicObject!=0u,false)) return;
    Wet wet=footprint(station(p.x,p.z),i.mat,fine.r,fine.a);
    if (wet.damp<=0.f) return;
    float fade=1.f-smoothstep(35.f,54.f,length(i.p));
    if (fade<=0.f) return;
    float damp=wet.damp*fade, film=wet.film*fade;
    if (i.mat==Grass) {
        base*=1.f-.19f*damp;
    } else if (i.mat==Stone) {
        base*=1.f-damp*mix(.44f,.21f,smoothstep(.018f,.125f,p.y));
        rough=mix(rough,.38f,damp);
        if (abs(i.n.y)<.5f) {
            // Footprint along the face from the camera pixel angle.
            float dist=length(i.p);
            float span=2.f*v.up.w*v.viewport.w*dist/max(.25f,abs(dot(i.p/dist,i.n)));
            Face f=kerbFace(i.uv.x,p.y,damp,fine.r,fine.a,span);
            base*=mix(float3(1),float3(.86f,.8f,.62f),f.tint);
            base*=mix(float3(1),float3(.34f,.4f,.29f),f.streak);
        }
    } else {
        base*=1.f-.34f*damp-.25f*film;
        rough=mix(mix(rough,.56f,damp),.145f,film);
        n=normalize(mix(n,float3(0,1,0),.94f*film));
    }
}

inline void reflectFilm(thread float3& scene,float3 p,float z,uint2 px,constant ViewData& v,
                        depth2d<float> depth,texture2d<float> light,texture2d<float> surface,
                        texture2d<float> skySpec,texture2d<float> golden,float gain) {
    float3 world=p+v.eyeTime.xyz;
    if (!bounds(world.x,world.z) || abs(world.y)>.007f) return;
    float rough=surface.read(px).z;
    float weight=sheen(rough);
    if (weight<=0.f) return;
    float3 ray=normalize(p);
    // Milliradian slopes in the clear film, attenuated at grazing distance.
    // Derive them here to avoid stepping between near-vertical RGB10 normals.
    float2 q=world.xz+float2(379,772);
    float span=water::pixelSpan(z,ray,v);
    float2 waves=cos(float2(dot(q,float2(19,31)),dot(q,float2(-55,24)))
                     -v.eyeTime.w*float2(6.2f,10.8f));
    waves*=1.f-smoothstep(float2(.018f,.011f),float2(.115f,.069f),float2(span));
    float2 slope=waves.x*float2(.0017f,.0028f)+waves.y*float2(-.0021f,.00092f);
    float3 n=normalize(float3(slope.x,1,slope.y));
    float3 r=reflect(ray,n);
    float4 hit=traceReflection(p,n,r,z,rough,v,depth,light,surface);
    float3 reflected=hit.rgb;
    if (hit.w<1.f) {
        float3 sky=sceneSky(skySpec,golden,r,v.sun.xyz,v.pad0,rough);
        // The traced hit already carries the street exposure (Pearl.metal).
        reflected=mix(min(sky,float3(1.18f))*(.73f*gain),hit.rgb,hit.w);
    }
    float f=water::fresnel(dot(-ray,n));
    scene=mix(scene,min(reflected,float3(2.f*gain)),.76f*weight*f);
}
} // namespace vergeWater
#endif
