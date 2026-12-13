// Portable arithmetic from the RoadMark fragment path, including its A/B switch.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>

using std::clamp, std::max, std::min;
static float mix(float a, float b, float t) { return a+(b-a)*t; }
static float smoothstep(float a, float b, float x) {
    float t=clamp((x-a)/(b-a),0.f,1.f);
    return t*t*(3.f-2.f*t);
}
#ifdef PEARL_MARK_WEAR
constexpr bool expected=bool(PEARL_MARK_WEAR);
#else
constexpr bool expected=true;
#endif
#include "MarkWear.metal.h"
using namespace markWear;

static float linear(float c) { return std::pow((c+.055f)/1.055f,2.4f); }
static float white(float b, float r) { return pigment(1.f,linear(b),linear(r)); }

struct Stats {
    double sum=0, squares=0;
    int n=0;
    void add(float x) { sum+=x; squares+=x*x; ++n; }
    double mean() const { return sum/n; }
    double sd() const { return std::sqrt(max(0.,squares/n-mean()*mean())); }
};

int main() {
    assert(!enabled(true,false) && !enabled(false,true));
    assert(enabled(false,false)==expected);
    if (!enabled(false,false)) { std::puts("MarkWear off"); return 0; }
    assert(white(.134f,.968f)==0 && white(.115f,.99f)==0 && white(.30f,.85f)==0); // Marsa
    assert(white(.822f,.931f)==0 && white(.645f,.730f)==0); // Marina Court
    assert(pigment(.1f,.8f,.81f)==0);
    const float lane=white(.9f,.93f), fresh=white(.98f,1.f);
    assert(lane==1.f && fresh>0 && fresh<lane);
    assert(gradient2(0,0,0,0,0,0)==0);
    assert(std::isfinite(gradient2(1,1,1,1,1,0)));
    assert(loss(lane,70,0,0,0,1,1,0,0,0,0,0)==.88f);
    assert(loss(lane,70,.5f,0,0,0,0,1,1,1,1,1)>=0);
    for (float width : {.12f,.15f,1.f}) for (float a : {0.f,.7f,2.2f}) {
        float x=std::cos(a)/width, z=std::sin(a)/width;
        // Same ribbon from near normal to grazing incidence, either handedness.
        for (float d : {-.6f,.003f,.027f,.8f}) {
            float g=gradient2(.004f,-.001f,d*.3f,d,.004f*x-.001f*z,d*(.3f*x+z));
            assert(std::abs(g*width*width-1)<.0001f);
        }
    }

    // Synthetic filtered tile channels, not an image or a GPU AA test.
    std::minstd_rand rng(42);
    auto uniform=[&] { return float(rng())/rng.max(); };
    auto field=[&] { return (uniform()+uniform()+uniform()+uniform())*.25f; };
    Stats near, edge, centre, wide, far, middle;
    for (int k=0;k<32768;++k) {
        float a=field(), b=field(), c=field(), d=uniform(), e=field(), f=field(), g=uniform();
        auto sample=[&](float fw,float u,float grad=69.44f,float w=1.f) {
            float v=loss(w,grad,u,fw*std::sqrt(grad),fw,a,b,c,d,e,f,g);
            assert(v>=0.f && v<=.88f);
            return v;
        };
        float u=uniform();
        near.add(sample(.003f,u));
        centre.add(sample(.003f,.5f));
        edge.add(sample(.003f,.02f));
        wide.add(sample(.003f,u,44.44f,fresh));
        middle.add(sample(.08f,u));
        far.add(sample(2.5f,u));
        assert(sample(.005f,-400,1)==sample(.005f,.01f,1)); // world UV, no false edge
        assert(sample(.002f,u,69.44f,0)==0);
        assert(std::abs(sample(.03f,u)-sample(.03001f,u))<.001f);
    }
    std::printf("Linear loss mean/sd  near %.3f/%.3f  mid %.3f/%.3f  far %.3f/%.3f  fresh %.3f/%.3f\n",
                near.mean(),near.sd(),middle.mean(),middle.sd(),far.mean(),far.sd(),wide.mean(),wide.sd());
    assert(near.mean()>.33 && near.mean()<.54 && near.sd()>.19);
    assert(edge.mean()>centre.mean()+.10 && edge.sd()>.16);
    assert(wide.mean()<.13 && wide.sd()<near.sd()*.35);
    assert(std::abs(near.mean()-far.mean())<.04 && std::abs(middle.mean()-far.mean())<.04);
    assert(middle.sd()<near.sd()*.5 && far.sd()<.0001);
}
