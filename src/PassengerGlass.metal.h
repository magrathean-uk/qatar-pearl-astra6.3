#pragma once

// Included after Pixel. Only the clear near LC300 apertures have these UVs.
// Keep the mesh UVs and world normal intact. The existing half3 colour and
// float3 position can carry a local point and ray until the fragment stage.
namespace passenger {
constant uint marked = Count+1u; // internal stage tag, never a G-buffer material
constant float3 centre = float3(0,1.6f,.65f);

inline void encode(thread Pixel& o, Vertex v, device const ObjectData& m, float3 scale2) {
    if (v.mat!=Glass || v.v<0 || v.v>1 ||
        !((v.u>=1024 && v.u<=1025) || (v.u>=1026 && v.u<=1027) ||
          (v.u>=1028 && v.u<=1029))) return;
    o.mat=marked;
    o.colour=half3(float3(v.p)-centre);
    // o.p is eye-relative. Invert the orthogonal instance columns, including
    // pitch, roll and scale. Normalise only AFTER perspective interpolation.
    o.p=float3(dot(m.x.xyz,o.p),dot(m.y.xyz,o.p),dot(m.z.xyz,o.p))/max(scale2,1.e-12f);
}

struct Ray { float3 p,d; float blur; };
struct Layer { float t,coverage,light; };

inline void cover(thread Layer& l, float t, float a, float light) {
    float front=t<l.t ? 1.f : 0.f;
    // Premultiplied coverage keeps the sky out of seams between solid parts.
    l.light=l.light*(1-a*front)+light*a*(1-l.coverage*(1-front));
    l.coverage+=a*(1-l.coverage);
    if (a>0) l.t=min(l.t,t);
}

// Closest approach in unit ellipsoid space. Squarer shoulders on upholstered
// pieces, round contours on the occupant. The entry point gives a soft top
// light and the depth needed to hide the driver behind the near seat.
inline void part(thread Layer& l, Ray r, float3 c, float3 radius, float value, bool padded=true) {
    float3 o=(r.p-c)/radius, v=r.d/radius;
    float inv=1.f/dot(v,v);
    float t=max(-dot(o,v)*inv,0.f);
    float3 q=o+t*v, q2=q*q;
    float f=dot(q,q);
    if (padded) f=mix(f,dot(q2,q2),.91f);
    float w=min(.8f,r.blur*(padded ? 3.4f : 2.f)/min(radius.x,min(radius.y,radius.z)));
    float a=1-smoothstep(1-w,1+w,f);
    float dt=sqrt(saturate(1-f)*inv);
    q-=v*dt;
    float light=value*(.77f+.39f*q.y-.16f*q.z+.17f*abs(q.x));
    cover(l,t-dt,a,light);
}

// Intersect the outgoing ray with the tapered greenhouse. Side, windscreen
// and backlight planes enclose the bowed mesh. Test the apertures on the far
// wall, including the opposite A, B, C and swept D pillars.
inline float3 farWall(Ray r) {
    float3 p=r.p,d=r.d;
    float y=p.y-1.32f;
    float2 side=max(.946f-.21f*y+float2(-p.x,p.x),.002f)/max(.21f*d.y+float2(d.x,-d.x),.0001f);
    float nose=max(p.z+1.14f-1.43f*y,.002f)/max(1.43f*d.y-d.z,.0001f);
    float tail=max(2.41f-.29f*y-p.z,.002f)/max(.29f*d.y+d.z,.0001f);
    float t=min(min(side.x,side.y),min(nose,tail));
    return p+d*min(t,4.f);
}

inline float daylight(float3 wall, Ray r) {
    float f=saturate((wall.y-1.32f)/.548f);
    float side=.946f-.115f*f-abs(wall.x);
    float nose=wall.z+1.14f-.784f*f, tail=2.41f-.159f*f-wall.z;
    float b=abs(wall.z-(.272f+.036f*f))-.091f;
    float c=abs(wall.z-(1.204f-.058f*f))-.075f;
    float corner=2*f-1;
    float quarter=1.953f-.258f*corner*corner*corner*corner-wall.z;
    float sideGap=min(min(nose-.244f,quarter),min(b,c));
    float endGap=side-.102f;
    float aperture=max(sideGap,min(endGap,.052f-min(nose,tail)));
    float bow=.031f*saturate(1.f-1.45f*wall.x*wall.x);
    float frame=min(wall.y-1.36f,1.812f+bow-wall.y);
    float w=.019f+r.blur;
    float open=smoothstep(-w,w,min(aperture,frame));
    float through=mix(1.f,.58f,smoothstep(.18f,.38f,wall.z));
    through*=1-.26f*smoothstep(1.09f,1.28f,wall.z);
    float sky=.151f+.087f*smoothstep(-.11f,.13f,r.d.y)+.041f*f;
    sky*=.79f+.21f*smoothstep(0.f,.162f,frame);
    float lining=.022f+.026f*f+.015f*smoothstep(-.09f,0.f,min(aperture,frame));
    return mix(lining,sky*through,open);
}

inline void driver(thread Layer& l, Ray r) {
    // One shaded contour across the skull, jaw, bridge of the nose and neck.
    // The eye is at (-.365,1.635,.08), facing -Z. Keep the face in shadow.
    Layer head={5,0,0};
    part(head,r,float3(-.371f,1.638f,.138f),float3(.091f,.108f,.108f),0,false);
    part(head,r,float3(-.369f,1.571f,.096f),float3(.074f,.074f,.071f),0);
    Ray profile=r;
    profile.p.z-=.54f*(r.p.y-1.594f);
    profile.d.z-=.54f*r.d.y;
    part(head,profile,float3(-.369f,1.594f,.031f),float3(.016f,.026f,.014f),0,false);
    part(head,r,float3(-.365f,1.49f,.179f),float3(.061f,.088f,.068f),0,false);
    float3 h=r.p+r.d*head.t;
    float temple=smoothstep(.042f,.093f,abs(h.x+.37f));
    float face=(1-smoothstep(.034f,.151f,h.z))*(1-smoothstep(1.633f,1.701f,h.y+.031f*temple));
    float brow=1-smoothstep(.002f,.032f,abs(h.y-1.628f));
    face*=smoothstep(1.487f,1.574f,h.y)*(1-.46f*brow-.37f*temple);
    float shade=.009f+.011f*smoothstep(1.48f,1.75f,h.y)+.032f*face;
    shade+=.018f*(1-smoothstep(1.42f,1.51f,h.y));
    cover(l,head.t,head.coverage,shade);
    part(l,r,float3(-.365f,1.312f,.196f),float3(.254f,.159f,.139f),.037f,false);
    // Sleeve towards the upper rim, just visible above the instrument hood.
    part(l,r,float3(-.551f,1.32f,-.102f),float3(.059f,.061f,.312f),.038f,false);
}

// Four narrow supports in the seat's tilted frame. Project in XZ to find
// the distance to each post, so they keep their thickness even side-on.
inline void posts(thread Layer& l, Ray r) {
    float4 dx=r.p.x-float4(-.43f,-.30f,.30f,.43f);
    float dz=r.p.z-.393f, inv=1.f/max(dot(r.d.xz,r.d.xz),.0001f);
    float4 t=-(dx*r.d.x+dz*r.d.z)*inv;
    float4 gap=abs(dx*r.d.z-dz*r.d.x)*sqrt(inv)-.007f;
    gap=max(gap,abs(r.p.y-1.46f+t*r.d.y)-.044f);
    float4 a=(1-smoothstep(-r.blur,r.blur,gap))*saturate(.009f/r.blur)*saturate(10*t);
    t=select(float4(5),t,a>0);
    cover(l,min(min(t.x,t.y),min(t.z,t.w)),max(max(a.x,a.y),max(a.z,a.w)),.114f);
}

inline float3 cabin(Ray r, float2 uv, float facing, bool occupied) {
    float3 wall=farWall(r);
    float lo=min(wall.z,r.p.z), hi=max(wall.z,r.p.z);
    Layer l={5,0,0};
    if (hi>1.31f) {
        part(l,r,float3(0,1.19f,1.51f),float3(.794f,.271f,.115f),.049f);
        part(l,r,float3(-.52f,1.53f,1.56f),float3(.143f,.096f,.073f),.056f);
        part(l,r,float3( .52f,1.53f,1.56f),float3(.143f,.096f,.073f),.056f);
        part(l,r,float3(0,1.48f,1.56f),float3(.127f,.068f,.065f),.049f);
    }
    if (lo<.61f && hi>.14f) {
        Ray tilted=r;
        tilted.p.z-=.16f*(r.p.y-1.5f);
        tilted.d.z-=.16f*r.d.y;
        for (int s=-1;s<=1;s+=2) {
            float x=.365f*s;
            part(l,tilted,float3(x,1.217f,.384f),float3(.257f,.223f,.118f),.065f);
            part(l,tilted,float3(x,1.582f,.394f),float3(.145f,.103f,.076f),.073f);
        }
        if (min(wall.y,r.p.y)<1.56f && max(wall.y,r.p.y)>1.36f) posts(l,tilted);
    }
    if (occupied && lo<.41f && hi>-.50f && min(wall.x,r.p.x)<-.06f) driver(l,r);
    if (lo<-.14f) {
        part(l,r,float3(0,1.245f,-.682f),float3(.884f,.138f,.293f),.043f);
        part(l,r,float3(-.44f,1.315f,-.619f),float3(.28f,.109f,.196f),.028f);
        part(l,r,float3(.026f,1.765f,-.274f),float3(.135f,.039f,.032f),.013f);
        part(l,r,float3(.026f,1.824f,-.295f),float3(.028f,.061f,.038f),.014f);
    }
    float3 colour=float3(1.02f,.985f,.925f)*l.light+
                  float3(.832f,.965f,.938f)*daylight(wall,r)*(1-l.coverage);
    float u=uv.x-(uv.x<1026 ? 1024.f : uv.x<1028 ? 1026.f : 1028.f);
    float edge=min(min(u,1-u),min(uv.y,1-uv.y));
    float film=uv.x<1026 ? 1.f : mix(.83f,.51f,smoothstep(.18f,.37f,r.p.z));
    film*=1-.195f*smoothstep(1.09f,1.28f,r.p.z);
    film*=(.69f+.31f*smoothstep(.01f,.35f,uv.y))*(.47f+.53f*smoothstep(0.f,.065f,edge));
    return float3(.006f,.012f,.017f)+colour*(film*smoothstep(.035f,.61f,facing));
}

inline void decode(thread Pixel& i, constant ViewData& view) {
    // Glass is unjittered. Recover the original eye-relative point from the
    // pixel centre and reverse Z for the existing normal and lighting paths.
    float2 s=(i.position.xy*view.viewport.zw-.5f)*float2(2*view.right.w,-2*view.up.w);
    float3 ray=view.forward.xyz+s.x*view.right.xyz+s.y*view.up.xyz;
    float z=view.forward.w/max(i.position.z,1.e-8f);
    bool occupied=i.dynamicObject==1u;
    float footprint=2*z*view.up.w*view.viewport.w;
    float lod=z*length(ray)/(occupied ? 60.f : 110.f);
    float detail=1-smoothstep(.58f,.96f,max(lod,footprint*10.f));
    // Match the unmarked distant trim before the fleet's default LOD switch.
    float3 base=i.uv.x>1025.5f && i.uv.x<1027.5f ? float3(.017f,.027f,.036f) : float3(.012f,.020f,.027f);
    if (detail>0) {
        Ray r={float3(i.colour)+centre,safeUnit(i.p),clamp(.675f*footprint,.0035f,.049f)};
        // The deferred light is incident on the outside of the pane. Temper
        // diffuse gain on sun-facing glass to keep the roof-shaded interior.
        float3 n=safeUnit(i.n);
        float shade=1-.36f*saturate(dot(n,view.sun.xyz));
        base=mix(base,shade*cabin(r,i.uv,-dot(n,safeUnit(ray)),occupied),detail);
    }
    i.colour=half3(base);
    i.p=ray*z;
    i.mat=Glass;
}
} // namespace passenger
