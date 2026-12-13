#pragma once
#include "DriveLightTypes.h"

// Once per optical centre, not per pixel. Trace only nearby obstructions
// against the existing overhead field. Keep a compact angular profile:
// forward distance in 20 cm units and coverage. Concentrate rays near
// the axis, where a degree subtends the most road at the end of the beam.
kernel void driveBlockers(constant ViewData& v [[buffer(0)]],
                          constant DriveLightBuffer& b [[buffer(7)]],
                          device uchar2* stops [[buffer(8)]],
                          depth2d<float> overhead [[texture(0)]],
                          texture2d<float> top [[texture(1)]],
                          uint2 id [[thread_position_in_grid]]) {
    constant DriveLight& car=b.lights.cars[id.y/2];
    float side=(id.y&1u) ? 1.f : -1.f;
    bool rear=id.x>=DriveHeadRays;
    float4 lens=rear ? car.rear : car.head;
    float column=rear ? float(id.x-DriveHeadRays) : float(id.x);
    float t=(column+.5f)*(2.f/float(rear ? DriveTailRays : DriveHeadRays))-1.f;
    float slope=(rear ? 2.8f : .72f)*t/(2.f-abs(t));
    float3 start=lens.xyz-v.eyeTime.xyz+car.right.xyz*(side*lens.w);
    float3 dir=(rear ? -car.forward.xyz : car.forward.xyz)+car.right.xyz*slope
              -car.up.xyz*(rear ? .075f : .012f);
    constant SunMap& map=v.cascades[Overhead];
    float3 origin=inLight(start,map);
    float3 delta=float3(dot(map.u.xyz,dir),dot(map.v.xyz,dir),dot(map.z.xyz,dir));
    float range=0, strength=0;
    // Start beyond the bonnet. Ignore high canopies and deck ceilings.
    for (float d=.38f;d<(rear ? 6.f : 46.f);d+=min(.32f,.105f+.006f*d)) {
        float3 q=origin+d*delta;
        float edge=max(abs(q.x),abs(q.y));
        if (edge>=1.f) continue;
        float2 uv=q.xy*float2(.5f,-.5f)+.5f;
        float h=(q.z-overhead.sample(nearest,uv,level(0)))*map.size.w;
        float hit=smoothstep(.015f,.22f,h)*(1.f-smoothstep(2.52f,3.65f,h));
        // Narrow masonry seen from above can be much higher than a car.
        // Keep the path open below a broad roof or a palm crown.
        if (h>2.52f) {
            uint m=uint(round(top.sample(nearest,uv,level(0)).a*255.f));
            if (m==Concrete || m==Stone || m==Stucco) {
                float2 step=delta.xy*float2(.5f,-.5f);
                float before=overhead.sample(nearest,uv-step,level(0));
                float after=overhead.sample(nearest,uv+step,level(0));
                float span=(q.z-min(before,after))*map.size.w;
                hit=max(hit,1.f-smoothstep(1.f,2.5f,span));
            }
        }
        hit*=1.f-smoothstep(.84f,.99f,edge);
        hit*=1.f-smoothstep(39.f,46.f,d);
        if (hit>strength) { range=d; strength=hit; }
        if (strength>.995f) break;
    }
    stops[id.y*DriveRays+id.x]=uchar2(round(float2(range*5.f,strength*255.f)));
}

