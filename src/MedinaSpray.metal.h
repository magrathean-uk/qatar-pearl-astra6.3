#pragma once
// Private Paint UVs, read before interpolation. U carries elapsed flight
// seconds on separate clocks for the five original pools, the ground-level
// Medina Centrale court, clock basin and Porto Arabia entrance. V has a
// family, a five-bit source phase and a half-slot for normalised flight
// progress (or the mobile part of an impact fleck).
#ifdef __METAL_VERSION__
namespace medinaSpray {
#else
#include "Pearl.hpp"
namespace pearl::medinaSpray {
#endif
enum Kind : unsigned { Jet, Drop, Sheet, Foam, Fleck, Ripple, Kinds };
enum : unsigned { Clock = 3296, Splash = 3298, Boulevard = 3300, Code = 3300, Phases = 32 };

// Viva Bahriya shares the Boulevard clock. Invert the 36.44 degree survey
// bearing, then admit only the eight wet centres, never a palm or a path.
inline bool viva(float x,float y,float z) {
    if (!(y>=.68f && y<=2.f && x>707.f && x<741.f && z> -233.f && z< -199.f)) return false;
    float dx=x-723.945f, dz=z+215.842f;
    float u=.80447932f*dx+.59398066f*dz, v=.80447932f*dz-.59398066f*dx;
    int col=int((u+15.f)/7.5f), row=int((v+15.f)/7.5f);
    if (col<0 || col>3 || row<0 || row>3 || ((col+row)&1)!=0) return false;
    u-=(float(col)-1.5f)*7.5f;
    v-=(float(row)-1.5f)*7.5f;
    return u*u+v*v<=.75f*.75f;
}

#ifndef __METAL_VERSION__
inline void mark(Vertex& v, Kind kind, float seconds, int seed, float weight=0) {
    v.u=float(Clock)+seconds;
    v.v=-(Code+unsigned(kind)*Phases+unsigned(seed)%Phases+.5f*weight);
}
inline void ripple(Vertex& v, Vec3 hit, float arrival, int source) {
    Vec3 d=v.p-hit;
    mark(v,Ripple,arrival+length(d)/.72f+.32f*d.x,source);
}
#else
// The instance transform is eye-relative. Check the original world position
// before moving anything, even for an exact UV match outside the five pools.
inline bool site(float3 p) {
    if (p.y<.26f || p.y>3.70f) return false;
    if (p.z>175.f) {
        return p.y<1.55f && ((p.x>97.f && p.x<104.f && p.z>180.f && p.z<197.f) ||
                             (p.x>137.f && p.x<143.f && p.z>187.f && p.z<204.f));
    }
    float2 island=p.xz-float2(141.06f,69.14f), court=p.xz-float2(139.24f,87.36f);
    float2 axis=float2(.9862536f,.165238f); // local bearing .166 rad
    float z=dot(court,float2(-axis.y,axis.x));
    return dot(island,island)<25.f || dot(court,court)<1.12f*1.12f ||
           (abs(dot(court,axis))<1.5f && z>3.f && z<16.f);
}

// The splash court has its own clock, so it never widens the pool guard
// above. A tight static disc round the court drain, from the original world
// position: its 24 flush outlets, the 2.17 m crest and every landing.
inline bool court(float3 p) {
    float2 d=p.xz-float2(120.836f,190.857f);
    return p.y>=-.03f && p.y<=3.70f && dot(d,d)<=9.f;
}

// Sixteen disjoint one-metre discs, including the downwind impacts.
// Undo the slab yaw, fold east and west together and find the nearest
// outlet in the front or rear group (docs/ref/ClockBasin.csv).
inline bool boulevard(float3 p) {
    if (p.x>700.f) return viva(p.x,p.y,p.z);
    // The Porto Arabia welcome sign shares the clock's encoding. Project
    // onto the pavilion chord, then select one of four independent nozzles.
    if (p.x>-1250.f) {
        float2 d=p.xz-float2(-1243.70f,-157.20f);
        float2 axis=float2(.403074f,.915168f);
        float x=abs(dot(d,axis)+.154f), z=dot(d,float2(-axis.y,axis.x));
        float2 delta=float2(x,z)-(x>1.69f ? float2(2.525f,-1.38f) : float2(.849f,-1.17f));
        return p.y>=.74f && p.y<=1.96f && dot(delta,delta)<=.4f*.4f;
    }
    float2 d=p.xz-float2(-1317.5f,-154.f);
    float2 east=float2(.98162455f,-.19082252f);
    float x=abs(dot(d,east)), z=dot(d,float2(-east.y,east.x));
    bool back=x>19.2f;
    float2 delta=float2(abs(x-(back ? 24.f : 14.4f))-2.1f,
                        back ? abs(z+10.15f)-2.35f : abs(z-1.175f)-2.025f);
    return p.y>=.23f && p.y<=3.30f && dot(delta,delta)<=1.f;
}

// Keep the common reject path in registers. Passing the packed Vertex to
// an out-of-line function otherwise forces a thread-local copy on every draw.
__attribute__((always_inline))
inline void animate(thread Vertex& v, device const ObjectData& m, constant ViewData& view) {
    if (v.mat!=Paint || v.u<Clock || v.v>-float(Code) ||
        v.v<=-float(Code+Kinds*Phases) || m.tint.w<.5f) return;
    bool splash=v.u>=Splash && v.u<=Splash+1.5f;
    bool basin=v.u>=Boulevard && v.u<=Boulevard+2.25f;
    if (!splash && !basin && v.u>Clock+1.5f) return;
    float key=-v.v-Code;
    float weight=2.f*fract(key);
    if (weight>1.f) return;
    float3 origin=float3(m.x.w,m.y.w,m.z.w)+view.eyeTime.xyz;
    float3 p=v.p;
    float3 world=origin+m.x.xyz*p.x+m.y.xyz*p.y+m.z.xyz*p.z;
    if (basin ? !boulevard(world) : splash ? !court(world) : !site(world)) return;
    float elapsed=v.u-(basin ? float(Boulevard) : splash ? float(Splash) : float(Clock));

    uint kind=uint(key)/Phases;
    // Reused spouts have different origins, reused crown sectors different
    // bearings. Keep this phase common to every station, break and landing.
    float phase=dot(origin.xz,float2(.317f,.453f))+dot(m.x.xz,float2(.783f,.531f))
                +float(uint(key)%Phases)*.618034f;
    // Both waves make an integer number of turns in 16 s. Reduce the clock
    // before subtracting transit time, so a long drive retains fine glints.
    float t=16.f*fract(view.eyeTime.w/16.f)-elapsed;
    float a=6.2831853f*fract(3.375f*t+phase);
    float b=6.2831853f*fract(5.6875f*t+.73f*phase);
    float crest=.5f+.5f*cos(a), small=.5f+.5f*cos(b);
    float shine=crest*crest*(.47f+.31f*small)+.22f*small*small*small;
    float3 colour=v.c;
    float tilt=0.f;
    if (kind==Jet || kind==Drop) {
        // A short pulse of fullness travels through the filament. The lower
        // fringe stretches down on the bright half of the cycle. Whole rings
        // stay together and the launch and landing rings never move.
        float envelope=smoothstep(0.f,.16f,weight)*(1.f-smoothstep(.87f,1.f,weight));
        float fall=smoothstep(.42f,.74f,weight);
        float slip=sin(a)*fall;
        p+=envelope*float3(.0013f*sin(b),-.009f*slip,.0015f*sin(a));
        // Lathed drops have split normals at their poles. Move them rigidly.
        if (kind==Jet) p+=float3(v.n)*(.0014f*envelope*(shine-.28f));
        tilt=.024f*envelope;
        colour=mix(colour*(.82f-.13f*fall+.12f*small),float3(1.f),
                   (.60f+.28f*fall)*shine);
    } else if (kind==Sheet) {
        tilt=.028f;
        colour=mix(colour*.86f,float3(.94f,.97f,1.f),.51f*shine);
    } else if (kind==Ripple) {
        tilt=.018f;
        colour=mix(colour*.88f,float3(.91f,.96f,1.f),.50f*shine);
    } else {
        // Only tips and free beads move. The skirts stay in the pool.
        p.y-=weight*(1.f-crest);
        colour=mix(colour*(.80f+.14f*small),float3(1.f),.62f*shine);
    }
    // Let a crest catch the existing sky and sun reflections. The vertex
    // paths normalise this local normal after the instance transform.
    v.n=packed_float3(float3(v.n)+tilt*float3(small-.5f,crest-.5f,.5f-small));
    v.p=packed_float3(p);
    v.c=packed_float3(colour);
}
#endif
} // namespace medinaSpray
