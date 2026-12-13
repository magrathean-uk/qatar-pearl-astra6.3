// Intersect the real uploaded triangles, including the two junction mouths.
#include "Landscape.hpp"
#include "Map.hpp"
#include "MarsaGrade.hpp"
#include "Roads.hpp"
#include "RenderScene.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
using namespace pearl;
using namespace marsa_span;
int failures=0;
void check(bool ok,const char* what,float s=0,float d=0) {
    if (!ok && ++failures<16) std::printf("FAIL %s at %.3f %+.3f\n",what,s,d);
}
struct Face {
    Vec3 v[3]; // (s, height, d)
    unsigned mat;
    Color c;
    bool near,far;
};
using Faces=std::vector<Face>;
Faces local(const Scene& scene) {
    Faces out;
    for (const auto& i:scene.objects) {
        if (length(point(-132,0)-i.p)>400) continue;
        const Mesh& m=scene.meshes[i.mesh];
        for (size_t k=0;k<m.i.size();k+=3) {
            const auto& a=m.v[m.i[k]];
            Face f{{},a.mat,a.c,i.nearD==0,i.farD>4000};
            for (int j=0;j<3;++j) {
                Vec3 p=m.v[m.i[k+j]].p+i.p;
                f.v[j]={station(p),p.y,lateral(p)};
            }
            if (std::any_of(f.v,f.v+3,[](Vec3 v){ return v.x>-232 && v.x<-36 && std::abs(v.z)<18; }))
                out.push_back(f);
        }
    }
    return out;
}
struct Span { float a,b; };
std::vector<Span> bands(const Faces& faces,float s,unsigned mat,bool far) {
    std::vector<Span> hits;
    for (const auto& f:faces) {
        if (mat!=f.mat || !(far ? f.far : f.near)) continue;
        Span p{99,-99};
        for (int j=0;j<3;++j) {
            Vec3 a=f.v[j], b=f.v[(j+1)%3];
            if ((s<a.x)==(s<b.x)) continue;
            float d=a.z+(b.z-a.z)*(s-a.x)/(b.x-a.x);
            p.a=std::min(p.a,d); p.b=std::max(p.b,d);
        }
        if (p.a<p.b) hits.push_back(p);
    }
    std::sort(hits.begin(),hits.end(),[](Span a,Span b){return a.a<b.a;});
    std::vector<Span> joined;
    for (auto p:hits) {
        if (joined.empty() || p.a>joined.back().b+.001f) joined.push_back(p);
        else {
            if (mat==Asphalt && s>-210 && s<-48) {
                float overlap=std::min({p.b,joined.back().b,8.f})-std::max(p.a,-7.24f);
                check(overlap<.002f,"overlapping asphalt",s,p.a);
            }
            joined.back().b=std::max(joined.back().b,p.b);
        }
    }
    return joined;
}
bool covered(const std::vector<Span>& a,float lo,float hi) {
    for (auto x:a) if (x.a<=lo+.002f && x.b>=hi-.002f) return true;
    return false;
}
void handoff(const Scene& roads) {
    // The renderer switches on the distance to the transformed bounds
    // centre. Equal centres and contiguous ranges avoid holes or double draws.
    int pairs=0;
    for (const auto& i:roads.objects) {
        if (i.nearD==0) continue;
        const auto& m=roads.meshes[i.mesh];
        bool street=std::any_of(m.v.begin(),m.v.end(),[&](const Vertex& v){
            Vec3 p=v.p+i.p;
            return v.mat==Asphalt && station(p)>-209 && station(p)<-50 && std::abs(lateral(p))<6;
        });
        if (!street) continue;
        auto centre=render::place(i,render::bounds(m)).world.centre;
        bool pair=false;
        for (auto& j:roads.objects) if (!j.nearD && j.farD==i.nearD && length(j.p-i.p)<1) {
            auto q=render::place(j,render::bounds(roads.meshes[j.mesh])).world.centre;
            if (length(q-centre)<.0001f) pair=true;
        }
        check(pair,"road LOD handoff",station(centre),lateral(centre));
        pairs+=pair;
    }
    check(pairs>=2,"missing LOD pairs");
    std::printf("%d paired road chunks\n",pairs);
}
void sections(const Faces& faces,const RoadFootprint& footprint,bool far) {
    // Independent measurements away from the flared side-street returns.
    struct Expected { float s, left, west, east, right; };
    for (auto [s,l,w,e,r]:{
        Expected{-205,-7.24f,-.96f,1.08f,7.36f}, {-178,-7.24f,-.96f,1.08f,7.36f},
        {-160,-7.24f,-.96f,1.08f,7.36f}, {-120,-6.30f,-.735f,1.034f,7.71f},
        {-102,-5.56f,-.56f,1,7.98f}, {-67,-5.4f,-.52f,.99f,8.04f}}) {
        auto road=bands(faces,s,Asphalt,far);
        for (Span lane:{Span{l,w},{e,r}}) {
            bool found=false;
            for (auto x:road)
                if (std::abs(x.a-lane.a)<.025f && std::abs(x.b-lane.b)<.025f) found=true;
            check(found,"kerb-to-kerb section",s,lane.a);
            for (float d:{lane.a+.08f,lane.b-.08f}) {
                auto q=point(s,d);
                check(footprint.onCarriageway(q.x,q.z),"shoulder in road footprint",s,d);
            }
        }
        check(covered(bands(faces,s,Grass,far),w+.16f,e-.16f),"continuous centre turf",s);
        auto stone=bands(faces,s,Stone,far);
        check(covered(stone,w,w+.13f) && covered(stone,e-.13f,e),"slim kerbs",s);
        if (s>=-98) continue;
        auto paint=bands(faces,s,RoadMark,far);
        check(!covered(paint,w-.40f,w-.37f) && !covered(paint,e+.37f,e+.4f),"gap between stripes",s);
        for (float d:{w-.455f,w-.32f,e+.32f,e+.455f})
            check(covered(paint,d-.02f,d+.02f),"double ochre markings",s,d);
        check(covered(bands(faces,s,Concrete,far),r-.4f,r-.05f),"east gutter",s,r);
        check(covered(bands(faces,s,Concrete,far),l+.05f,l+.4f),"west gutter",s,l);
    }
    for (float s:{-199.f,-144.f}) {
        for (float ds:{-.2f,0.f,.2f}) {
            auto channel=bands(faces,s+ds,Concrete,far);
            check(covered(channel,1.1f,7.34f) && covered(channel,-7.22f,-.98f),"full cross drain",s+ds);
        }
        for (float ds:{-.35f,.35f})
            check(!covered(bands(faces,s+ds,Concrete,far),3,5),"cross drain ends",s+ds);
    }
    for (float s:{-205.f,-190.f,-177.f}) {
        auto lawn=bands(faces,s,Grass,far);
        check(covered(lawn,7.61f,10.9f) && covered(lawn,-10.1f,-7.5f),"shop lawns",s);
        auto edge=bands(faces,s,Paint,far);
        check(covered(edge,7.37f,7.58f) && covered(edge,-7.47f,-7.25f),"painted edging",s);
    }
    for (auto [s,lo,hi]:{std::array{-215.f,4.f,12.f},{-168.1f,4.f,12.f},
                             {-166.2f,-12.f,-4.f},{-150.6f,-11.f,11.f}}) {
        check(covered(bands(faces,s,Asphalt,far),lo,hi),"open access",s);
        for (auto mat:{Grass,Stone,Paint,Pavers}) for (auto b:bands(faces,s,mat,far))
            check(b.a>=hi || b.b<=lo,"raised surface in shop entrance",s,b.a);
    }
    // Sample both passages through every seam, including the full work area.
    int samples=0;
    for (float s=-209.91f;s<-48;s+=.24f) {
        ++samples;
        float t=std::clamp((s+143)/45.f,0.f,1.f);
        Span east{1.08f-.09f*t+.045f,7.36f+.68f*t-.05f};
        Span west{-7.24f+1.84f*t+.055f,-.96f+.44f*t-.045f};
        auto road=bands(faces,s,Asphalt,far);
        for (auto lane:{east,west})
            check(covered(road,lane.a,lane.b),"continuous asphalt",s,lane.a);
        for (auto mat:{Stone,Pavers,Grass,Paint,Leaves,Metal}) for (auto b:bands(faces,s,mat,far))
            for (auto lane:{east,west})
                check(b.a>=lane.b || b.b<=lane.a,"raised edge in lane",s,b.a);
        if (s>=-83 && s<=-73) check(covered(road,1,2.7f),"worker, ladder and cone",s);
    }
    std::printf("%s mesh, %d transverse sections on both approaches\n",far ? "far" : "near",samples);
}

