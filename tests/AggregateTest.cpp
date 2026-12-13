// Exercise the same scalar stone generator and material response as Metal.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <utility>
#include <vector>
using std::abs, std::cos, std::sin, std::floor, std::max, std::min, std::sqrt;
using uint=std::uint32_t;
[[maybe_unused]] static float sincos(float t,float& c) { c=cos(t); return sin(t); }
static float smoothstep(float a,float b,float x) {
    float t=std::clamp((x-a)/(b-a),0.f,1.f);
    return t*t*(3.f-2.f*t);
}
#include "Aggregate.metal.h"
#include "AggregateRange.hpp"

using namespace aggregate;
static void ranges() {
    using namespace pearl;
    using namespace pearl::render;
    Mesh mesh;
    mesh.v.resize(3);
    mesh.i={0,1,2};
    assert(!hasAsphalt(mesh));
    mesh.v.back().mat=Asphalt;
    assert(hasAsphalt(mesh)); // a mixed mesh, even with a non-road first vertex

    // A distant origin with a rotated, mirrored mesh reaching inside 14 m.
    const Bounds local{{10,0,0},2};
    Instance i{1,{0,0,-49},-1.57079633f,{-3,1,1}};
    auto near=place(i,local).data;
    auto moving=near, far=near;
    moving.tint.w=0;
    far.z.w-=5;
    DrawList list;
    list.add(0,near);
    list.add(1,far);
    list.add(1,moving);
    assert(!nearAsphalt(list,list.batches.back(),local));
    near.tint.w=17; // a static shop bank in a mixed mesh
    list.add(1,near);
    assert(nearAsphalt(list,list.batches.back(),local));

    // Multi-instance batches remain intact. Adjacent candidates share one bind.
    list.add(2,near);
    list.add(3,near);
    AggregateRuns runs;
    runs.add(list.batches[1]);
    runs.add(list.batches[2]);
    assert(runs.change(list.batches[0])==AggregateRuns::Keep);
    assert(runs.change(list.batches[1])==AggregateRuns::Road);
    assert(runs.change(list.batches[2])==AggregateRuns::Keep);
    assert(runs.change(list.batches[3])==AggregateRuns::Plain);

    // A pathological alternating catalogue must retain every road, restore
    // plain shading after the final road and bound the number of changes.
    AggregateRuns alternating;
    for (uint32_t j=0;j<100;j+=2) alternating.add({j,j,1});
    bool road=false;
    int switches=0;
    for (uint32_t j=0;j<100;++j) {
        auto change=alternating.change({j,j,1});
        if (change!=AggregateRuns::Keep) {
            road=change==AggregateRuns::Road;
            ++switches;
        }
        if (j%2==0) assert(road);
    }
    assert(!road && switches<=16);
}

static void eligibility() {
    assert(!enabled(true,false,1024) && !enabled(false,true,1024));
    assert(!enabled(false,false,1) && !enabled(false,false,0));
    auto tint=[](float r,float g,float b,float err=0.f,float up=1.f,float facing=1.f) {
        auto linear=[](float x){return std::pow((x+.055f)/1.055f,2.4f);};
        return road(up,facing,linear(r),linear(g),linear(b),err);
    };
    for (float l:{.16f,.24f,.315f,.37f,.43f}) {
        assert(tint(.985f*l,l,1.03f*l,.001f,.97f));
        assert(!tint(.985f*l,l,1.03f*l,.03f));
        assert(!tint(.985f*l,l,1.03f*l,0,0));
        assert(!tint(.985f*l,l,1.03f*l,0,1,-1));
    }
    assert(!tint(.50f,.495f,.485f));   // Alhambra setts
    assert(!tint(.775f,.48f,.35f));    // Marsa plaza
    assert(!tint(.267f,.277f,.281f));  // Marsa threshold basalt
    assert(!tint(.246f,.759f,.606f));  // Medina splash pad
    assert(!tint(.44f,.44f,.45f));     // plaza
    assert(!tint(.62f,.38f,.32f));     // cycleway
    assert(visibility(.004f,0,0,.010f,4)==1);
    assert(visibility(.001f,0,0,.070f,3)==0);  // almost edge-on
    assert(visibility(.020f,0,0,.020f,4)==0);
    assert(visibility(.001f,0,0,.001f,14)==0);
    for (float height:{1.54f,1.635f}) {
        float prev=1;
        for (int j=20;j<=150;++j) {
            float d=j*.1f, width=d*.00104f, depth=width*d/height;
            float w=visibility(width,0,0,depth,d);
            assert(w>=0 && w<=prev);
            assert(abs(w-visibility(0,width,-depth,0,d))<.0001f);
            if (j==50) assert(w>.85f);
            if (j==110) assert(w==0);
            prev=w;
        }
    }
}

