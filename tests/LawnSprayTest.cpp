// Exercise the same shots and ray solve as develop on the actual Street 201 grass.
#include "LawnSpray.metal.h"
#include "Roads.hpp"
#include <cstdio>
#include <cstdlib>

using namespace pearl;
namespace ls = pearl::lawnSpray;

namespace {
struct Face { Vec3 a, b, c; uint32_t material; };
std::vector<Face> faces;

void collect() {
    Scene scene;
    buildRoads(scene,loadMap("assets/pearl.map"));
    for (const auto& o : scene.objects) {
        if (o.nearD || o.yaw || o.farD<1000) continue; // near road skin, as in DrivewayTurfTest
        const Mesh& mesh=scene.meshes[o.mesh];
        for (size_t k=0; k<mesh.i.size(); k+=3) {
            const Vertex& v=mesh.v[mesh.i[k]];
            Vec3 a=v.p+o.p, b=mesh.v[mesh.i[k+1]].p+o.p, c=mesh.v[mesh.i[k+2]].p+o.p;
            if (std::max({a.x,b.x,c.x})<-382 || std::min({a.x,b.x,c.x})>-372 ||
                std::max({a.z,b.z,c.z})<-783 || std::min({a.z,b.z,c.z})>-763) continue;
            if (cross(b-a,c-a).y>1.e-7f) faces.push_back({a,b,c,v.mat});
        }
    }
}

float grass(Vec3 p) {
    float top=-100;
    uint32_t material=Count;
    for (const auto& [a,b,c,m] : faces) {
        float det=cross(b-a,c-a).y;
        float f=cross(p-a,c-a).y/det, g=cross(b-a,p-a).y/det;
        if (f<-.00001f || g<-.00001f || f+g>1.00001f) continue;
        float y=a.y+(b.y-a.y)*f+(c.y-a.y)*g;
        if (y>top) { top=y; material=m; }
    }
    if (material!=Grass) {
        std::fprintf(stderr,"Spray crossed material %u at (%.4f,%.4f)\n",material,p.x,p.z);
        std::exit(1);
    }
    return top;
}

void check(bool ok, int i, int j, const char* what, float value) {
    if (!ok) {
        std::fprintf(stderr,"%c%d %s = %.6f\n",'A'+i,j,what,value);
        std::exit(1);
    }
}
}

int main() {
    collect();
    for (int i=0; i<5; ++i) {
        ls::Site site=ls::sites[i];
        Vec3 nozzle=site.turf+Vec3{0,ls::tip,0};
        float lift=nozzle.y-grass(nozzle);
        check(lift>=.035f && lift<=.040f,i,0,"outlet lift",lift);
        float low=3, high=0, crest=0, landing=0, error=0;
        for (int j=0; j<4; ++j) {
            ls::Jet jet=ls::jets[i][j];
            for (int k=0; k<=32; ++k) {
                ls::Sweep w=ls::sweep(.73f*k,site.phase);
                ls::Arc path=ls::arc(site,jet,w);
                float reach=std::hypot(path.chord.x,path.chord.z);
                low=std::min(low,reach); high=std::max(high,reach);
                check(path.chord.x>0 && reach>=1.35f && reach<=2.7f,i,j,"throw",reach);
                float acceleration=-2*path.bow.y/(jet.seconds*jet.seconds);
                check(std::abs(acceleration+9.81f)<.001f,i,j,"gravity",acceleration);
                for (int n=0; n<=32; ++n) {
                    float u=n/32.f;
                    Vec3 p=ls::displacement(path,u);
                    float air=nozzle.y+p.y-grass(nozzle+p);
                    check(p.z>site.north && p.z<site.south,i,j,"z clipping",p.z);
                    if (n==32) landing=std::max(landing,std::abs(air));
                    else check(air>0,i,j,"early turf hit",air);
                    crest=std::max(crest,p.y);
                    // Q_0874 and Q_0876, a close view and the vertical view.
                    for (Vec3 eye : {Vec3{-387.1998f,1.1234f,-753.7216f},Vec3{-386.0517f,1.0882f,-758.7954f},
                                     Vec3{-381.23f,1.42f,-771.03f},Vec3{-378.4f,24,-770.1f}}) {
                        Vec3 b=nozzle-eye, d=unit(b+p);
                        ls::Arc projected{ls::across(path.chord,d),ls::across(path.bow,d)};
                        Vec3 base=ls::across(b,d);
                        ls::Roots r=ls::roots(base,projected,d);
                        float t=ls::closest(base,projected,r,r.turn>0 && u>r.turn);
                        float miss=length(base+ls::displacement(projected,t));
                        check(miss<.001f,i,j,"centre ray miss",miss);
                        error=std::max(error,miss);
                        // Ray boxes use axial depth. The actual water is
                        // clipped against the same hit in metres along d.
                        constexpr float scale=1.25f;
                        auto inv=[](float x) { return std::copysign(1.f/std::max(1.e-7f,std::abs(x)),x); };
                        Vec3 reciprocal{inv(scale*d.x),inv(scale*d.y),inv(scale*d.z)};
                        float z=length(b+p)/scale;
                        check(ls::hitsFan(i,b,reciprocal,.05f,z+.02f),i,j,"fan culled",z);
                        check(!ls::hitsFan(i,b,reciprocal,.05f,.4f),i,j,"foreground box leak",z);
                        float along=dot(b+ls::displacement(path,t),d);
                        check(ls::clearanceAt(along,.05f*scale,(z-.02f)*scale)<0 &&
                              ls::clearanceAt(along,.05f*scale,(z+.02f)*scale)>0,
                              i,j,"depth cut error",along-z*scale);
                    }
                }
            }
        }
        check(crest>.025f && crest<.215f,i,0,"crest above nozzle",crest);
        check(landing<.003f,i,0,"landing error",landing);
        std::printf("%c lift %.1f mm, throw %.3f..%.3f m, rise %.3f m, max grade error %.2f mm, ray miss %.3f mm\n",
                    'A'+i,lift*1000,low,high,crest,landing*1000,error*1000);
    }
}
