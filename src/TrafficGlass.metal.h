#pragma once
// Analytic cabins behind the clear glass of background traffic and parked cars
// (styles 0, 2-7; never the LC300, style 1). See docs/TrafficGlass.md.
//
// The table below is shared: Vehicles.cpp includes this file (portable C++20)
// to tag the near trim glass, and Pearl.metal includes it after
// PassengerGlass.metal.h to shade the tagged panes. Everything after the table
// is Metal only.
#ifdef __METAL_VERSION__
#define PEARL_TG_CONSTANT constant
#else
#define PEARL_TG_CONSTANT inline constexpr
#endif
namespace traffic {
// U = kTagBase + 2*(style*4 + pane) + u01, V = v01 (down from the top edge).
// Panes: 0 windscreen, 1 front side, 2 rear side and quarter, 3 backlight.
PEARL_TG_CONSTANT float kTagBase = 1040.f;
PEARL_TG_CONSTANT float kTagEnd = 1104.f;
// Per style, car space metres (nose -z, origin on the ground at the centre):
// {belt, roof, halfWidth, zScreen}, {zHeader, zRear0, zRear1, zB},
// {zC, zFrontSeat, zRearSeat, zRearSeat2}, {headY, van, rearFilm, tumble}.
// belt/roof: side glass bottom/top; zScreen/zHeader: windscreen base/top;
// zRear0/zRear1: backlight top/base; zB, zC: pillar centres; seat z are the
// seat-back planes (-9 none); headY: headrest centre; rearFilm: transmission of
// rear side and backlight film; tumble: inward lean of the side glass per metre.
PEARL_TG_CONSTANT float kCabins[8][16] = {
    {1.010f,1.408f,.853f,-1.080f,  -.312f,.480f,1.392f,.216f,   .480f,.300f,.930f,-9.f,  1.130f,0,.60f,.21f}, // 0 sedan
    {1.310f,1.880f,.946f,-.870f,   -.250f,2.150f,2.420f,.272f,  1.204f,.390f,1.420f,-9.f, 1.580f,0,.50f,.21f}, // 1 LC300 (unused)
    {1.127f,1.785f,.977f,-1.935f,  -1.511f,2.571f,2.639f,-.650f, 2.330f,-.860f,.260f,1.240f, 1.540f,1,.30f,.09f}, // 2 shuttle van
    {1.020f,1.463f,.829f,-.945f,   -.252f,1.260f,1.911f,.252f,  1.008f,.330f,1.080f,-9.f, 1.160f,0,.62f,.21f}, // 3 compact
    {1.239f,1.845f,.926f,-.858f,   -.234f,2.158f,2.496f,.312f,  1.456f,.410f,1.300f,-9.f, 1.540f,0,.42f,.21f}, // 4 full-size SUV
    {.980f,1.441f,.783f,-.917f,    -.292f,1.404f,1.853f,.195f,  .975f,.270f,1.040f,-9.f,  1.140f,0,.62f,.21f}, // 5 hatch
    {1.220f,1.780f,.923f,-1.274f,  -.650f,.286f,.364f,-.156f,   .234f,-.320f,.130f,-9.f,  1.480f,0,.55f,.21f}, // 6 pickup
    {1.030f,1.419f,.853f,-1.054f,  -.270f,.539f,1.446f,.245f,   .539f,.330f,.980f,-9.f,  1.140f,0,.56f,.21f}, // 7 luxury
};
} // namespace traffic
#undef PEARL_TG_CONSTANT

