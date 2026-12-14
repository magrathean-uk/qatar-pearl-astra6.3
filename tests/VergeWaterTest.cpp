// The same scalar mask as the Metal material, checked against Roads' kerb feet.
#include "Map.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace pearl;
using std::abs, std::max, std::min, std::floor, std::sin, std::cos;
using uint=unsigned int;
static float smoothstep(float lo,float hi,float x) {
    float t=std::clamp((x-lo)/(hi-lo),0.f,1.f);
    return t*t*(3.f-2.f*t);
}
#ifndef PEARL_VERGE_WATER
constexpr bool expected=true;
#else
constexpr bool expected=PEARL_VERGE_WATER!=0;
#endif
#include "VergeWater.metal.h"
using namespace vergeWater;

#if PEARL_VERGE_WATER
static void checkKerbs() {
    const auto map=loadMap("assets/pearl.map");
    Scene roads;
    buildRoads(roads,map);
    float worst=0;
    int north=0,island=0,gutter=0;
    for (const auto& o:roads.objects) {
        if (o.nearD || o.yaw) continue;
        const auto& mesh=roads.meshes[o.mesh];
        for (const auto& v:mesh.v) {
            Vec3 p=v.p+o.p;
            if (!bounds(p.x,p.z)) continue;
            Station q=station(p.x,p.z);
            if (q.u<2.6f || q.u>6.3f || q.s< -10.f || q.s>9.6f) continue;
            if (v.mat==Concrete && eligible(v.mat,p.y,v.n.y,false,false)) ++gutter;
            if (v.mat!=Stone || abs(p.y)>.0001f || abs(v.n.y)>.1f) continue;
            worst=max(worst,abs(kerb(q.u,q.s)));
            ++(q.s>0 ? north : island);
        }
    }
    std::printf("Street 201, %d island and %d north kerb vertices, %.3f m worst error, %d gutter vertices\n",
                island,north,worst,gutter);
    assert(north>=8 && island>=16 && gutter>0 && worst<.055f);
}

static void checkMask() {
    // Centre of the Q_0875 reflection of the far post, 18 cm above its foot.
    Vec3 eye{-386.5976f,1.1057f,-756.3856f},virtualPost{-378.367f,-.18f,-772.278f};
    auto p=eye+(virtualPost-eye)*(eye.y/(eye.y-virtualPost.y));
    assert(footprint(station(p.x,p.z),Asphalt,.5f,.5f).film>.9f);
    assert(footprint({3.05f,-6.2f},Concrete,.5f,.5f).film>.75f);
    assert(footprint({3.67f,-9.36f},Asphalt,.5f,.5f).film>.5f);
    assert(footprint({2.44f,-5.32f},Asphalt,.5f,.5f).damp>.8f);
    assert(footprint({3.31f,5.1f},Stone,.5f,.5f).damp>.9f);
    assert(footprint({3.18f,5.1f},Asphalt,.5f,.5f).film==0.f);
    for (Vec3 outlet : {Vec3{-381.20f,.132f,-765.28f}, {-377.24f,.134f,-780.12f},
                        {-378.20f,.134f,-776.80f}, {-376.84f,.135f,-774.48f},
                        {-375.12f,.129f,-775.96f}}) {
        auto w=footprint(station(outlet.x,outlet.z),Grass,.5f,.5f);
        assert(w.damp>0.f && w.film==0.f);
    }
    // Same 40 mm lattice as the survey. Include extremes of both filtered
    // channels and generous dry surrounds. Integrate only outside the stone.
    for (float noise : {0.f,.5f,1.f}) {
        double area=0,corner=0;
        for (int j=-480;j<=400;++j) for (int i=-350;i<=350;++i) {
            float x=-378.f+.04f*i,z=-767.f+.04f*j;
            Station q=station(x,z);
            Wet w=footprint(q,Asphalt,noise,noise);
            assert(w.damp>=0.f && w.damp<=1.f && w.film>=0.f && w.film<=w.damp+.0001f);
            if (w.damp>0.f) assert(bounds(x,z) && q.u>1.85f && q.u<7.75f && q.s>-10.9f && q.s<9.65f);
            if (w.film>0.f) assert(q.u>2.58f && q.u<5.6f && q.s<-.65f);
            if (kerb(q.u,q.s)>=0.f) {
                area+=w.film*.0016;
                if (q.s< -6.f) corner+=w.film*.0016;
            }
        }
        std::printf("Noise %.1f, estimated film %.2f m2 including %.2f m2 on southern return\n",noise,area,corner);
        assert(area>2. && area<8. && corner<area*.45);
    }
}

static void checkFace() {
    // Dry stone, the chalky lip and the top strip stay untouched.
    assert(kerbFace(.3f,.05f,0.f,.5f,.5f,.001f).tint==0.f);
    assert(kerbFace(.3f,.115f,1.f,.5f,.5f,.001f).streak==0.f);
    double sharp=0,soft=0,seam=0,mid=0,lo=1,hi=0;
    int n=0,ns=0,nm=0;
    for (int i=0;i<4000;++i) for (int k=0;k<12;++k) {
        float a=-2.f+.001f*i,y=.0095f*k;
        for (float noise : {0.f,.5f,1.f}) {
            Face f=kerbFace(a,y,1.f,noise,noise,.001f),g=kerbFace(a,y,1.f,noise,noise,.1f);
            assert(f.tint>=0.f && f.tint<=1.f && f.streak>=0.f && f.streak<=.7f);
            assert(g.streak>=0.f && g.streak<=.7f);
            sharp+=f.streak; soft+=g.streak; ++n;
            if (y>.06f) { lo=min(lo,(double)g.streak); hi=max(hi,(double)g.streak); }
            float j=abs(a-std::round(a));
            if (j<.1f) { seam+=f.streak; ++ns; } else if (j>.35f) { mid+=f.streak; ++nm; }
        }
    }
    sharp/=n; soft/=n; seam/=ns; mid/=nm;
    std::printf("Kerb face streaks, mean %.3f sharp %.3f filtered, joints %.3f mid %.3f, filtered upper range %.3f\n",
                sharp,soft,seam,mid,hi-lo);
    // Filtering keeps the mean, joints carry longer dribbles, far faces stay smooth.
    assert(abs(soft-sharp)<.35*sharp && sharp>.05 && sharp<.4);
    assert(seam>1.3*mid && hi-lo<.25);
}
#endif

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    for (uint m=0;m<=Count;++m) {
        float y=m==Grass ? .134f : m==Concrete ? .005f : 0.f;
        assert(!eligible(m,y,1.f,true,false) && !eligible(m,y,1.f,false,true));
        bool target=m==Asphalt || m==Concrete || m==Grass || m==Stone;
        assert(eligible(m,y,1.f,false,false)==(expected && target));
        assert(!eligible(m,.17f,1.f,false,false));
    }
    assert(!eligible(Asphalt,0.f,.6f,false,false) && !eligible(Asphalt,.01f,1.f,false,false));
    assert(!eligible(Concrete,.124f,1.f,false,false));
    assert(sheen(.56f)==0.f && sheen(.641f)==0.f && sheen(.145f)==1.f);
#if PEARL_VERGE_WATER
    checkMask();
    checkFace();
    checkKerbs();
#else
    std::puts("Verge runoff disabled");
#endif
}
