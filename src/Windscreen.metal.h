#pragma once

// Private develop constants. The existing probe selection and bake direction
// retain their offsets. No change to ViewData or to any other pass.
struct ProbeView { PearlProbeSelection selection; float4 bakeSun; WindscreenData pane; };
static_assert(sizeof(ProbeView)==112, "develop constants");

namespace windscreen {

// Car metres. Fit z to the bowed cowl and the leading edge of the header
// (VehiclesCockpit.inl). The crown across the car grows towards the roof.
// Solve the horizontal parabola at eye height, then correct for its rake.
inline float paneDistance(float3 eye, float3 ray) {
    float h=eye.y-1.20f;
    float bend=.195f+.27f*h;
    float a=bend*sq(ray.x);
    float b=.805f*ray.y-ray.z+2.f*bend*eye.x*ray.x;
    float gap=eye.z+1.02f-.805f*h-bend*sq(eye.x);
    float t=min(2.6f,2.f*gap/max(.01f,b+sqrt(max(0.f,b*b+4.f*a*gap))));
    float3 p=eye+ray*t;
    h=p.y-1.20f;
    bend=.195f+.27f*h;
    float3 gradient=float3(2.f*bend*p.x,.805f+.27f*sq(p.x),-1);
    float error=p.z+1.02f-.805f*h-bend*sq(p.x);
    return t+error/max(.10f,dot(gradient,ray));
}

// Meter on the real dashboard 5 cm short of its crest. Over the instrument
// cluster the leather rises by up to 46 mm with a fourth-power profile.
// Filter only the samples on this leather. The white bonnet starts just a
// few pixels away, so a bilinear radiance fetch alone can produce streaks.
inline float leather(float x, constant ViewData& v, constant WindscreenData& car,
                     depth2d<float> depth, texture2d<float> colour, texture2d<float> light) {
    float q=sq(x/.95f);
    float brow=.046f*saturate(1.f-sq(sq((x+.45f)/.30f)));
    float3 local=float3(x,1.286f+.05f*q+brow,-.71f+.10f*q)-car.eye.xyz;
    float3 d=car.x.xyz*local.x+car.y.xyz*local.y+car.z.xyz*local.z;
    float z=dot(d,v.forward.xyz);
    if (z<=v.forward.w) return 0;
    // The moving cabin has no projection jitter.
    float2 uv=.5f+float2(dot(d,v.right.xyz)/v.right.w,-dot(d,v.up.xyz)/v.up.w)*(.5f/z);
    float2 edge=min(uv,1.f-uv);
    float inside=smoothstep(.002f,.046f,min(edge.x,edge.y));
    if (inside<=0) return 0;
    float4 kinds=colour.gather(nearest,uv,int2(0),component::w);
    float4 actual=v.forward.w/max(depth.gather(nearest,uv),1.e-8f);
    float4 valid=(1.f-step(.5f/255.f,abs(kinds-float(Interior)/255.f)))*
                 (1.f-smoothstep(.045f,.14f,abs(actual-z)));
    float4 l=light.gather(nearest,uv,int2(0),component::y);
    float4 taps=valid*l/(.042f+l);
    float2 w=fract(uv*v.viewport.xy-.5f);
    return inside*mix(mix(taps.w,taps.z,w.x),mix(taps.x,taps.y,w.x),w.y);
}

// A street-focused eye sees only broad forms in the reflection. Interpolate
// between patches at 22 cm intervals centred on the LC300 instrument brow.
inline float dashboard(float3 p, float3 ray, float3 n, constant ViewData& v,
                       constant WindscreenData& car, depth2d<float> depth,
                       texture2d<float> colour, texture2d<float> light) {
    float3 r=reflect(ray,n);
    if (r.y>=-.18f) return 0;
    float3 hit=p+r*((1.29f-p.y)/r.y);
    float q=sq(hit.x/.95f);
    float foot=-1.02f+.32f*q, crest=-.66f+.10f*q;
    float t=(hit.z-foot)/max(.10f,crest-foot);
    float brow=1.f-smoothstep(.20f,.32f,abs(hit.x+.45f));
    float shape=smoothstep(1.29f,1.36f,p.y)*smoothstep(.06f,.38f,t)*(1.f-smoothstep(.74f,1.16f,t))
               *(1.f-smoothstep(.68f,.91f,abs(hit.x)));
    if (shape<=0) return 0;

    float sector=(hit.x+.45f)/.22f;
    float x=floor(sector)*.22f-.45f;
    float a=leather(x,v,car,depth,colour,light);
    float b=leather(x+.22f,v,car,depth,colour,light);
    return shape*(.72f+.28f*brow)*mix(a,b,smoothstep(0.f,1.f,fract(sector)));
}

// A glancing solar highlight requires open sky at the sun itself. Compare
// against cleared reverse depth with a filtered footprint, in the same
// projection as the scene. Fade at the edges instead of clamping the sun.
inline float solar(float3 ray, float3 sun, float3 n, constant ViewData& v,
                   depth2d<float> depth) {
    float3 delta=ray-sun;
    float d2=dot(delta,delta);
    if (d2>=.068f) return 0;
    float3 centre=projectScreen(v.sun.xyz,v);
    float2 edge=min(centre.xy,1.f-centre.xy);
    if (centre.z<=0 || any(edge<=0)) return 0;
    constexpr sampler sky(coord::normalized,address::clamp_to_edge,filter::linear,
                          compare_func::greater);
    // Four filtered quadrants of the solar disc keep the response soft
    // as the sun moves behind a palm or the edge of a building.
    float2 d=.0012f/(float2(v.right.w,v.up.w)*centre.z);
    float open=.25f*(depth.sample_compare(sky,centre.xy+d,1.e-7f)+
                     depth.sample_compare(sky,centre.xy-d,1.e-7f)+
                     depth.sample_compare(sky,centre.xy+float2(d.x,-d.y),1.e-7f)+
                     depth.sample_compare(sky,centre.xy+float2(-d.x,d.y),1.e-7f));
    float lobe=1.f/(1.f+96.f*d2+360.f*sq(dot(n,delta)));
    return open*smoothstep(0.f,.048f,min(edge.x,edge.y))*
           (1.f-smoothstep(.034f,.068f,d2))*sq(lobe);
}

inline float3 apply(float3 scene, float2 uv, float raw, constant ViewData& v,
                    constant WindscreenData& car, depth2d<float> depth,
                    texture2d<float> colour, texture2d<float> light, depth2d<float> overhead) {
    // The entire cockpit, including the far door mirror and the bonnet, is
    // nearer than 3 m in view depth. No material or sky assumption needed.
    if (car.eye.w<=0 || raw>=v.forward.w/3.f) return scene;
    float2 screen=(uv-.5f)*float2(2.f*v.right.w,-2.f*v.up.w);
    float3 world=normalize(v.forward.xyz+screen.x*v.right.xyz+screen.y*v.up.xyz);
    float3 ray=float3(dot(world,car.x.xyz),dot(world,car.y.xyz),dot(world,car.z.xyz));
    if (ray.z>=0) return scene;
    float t=paneDistance(car.eye.xyz,ray);
    if (t<=0 || t>=2.6f) return scene;
    float3 p=car.eye.xyz+ray*t;
    float foot=1.20f+.15f*sq(p.x/.95f);
    float height=p.y-foot;
    float roof=1.945f-.020f*sq(p.x/.82f)-p.y;
    float side=.95f-.13f*saturate((p.y-1.335f)/.58f)-abs(p.x);
    float margin=min(height,min(roof,side));
    if (margin<=.044f) return scene;
    float3 n=normalize(float3(2.f*(.195f+.27f*(p.y-1.20f))*p.x,.805f+.27f*sq(p.x),-1));
    float width=max(.085f,5.f*v.up.w*v.viewport.w);
    float coverage=smoothstep(.044f,.044f+width,margin)*car.eye.w*
                   (1.f-smoothstep(v.forward.w/3.6f,v.forward.w/3.f,raw))*
                   smoothstep(.01f,.09f,v.sun.y);

    // Height along the raked pane and two overlapping sweeps. Only a
    // gradual change in transmission and forward scatter at their reach.
    float arm=min(sq(p.x+.27f),sq(p.x-.51f))+sq(1.29f*height+.062f);
    float unswept=smoothstep(.64f,1.00f,arm);
    float grazing=1.f-saturate(dot(n,ray));
    float film=.68f*unswept+.80f*sq(grazing);
    float3 result=scene*(1.f-float3(.026f,.009f,.013f)*film);

    float3 sun=float3(car.x.w,car.y.w,car.z.w);
    float incident=smoothstep(.02f,.50f,dot(n,sun));
    if (incident>0) {
        float ghost=dashboard(p,ray,n,v,car,depth,colour,light);
        float glint=solar(ray,sun,n,v,depth);
        if (ghost+glint<=0) return mix(scene,result,coverage);
        // Test the real near-field height map at the point of incidence.
        // A roof above the pane blocks both contributions, also at exits.
        constant SunMap& top=v.cascades[Overhead];
        float3 q=inLight(world*t,top);
        float open=overhead.sample_compare(pcf,q.xy*float2(.5f,-.5f)+.5f,q.z-.10f/top.size.w);
        float scatter=(.27f+unswept+.65f*grazing)*glint;
        float energy=incident*open*(1.f-.64f*pearlHazeDust(v.pad0,v.sun.xyz));
        float3 reflected=float3(1.f,.98f,.95f)*(.0065f+.014f*pow5(grazing))*ghost;
        result+=energy*(reflected+scatter*min(.001f+.065f*scene,float3(.086f)));
    }
    return mix(scene,result,coverage);
}
} // namespace windscreen