#if PEARL_AGGREGATE
struct Stats {
    double sum=0,sq=0;
    int n=0;
    void add(float v) { sum+=v; sq+=v*v; ++n; }
    double mean() const { return sum/n; }
    double sd() const { return sqrt(max(0.,sq/n-mean()*mean())); }
};
constexpr int side=1024;
static void equal(Chip a, Chip b) {
    assert(a.height==b.height && a.nx==b.nx && a.nz==b.nz && a.mineral==b.mineral);
}
static float unorm(float v) {
    assert(v>=0 && v<=1);
    return std::round(v*255.f)/255.f;
}
static void repeats(const std::vector<Chip>& field) {
    constexpr float metres=float(tileMM)*.001f;
    auto sample=[&](float x,float z) {
        Mapping w=mapping(x,z);
        float area=w.ux*w.vz-w.uz*w.vx;
        assert(area>.8f && area<1.2f);
        auto wrap=[](float t) { return int(floor(t*side/metres))&(side-1); };
        Chip q=field[wrap(z+w.v)*side+wrap(x+w.u)];
        return tone(q.height,q.mineral);
    };
    // A raw repeating texture would score 1 in both directions.
    for (int axis:{0,1}) {
        Stats a,b,ab;
        for (int j=0;j<256;++j) for (int i=0;i<256;++i) {
            float x=i*.031f-384.f,z=j*.033f-770.f;
            float p=sample(x,z),q=sample(x+axis*metres,z+(1-axis)*metres);
            a.add(p); b.add(q); ab.add(p*q);
        }
        double corr=(ab.mean()-a.mean()*b.mean())/(a.sd()*b.sd());
        std::printf("one tile along %c: tone correlation %+.4f\n",axis?'x':'z',corr);
        assert(abs(corr)<.08);
    }
}
static void material() {
    Stats relief,exposed,toneStats,roughness,sx,sz;
    int coarse=0,fines=0,polished=0,slopes=0,consistent=0;
    std::vector<Chip> field(side*side);
    for (int z=0;z<side;++z) for (int x=0;x<side;++x) {
        float u=(x+.5f)/side,v=(z+.5f)/side;
        Chip c=form(u,v);
        if (x<8) equal(c,form(u+1,v));
        if (z>=side-8) equal(c,form(u,v-1));
        if (x==z) equal(c,form(u,v));
        // Analytic slope must point downhill. A small fraction of probes
        // straddle a face boundary where the derivative is discontinuous.
        if (x%8==0 && z%8==0 && c.height>0) {
            constexpr float e=1.f/131072.f;
            float dx=(form(u-e,v).height-form(u+e,v).height)/(2.f*e*float(tileMM));
            float dz=(form(u,v-e).height-form(u,v+e).height)/(2.f*e*float(tileMM));
            ++slopes;
            if (abs(dx-c.nx)<.003f && abs(dz-c.nz)<.003f) ++consistent;
        }
        Chip large=lay({0,0,0,.32f},u,v,100);
        if (c.height>large.height) ++fines;
        else if (c.height>0) ++coarse;
        Chip q={unorm(c.height/1.28f),unorm(c.nx+.5f)-.5f,unorm(c.nz+.5f)-.5f,unorm(c.mineral)};
        field[z*side+x]=q;
        relief.add(q.height); exposed.add(q.mineral);
        sx.add(q.nx); sz.add(q.nz);
        float change=tone(q.height,q.mineral);
        assert(change>-.25f && change<.48f);
        toneStats.add(change);
        assert(finish(.641f,q.mineral,1)>=.641f && finish(.885f,q.mineral,1)<.99f);
        assert(finish(.81f,q.mineral,0)==.81f);
        float rough=finish(.81f,q.mineral,1);
        roughness.add(rough);
        if (rough<.73f) ++polished;
    }
    std::printf("coarse %.3f fine %.3f exposed facets %.3f, mean relief %.5f mineral %.5f\n",
                double(coarse)/relief.n,double(fines)/relief.n,double(polished)/relief.n,relief.mean(),exposed.mean());
    std::printf("tone mean %+.5f sd %.5f, roughness %.4f +/- %.4f, mean slope %.5f %.5f\n",
                toneStats.mean(),toneStats.sd(),roughness.mean(),roughness.sd(),sx.mean(),sz.mean());

    // Box averages in texture space approximate successively longer
    // footprints. These measure channel survival, not the GPU sampler.
    auto box=[&](int w,int h) {
        Stats tones,slopes;
        for (int z=0;z<=side-h;z+=h) for (int x=0;x<=side-w;x+=w) {
            float t=0,s=0;
            for (int j=0;j<h;++j) for (int i=0;i<w;++i) {
                Chip q=field[(z+j)*side+x+i];
                t+=tone(q.height,q.mineral);
                s+=q.nx;
            }
            tones.add(t/(w*h)); slopes.add(s/(w*h));
        }
        std::printf("%d x %d texels: tone sd %.4f, horizontal slope sd %.4f\n",w,h,tones.sd(),slopes.sd());
        return std::pair(tones.sd(),slopes.sd());
    };
    auto close=box(3,8),mid=box(6,20),far=box(32,32);
    assert(coarse>.22*relief.n && coarse<.65*relief.n);
    assert(fines>.12*relief.n && fines<.45*relief.n);
    assert(slopes>8000 && consistent>.95*slopes);
    assert(polished>.003*relief.n && polished<.06*relief.n);
    assert(abs(toneStats.mean())<.004 && toneStats.sd()>.06 && toneStats.sd()<.16);
    assert(abs(roughness.mean()-.81)<.006 && roughness.sd()>.01);
    assert(abs(sx.mean())<.003 && abs(sz.mean())<.003 && abs(sx.sd()-sz.sd())<.01);
    assert(close.first>.025 && close.first<.09 && close.second>.02);
    assert(mid.first<close.first && mid.second<close.second);
    assert(far.first<.014 && far.second<.01);
    repeats(field);
}
#endif

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    ranges();
    eligibility();
#ifdef EXPECT_OFF
    assert(!enabled(false,false,1024));
    std::puts("Aggregate off");
#else
    assert(enabled(false,false,1024));
    material();
#endif
}