#ifdef __METAL_VERSION__
namespace traffic {
constant uint marked = Count+2u; // internal stage tag, never a G-buffer material
constant float3 centre = float3(0,1.25f,0);

inline bool tagged(float u, float v) { return u>=kTagBase && u<=kTagEnd && v>=0 && v<=1; }

inline void encode(thread Pixel& o, Vertex v, device const ObjectData& m, float3 scale2) {
    if (v.mat!=Glass || !tagged(v.u,v.v)) return;
    o.mat=marked;
    o.colour=half3(float3(v.p)-centre);
    // Eye-to-vertex in car space, normalised only after interpolation.
    o.p=float3(dot(m.x.xyz,o.p),dot(m.y.xyz,o.p),dot(m.z.xyz,o.p))/max(scale2,1.e-12f);
}

struct Ray { float3 p,d; float blur; };
struct Layer { float t,coverage,light; };
struct Cabin {
    float belt,roof,hw,zS,zH,zR0,zR1,zB,zC,zF,zR,zR2,head,film,tumble; bool van;
};
inline Cabin cabinOf(uint style) {
    Cabin c;
    c.belt=kCabins[style][0]; c.roof=kCabins[style][1]; c.hw=kCabins[style][2]; c.zS=kCabins[style][3];
    c.zH=kCabins[style][4]; c.zR0=kCabins[style][5]; c.zR1=kCabins[style][6]; c.zB=kCabins[style][7];
    c.zC=kCabins[style][8]; c.zF=kCabins[style][9]; c.zR=kCabins[style][10]; c.zR2=kCabins[style][11];
    c.head=kCabins[style][12]; c.van=kCabins[style][13]>.5f; c.film=kCabins[style][14]; c.tumble=kCabins[style][15];
    return c;
}

inline void cover(thread Layer& l, float t, float a, float light) {
    float front=t<l.t ? 1.f : 0.f;
    l.light=l.light*(1-a*front)+light*a*(1-l.coverage*(1-front));
    l.coverage+=a*(1-l.coverage);
    if (a>0) l.t=min(l.t,t);
}
// Closest approach in unit ellipsoid space with soft, pixel-aware edges.
inline void part(thread Layer& l, Ray r, float3 c, float3 radius, float value, bool padded=true) {
    float3 o=(r.p-c)/radius, v=r.d/radius;
    float inv=1.f/dot(v,v);
    float t=max(-dot(o,v)*inv,0.f);
    float3 q=o+t*v, q2=q*q;
    float f=dot(q,q);
    if (padded) f=mix(f,dot(q2,q2),.88f);
    float w=min(.8f,r.blur*(padded ? 3.4f : 2.f)/min(radius.x,min(radius.y,radius.z)));
    float a=1-smoothstep(1-w,1+w,f);
    float dt=sqrt(saturate(1-f)*inv);
    q-=v*dt;
    float light=value*(.74f+.42f*q.y-.12f*q.z+.15f*abs(q.x));
    cover(l,t-dt,a,light);
}

// Far boundary of the greenhouse: tumbled sides, roof, raked screen and
// backlight, and the floor. Returns the exit point.
inline float3 farWall(Ray r, Cabin c) {
    float3 p=r.p,d=r.d;
    float y=p.y-c.belt;
    float2 side=max(c.hw-c.tumble*y+float2(-p.x,p.x),.002f)/max(c.tumble*d.y+float2(d.x,-d.x),.0001f);
    float rise=max(c.roof-c.belt,.1f);
    float ks=(c.zH-c.zS)/rise, kr=(c.zR1-c.zR0)/rise;
    float nose=max(p.z-c.zS-ks*y,.002f)/max(ks*d.y-d.z,.0001f);
    float tail=max(c.zR1-kr*y-p.z,.002f)/max(kr*d.y+d.z,.0001f);
    float top=max(c.roof+.03f-p.y,.002f)/max(d.y,.0001f);
    float floor_=max(p.y-(c.belt-.62f),.002f)/max(-d.y,.0001f);
    float t=min(min(min(side.x,side.y),min(nose,tail)),min(top,floor_));
    return p+d*min(t,6.f);
}

// Light arriving through the far wall: open glass between belt, roof and the
// pillars, headliner and door trim elsewhere.
inline float daylight(float3 w, Ray r, Cabin c) {
    float rise=max(c.roof-c.belt,.1f);
    float f=saturate((w.y-c.belt)/rise);
    float ks=(c.zH-c.zS)/rise, kr=(c.zR1-c.zR0)/rise;
    float onSide=c.hw-c.tumble*(w.y-c.belt)-abs(w.x);
    float screen=w.z-(c.zS+ks*(w.y-c.belt));
    float back=(c.zR1-kr*(w.y-c.belt))-w.z;
    float b=abs(w.z-c.zB)-.055f;
    float cp=c.zC<c.zR0-.03f ? abs(w.z-c.zC)-.056f : 1.f;
    float sideGap=min(min(w.z-c.zH-.03f,c.zR0-w.z-.02f),min(b,cp));
    float ends=min(screen,back);
    // On the side wall use the window gaps, on the screen or backlight the
    // whole opening above the belt. Pick by whichever surface is closest.
    float aperture=onSide<ends ? sideGap : .08f-max(abs(w.x)-c.hw+.08f,0.f);
    if (c.van && onSide<ends) {
        // Shuttle bays and their pillars.
        float bay=min(min(abs(w.z+.65f)-.09f,abs(w.z-.42f)-.06f),abs(w.z-1.40f)-.06f);
        aperture=min(aperture,bay);
    }
    float frame=min(w.y-c.belt-.01f,c.roof-.01f-w.y);
    float wd=.018f+r.blur;
    float open=smoothstep(-wd,wd,min(aperture,frame));
    // Below the horizon the far window shows the street and cars, above it the sky.
    float sky=.112f+.128f*smoothstep(-.16f,.16f,r.d.y)+.048f*f;
    sky*=.80f+.20f*smoothstep(0.f,.16f,frame);
    // Light leaving through tinted rear glass is dimmer again.
    float tint=mix(1.f,c.film+.25f,smoothstep(c.zC-.2f,c.zC+.2f,w.z));
    float lining=w.y>c.roof-.005f ? .060f+.020f*smoothstep(c.zH,c.zB,w.z) : .020f+.024f*f;
    return mix(lining,sky*tint,open);
}

inline void seats(thread Layer& l, Ray r, Cabin c, bool occupied) {
    float xs=.43f*c.hw;
    Ray tilted=r;
    tilted.p.z-=.15f*(r.p.y-c.head);
    tilted.d.z-=.15f*r.d.y;
    for (int s=-1;s<=1;s+=2) {
        float x=xs*s;
        part(l,tilted,float3(x,c.head-.36f,c.zF),float3(.245f,.23f,.11f),.060f);
        part(l,tilted,float3(x,c.head,c.zF+.012f),float3(.130f,.095f,.070f),.070f);
    }
    if (c.zR>-8.f) {
        part(l,tilted,float3(0,c.head-.39f,c.zR),float3(.86f*c.hw,.23f,.12f),.058f);
        for (int s=-1;s<=1;s+=2)
            part(l,tilted,float3(.52f*c.hw*s,c.head-.035f,c.zR+.012f),float3(.120f,.085f,.065f),.066f);
    }
    if (c.zR2>-8.f) {
        part(l,tilted,float3(0,c.head-.39f,c.zR2),float3(.86f*c.hw,.23f,.12f),.054f);
        for (int s=-1;s<=1;s+=2)
            part(l,tilted,float3(.52f*c.hw*s,c.head-.035f,c.zR2+.012f),float3(.120f,.085f,.065f),.060f);
    }
    if (occupied) {
        // Driver on the left, head forward of the restraint, face in shade.
        Layer head={9,0,0};
        part(head,r,float3(-xs,c.head+.035f,c.zF-.15f),float3(.080f,.105f,.095f),.024f,false);
        part(head,r,float3(-xs,c.head-.045f,c.zF-.135f),float3(.058f,.085f,.062f),.020f,false);
        cover(l,head.t,head.coverage,head.light);
        part(l,r,float3(-xs,c.head-.33f,c.zF-.085f),float3(.215f,.19f,.12f),.034f,false);
    }
}

inline float3 cabin(Ray r, float2 uv, uint pane, float facing, bool occupied, Cabin c) {
    float3 wall=farWall(r,c);
    Layer l={9,0,0};
    seats(l,r,c,occupied);
    // Dash, instrument hood and the cabin mirror.
    part(l,r,float3(0,c.belt-.035f,c.zS+.30f),float3(c.hw*.98f,.13f,.30f),.040f);
    part(l,r,float3(-.43f*c.hw,c.belt+.045f,c.zS+.42f),float3(.22f,.065f,.11f),.022f);
    part(l,r,float3(.02f,c.roof-.075f,c.zH+.10f),float3(.115f,.034f,.028f),.012f);
    float3 colour=float3(1.0f,.975f,.93f)*l.light+
                  float3(.88f,.95f,.97f)*daylight(wall,r,c)*(1-l.coverage);
    float edge=min(min(uv.x,1-uv.x),min(uv.y,1-uv.y));
    float film=pane==0u ? 1.f : pane==1u ? .86f : c.film;
    film*=(.70f+.30f*smoothstep(.01f,.35f,uv.y))*(.50f+.50f*smoothstep(0.f,.07f,edge));
    return float3(.007f,.011f,.015f)+colour*(film*smoothstep(.035f,.61f,facing));
}

inline void decode(thread Pixel& i, constant ViewData& view) {
    // Glass is unjittered. Recover the eye-relative point from the pixel
    // centre and reverse Z for the existing normal and lighting paths.
    float2 s=(i.position.xy*view.viewport.zw-.5f)*float2(2*view.right.w,-2*view.up.w);
    float3 ray=view.forward.xyz+s.x*view.right.xyz+s.y*view.up.xyz;
    float z=view.forward.w/max(i.position.z,1.e-8f);
    bool occupied=i.dynamicObject==1u;
    float k=floor((i.uv.x-kTagBase)*.5f);
    uint slot=uint(clamp(k,0.f,31.f)), style=slot>>2, pane=slot&3u;
    float2 uv=float2(saturate(i.uv.x-kTagBase-2*k),i.uv.y);
    Cabin c=cabinOf(style);
    float3 p=float3(i.colour)+centre;
    float footprint=2*z*view.up.w*view.viewport.w;
    float lod=z*length(ray)/(occupied ? 60.f : 110.f);
    float detail=1-smoothstep(.58f,.96f,max(lod,footprint*12.f));
    // Match the untagged glass colours the mesh carries beyond the switch.
    float g=saturate((p.y-c.belt)/max(.2f,c.roof-c.belt));
    float3 base=c.van && (pane==1u || pane==2u) ? float3(.060f,.075f,.082f)
                : mix(float3(.032f,.040f,.050f),float3(.085f,.100f,.118f),g);
    base=select(base/12.92f,pow((base+.055f)/1.055f,2.4f),base>.04045f);
    if (detail>0) {
        Ray r={p,safeUnit(i.p),clamp(.675f*footprint,.0035f,.06f)};
        float3 n=safeUnit(i.n);
        float shade=1-.36f*saturate(dot(n,view.sun.xyz));
        base=mix(base,shade*cabin(r,uv,pane,-dot(n,safeUnit(ray)),occupied,c),detail);
    }
    i.colour=half3(base);
    i.p=ray*z;
    i.mat=Glass;
}
} // namespace traffic
#endif