// Distance to the actual uploaded asphalt triangles, including the curved
// junction fillets. Checking only the OSM lanes misses the old lamp positions.
float distance(const Face& f,Vec3 p) {
    float low=99, high=-99, best=99;
    for (int j=0;j<3;++j) {
        Vec3 v=f.v[(j+1)%3]-f.v[j], w=p-f.v[j];
        w.y=v.y=0;
        float side=cross(v,w).y;
        low=std::min(low,side); high=std::max(high,side);
        if (dot(v,v)>0) best=std::min(best,length(w-v*std::clamp(dot(w,v)/dot(v,v),0.f,1.f)));
    }
    return low<0 && high>0 ? best : 0;
}
void clearance(const Scene& land,const Faces& faces) {
    float least=99,headroom=99;
    int palms=0,lamps=0,trees=0;
    for (const auto& obj:landscapeSolids()) {
        float s=station(obj.p), d=lateral(obj.p);
        if (s<=-228 || s>=-48 || std::abs(d)>=14) continue;
        float gap=99;
        for (const auto& f:faces) if (f.mat==Asphalt)
            gap=std::min(gap,distance(f,{s,0,d})-obj.radius);
        check(gap>.24f,"solid clearance to both road meshes",s,d);
        if (s<=-214) continue;
        bool lamp=obj.kind==LandscapeSolidKind::Lamp;
        lamps+=lamp; palms+=obj.kind==LandscapeSolidKind::PalmTrunk;
        trees+=obj.kind==LandscapeSolidKind::Trunk;
        least=std::min(least,gap);
        for (bool far:{false,true}) {
            bool seated=covered(bands(faces,s,Grass,far),d-.04f,d+.04f);
            if (lamp) seated|=covered(bands(faces,s,Pavers,far),d-.04f,d+.04f);
            check(seated,"lamp or tree off verge",s,d);
        }
    }
    check(lamps==13 && palms==16 && trees==4,"preserve all lamps, palms and shade");
    // Bin by metre, then test the lower foliage and pole silhouettes
    // against real triangles, including shoulders outside the lane graph.
    std::array<std::vector<const Face*>,170> bins;
    for (const auto& f:faces) if (f.mat==Asphalt) {
        int a=int(std::min({f.v[0].x,f.v[1].x,f.v[2].x})+215);
        int b=int(std::max({f.v[0].x,f.v[1].x,f.v[2].x})+215);
        for (int k=std::max(0,a);k<=std::min(169,b);++k) bins[k].push_back(&f);
    }
    int over=0;
    for (const auto& i:land.objects) {
        if (station(i.p)<-218 || station(i.p)>-45 || std::abs(lateral(i.p))>16) continue;
        auto rot=render::rotation(i.yaw,i.pitch,i.roll);
        for (const auto& v:land.meshes[i.mesh].v) {
            auto p=i.p+rot*Vec3{v.p.x*i.scale.x,v.p.y*i.scale.y,v.p.z*i.scale.z};
            float s=station(p),d=lateral(p);
            if (s>=-83 && s<=-73 && d>=1 && d<=2.7f) headroom=std::min(headroom,p.y);
            if (s<=-214 || s>=-48 || p.y>3.2f || std::abs(d)>14) continue;
            for (auto f:bins[int(s+215)]) if (distance(*f,{s,0,d})==0) {
                if (++over<6) std::printf("low mesh %u at %.3f %+.3f y%.3f from %.2f %+.2f\n",
                                           v.mat,s,d,p.y,station(i.p),lateral(i.p));
                break;
            }
        }
    }
    check(over==0,"low mesh in lane");
    check(headroom>4.5f && headroom<20,"work aisle clearance");
    std::printf("%d lamps, %d palms, %d shade trees, minimum solid gap %.3f m, ladder %.3f m, %d intrusions\n",
                lamps,palms,trees,least,headroom,over);
}
} // namespace