namespace drive {
// Filter the visibility comparisons, never the blocker distances. The
// facing panel stays lit and casts a soft shadow on more distant ground.
inline float visible(device const uchar2* profile, float slope, float z, bool rear) {
    float width=float(rear ? DriveTailRays : DriveHeadRays);
    float u=slope*2.f/((rear ? 2.8f : .72f)+abs(slope));
    float p=clamp((u*.5f+.5f)*width-.5f,0.f,width-1.001f);
    uint k=uint(p);
    float2 a=float2(profile[k]), b=float2(profile[k+1]);
    float2 gap=z-.2f*float2(a.x,b.x);
    float2 cover=smoothstep(float2(.15f),float2(.54f+.014f*z),gap)*float2(a.y,b.y);
    return 1.f-mix(cover.x,cover.y,fract(p))*(.975f/255.f);
}

// Slopes in car space. A wide foreground skirt and two narrower hot
// spots blend into a continuous dipped band. The right side of each
// cut-off rises gently towards the pavement (right-hand traffic).
inline float projector(device const uchar2* profile, float x, float y, float z,
                       float side, bool sign) {
    float slope=x/z;
    if (abs(slope)>=.72f || abs(x)>=16.f) return 0;
    float aim=.021f+side*.043f;
    float across=slope-aim;
    float lift=.019f*smoothstep(.015f,.27f,slope);
    float edge=(lift-.015f)*z;
    float penumbra=.074f+.021f*z;
    float dipped=1.f-smoothstep(edge-penumbra,edge+penumbra,y);
    // A small amount of light above the cut-off returns from the sign
    // sheeting. This response is confined to the existing Sign material.
    if (sign) dipped=max(dipped,.48f*(1.f-smoothstep(.033f,.19f,y/z)));
    if (dipped<=0) return 0;
    float core=exp2(-sq(across/(.092f+.135f/z)));
    float skirt=exp2(-sq(across/.325f));
    float shape=(.67f*core+.43f*skirt)*(1.f-smoothstep(.46f,.72f,abs(slope)));
    shape*=1.f-smoothstep(11.f,16.f,abs(x));
    return shape*dipped*visible(profile,slope,z,false);
}

inline float tail(device const uchar2* profile,float x,float y,float z) {
    float width=.54f+.38f*z;
    float shape=exp2(-sq(x/width)-sq((y+.34f*z)/1.26f))*(1.f-smoothstep(2.6f,4.f,abs(x)));
    return shape*visible(profile+DriveHeadRays,x/z,z,true);
}

inline float3 spill(constant DriveLightBuffer& b, device const uchar2* stops,
                    float3 world, float3 n, float3 eye, float3 base, uint m, float ao) {
    if (!b.lights.count || m==Interior || m==Glass || m==Facade || m==Lamp || m==Water || m==Count)
        return 0;
    float2 cell=floor((world.xz-b.grid.xy)*b.grid.z);
    uint mask=uint(b.grid.w);
    if (all(cell>=0) && all(cell<float(DriveCells)))
        mask=b.mask[uint(cell.y)*DriveCells+uint(cell.x)];
    if (!mask) return 0;
    bool road=m==Asphalt || m==RoadMark;
    float white=0, red=0, glint=0;
    while (mask) {
        uint index=ctz(mask);
        mask&=mask-1;
        constant DriveLight& car=b.lights.cars[index];
        device const uchar2* left=stops+index*(2*DriveRays);
        float3 d=world-car.head.xyz;
        float z=dot(d,car.forward.xyz);
        if (z<=.12f) {
            // Tail light is confined to the space behind the rear lenses.
            // Neither half-space contains the source vehicle's own cabin.
            float3 r=world-car.rear.xyz;
            float back=-dot(r,car.forward.xyz);
            if (back<=.05f || back>=6.f) continue;
            float y=dot(r,car.up.xyz), x=dot(r,car.right.xyz);
            if (abs(y)>=3.f || abs(x)>=4.f+car.rear.w) continue;
            float pair=tail(left,x+car.rear.w,y,back)+tail(left+DriveRays,x-car.rear.w,y,back);
            float strength=smoothstep(.05f,.57f,back)*(1.f-smoothstep(2.f,6.f,back));
            strength*=1.f-smoothstep(1.9f,3.f,abs(y));
            float face=saturate(dot(n,-safeUnit(r)));
            red+=pair*strength*car.up.w*car.right.w*(.21f+.79f*face)/(1.f+.17f*back*back);
            continue;
        }
        if (z>=float(DriveReach)) continue;
        float x=dot(d,car.right.xyz), y=dot(d,car.up.xyz);
        if (abs(x)>=car.head.w+min(16.f,.72f*z) || abs(y)>=5.f ||
            y<-.65f*z || y>.08f+z*(m==Sign ? .19f : .026f)) continue;
        float pair=projector(left,x+car.head.w,y,z,-1.f,m==Sign)
                  +projector(left+DriveRays,x-car.head.w,y,z,1.f,m==Sign);
        if (pair<=0) continue;
        float focus=smoothstep(.12f,1.2f,z)*smoothstep(-.65f,-.112f,y/z);
        focus*=(1.f-smoothstep(43.f,float(DriveReach),z))*(1.f-smoothstep(3.2f,5.f,abs(y)));
        float flux=pair*focus*car.right.w*car.forward.w*(1.14f/(1.f+sq(z/34.f)));
        float3 l=-safeUnit(d);
        float face=saturate(dot(n,l));
        // Road aggregate and paint return light at grazing incidence. On
        // vertical faces retain directionality, including side-on kerbs.
        float diffuse=.055f+.945f*sqrt(face);
        if (m==Leaves) diffuse=.14f+.5f*abs(dot(n,l));
        if (night::ground(m)) diffuse=mix(diffuse,road ? 1.f : .65f,smoothstep(.53f,.9f,n.y));
        white+=flux*diffuse;
        if (road || m==Paint || m==Chrome || m==Metal) {
            float3 h=safeUnit(eye+l);
            float width=road ? .028f : .009f;
            float reflection=sq(width/(width+1.f-saturate(dot(n,h))));
            glint+=flux*reflection*(road ? .037f : .13f)*smoothstep(0.f,.08f,face);
        }
    }
    float albedo=1.f;
    if (m==RoadMark) albedo=1.48f;
    else if (m==Sign) albedo=2.15f;
    else if (m==Paint || m==Grass || m==Leaves) albedo=.62f;
    else if (m==Chrome || m==Metal) albedo=.28f;
    else if (m!=Asphalt) albedo=.81f;
    float3 cool=float3(.87f,.955f,1.055f);
    float3 light=base*albedo*(cool*white+float3(1.04f,.023f,.011f)*red)+cool*glint;
    return light*(.54f+.46f*ao)/(1.f+.42f*light);
}
} // namespace drive