int main() {
    auto map=loadMap("assets/pearl.map");
    Scene roads,land;
    auto st=buildRoadsStats(roads,map);
    auto faces=local(roads);
    std::printf("road bytes %zu, local triangles %zu\n",st.bytes,faces.size());
    check(st.bytes<98u*1024*1024,"road budget");
    handoff(roads);
    RoadFootprint footprint(map);
    for (bool far:{false,true}) sections(faces,footprint,far);
    int dark=0,light=0,lines=0;
    for (auto& f:faces) {
        Vec3 p=(f.v[0]+f.v[1]+f.v[2])/3;
        if (p.x<-210 || p.x>-48 || std::abs(p.z)>8.2f) continue;
        if (f.mat==Asphalt) check(p.y<.001f,"floating repair patch",p.x,p.z);
        if (f.mat==RoadMark && std::abs(p.z)<3) {
            ++lines;
            check(p.y>.004f && p.y<.015f && f.c.x>1.16f*f.c.y && f.c.y>1.5f*f.c.z,"seated ochre",p.x,p.z);
        }
        if (f.mat==Paint && p.x<-173) { dark+=f.c.x<.24f; light+=f.c.x>.75f; }
    }
    check(dark>70 && light>70 && lines>80,"both kerb colours and edge paint");
    buildLandscape(land,map);
    clearance(land,faces);
    std::printf("check-street110 %d failures\n",failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
