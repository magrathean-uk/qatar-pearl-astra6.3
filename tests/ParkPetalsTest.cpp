// Drive 23, Street 100 flower ribbon on the EastWalk soil strips (docs/ParkPetals.md). Portable C++23, Linux lane.
#include "ParkPetals.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
using namespace pearl;
namespace pp = pearl::parkpetals;
namespace {
void check(bool ok,const std::string& msg) { if (!ok) throw std::runtime_error(msg); }

const Way& way(const MapData& map,int64_t id) {
    for (auto& w:map.ways) if (w.id==id && w.get("pearl")=="road") return w;
    throw std::runtime_error("Missing road "+std::to_string(id));
}
struct Axis {
    std::vector<Vec3> p; std::vector<float> acc;
    explicit Axis(const MapData& map) {
        p=way(map,151530016).pts; acc={0};
        for (size_t i=1;i<p.size();++i) acc.push_back(acc.back()+length(p[i]-p[i-1]));
    }
    Vec3 at(float s) const {
        s-=2259.4f;
        for (size_t k=1;k<p.size();++k) if (s<=acc[k] || k+1==p.size())
            return p[k-1]+(p[k]-p[k-1])*((s-acc[k-1])/(acc[k]-acc[k-1]));
        return p.back();
    }
    Vec3 right(float s) const { Vec3 f=unit(at(s+3)-at(s-3)); return {-f.z,0,f.x}; }
    Vec3 point(float s,float d) const { return at(s)+right(s)*d; }
    // station and signed offset of a point near the strip
    std::pair<float,float> locate(Vec3 q) const {
        float best=1e9f, bs=0;
        for (float s=2290;s<=2682;s+=.5f) {
            Vec3 c=at(s), f=unit(at(s+.5f)-at(s-.5f)), w{q.x-c.x,0,q.z-c.z};
            float along=std::abs(dot(w,f));
            if (std::abs(dot(w,right(s)))<20 && along<best) { best=along; bs=s; }
        }
        for (int it=0;it<40;++it) {     // refine: zero the along-road component
            Vec3 f=unit(at(bs+.5f)-at(bs-.5f)), c=at(bs);
            float along=dot(Vec3{q.x-c.x,0,q.z-c.z},f);
            bs+=along; if (std::abs(along)<1e-4f) break;
        }
        Vec3 c=at(bs); return {bs,dot(Vec3{q.x-c.x,0,q.z-c.z},right(bs))};
    }
};

struct Lod { int variant; bool near; };
struct Found {
    std::map<uint32_t,Lod> mesh;            // scene mesh -> template
    std::vector<const Instance*> nears, fars;
    size_t bytes=0;
};
bool same(const Mesh& a,const Mesh& b) {
    if (a.v.size()!=b.v.size() || a.i!=b.i) return false;
    for (size_t k=0;k<a.v.size();++k) {
        const auto &x=a.v[k],&y=b.v[k];
        if (x.p.x!=y.p.x || x.p.y!=y.p.y || x.p.z!=y.p.z || x.c.x!=y.c.x || x.c.y!=y.c.y || x.c.z!=y.c.z || x.u!=y.u || x.v!=y.v || x.mat!=y.mat) return false;
    }
    return true;
}
Found find(const Scene& scene,const std::vector<std::array<Mesh,2>>& tpl) {
    Found f;
    std::map<std::pair<int,int>,int> seen;
    for (uint32_t i=0;i<scene.meshes.size();++i) for (int v=0;v<pp::kVariants;++v) for (int l=0;l<2;++l)
        if (same(scene.meshes[i],tpl[v][l])) {
            check(!seen[{v,l}]++,"Template built twice: variant "+std::to_string(v));
            f.mesh[i]={v,l==0};
            f.bytes+=scene.meshes[i].v.size()*sizeof(Vertex)+scene.meshes[i].i.size()*4;
        }
    for (auto& o:scene.objects) if (auto it=f.mesh.find(o.mesh);it!=f.mesh.end()) (it->second.near?f.nears:f.fars).push_back(&o);
    return f;
}
Vec3 world(const Instance& o,Vec3 p) { return o.p+render::rotation(o.yaw,o.pitch,o.roll)*Vec3{p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z}; }

// Optional still for review (PARKPETALS_PPM=path): a flat-shaded software
// render of the near tiles and the ground from a driver-height camera.
// Twig cards are cut-out texture in the app and are left out here.
void still(const Scene& scene,const Found& f,const TerrainField& field,const Axis& ax,const char* path,float s,float eyeD,float lookS) {
    const int W=960,H=540;
    std::vector<float> depth(W*H,1e9f); std::vector<Vec3> img(W*H,{.55f,.70f,.90f});
    Vec3 eye=ax.point(s,eyeD); eye.y=1.25f;
    Vec3 look=ax.point(lookS,pp::dMid); look.y=.2f;
    Vec3 fw=unit(look-eye), rt=unit(cross(fw,{0,1,0})), up=cross(rt,fw);
    const float foc=W*.9f;
    Vec3 sun=unit(Vec3{-.697f,.585f,.421f});
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) {      // ground plane
        Vec3 dir=unit(fw*foc+rt*(x-W*.5f)-up*(y-H*.5f));
        if (dir.y>=-1e-4f) continue;
        float t=(.17f-eye.y)/dir.y; Vec3 p=eye+dir*t;
        if (t>120) continue;
        Ground k=field.kind(p.x,p.z);
        Vec3 c=k==Ground::Land?Vec3{.40f,.295f,.205f}:k==Ground::Paved?Vec3{.80f,.68f,.64f}:k==Ground::Grass?Vec3{.25f,.45f,.15f}:Vec3{.35f,.35f,.36f};
        img[y*W+x]=c*.85f; depth[y*W+x]=t;
    }
    auto proj=[&](Vec3 p,float& sx,float& sy,float& z){ Vec3 q=p-eye; z=dot(q,fw); if (z<.05f) return false; sx=W*.5f+foc*dot(q,rt)/z; sy=H*.5f-foc*dot(q,up)/z; return true; };
    for (auto* n:f.nears) {
        if (length(n->p-eye)>60) continue;
        const Mesh& m=scene.meshes[n->mesh];
        for (size_t j=0;j+2<m.i.size();j+=3) {
            const Vertex* v[3]={&m.v[m.i[j]],&m.v[m.i[j+1]],&m.v[m.i[j+2]]};
            if (v[0]->u>=2) continue;
            float X[3],Y[3],Z[3]; bool ok=true;
            Vec3 P[3];
            for (int k=0;k<3;++k) { P[k]=world(*n,v[k]->p); ok=ok && proj(P[k],X[k],Y[k],Z[k]); }
            if (!ok) continue;
            Vec3 nn=unit(cross(P[1]-P[0],P[2]-P[0])); if (dot(nn,eye-P[0])<0) nn=-nn;
            Vec3 col=(Vec3{v[0]->c.x,v[0]->c.y,v[0]->c.z}+Vec3{v[1]->c.x,v[1]->c.y,v[1]->c.z}+Vec3{v[2]->c.x,v[2]->c.y,v[2]->c.z})/3*n->tint.x;
            col=col*(.42f+.75f*std::max(0.f,dot(nn,sun)));
            int x0=std::max(0,int(std::floor(std::min({X[0],X[1],X[2]})))), x1=std::min(W-1,int(std::ceil(std::max({X[0],X[1],X[2]}))));
            int y0=std::max(0,int(std::floor(std::min({Y[0],Y[1],Y[2]})))), y1=std::min(H-1,int(std::ceil(std::max({Y[0],Y[1],Y[2]}))));
            float area=(X[1]-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(Y[1]-Y[0]);
            if (std::abs(area)<1e-9f) continue;
            for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) {
                float px=x+.5f,py=y+.5f;
                float w0=((X[1]-px)*(Y[2]-py)-(X[2]-px)*(Y[1]-py))/area, w1=((X[2]-px)*(Y[0]-py)-(X[0]-px)*(Y[2]-py))/area, w2=1-w0-w1;
                if (w0<0 || w1<0 || w2<0) continue;
                float z=1/(w0/Z[0]+w1/Z[1]+w2/Z[2]);
                if (z<depth[y*W+x]) { depth[y*W+x]=z; img[y*W+x]=col; }
            }
        }
    }
    FILE* o=std::fopen(path,"wb"); if (!o) return;
    std::fprintf(o,"P6 %d %d 255\n",W,H);
    for (auto c:img) { unsigned char px[3]; float ch[3]={c.x,c.y,c.z}; for (int k=0;k<3;++k) px[k]=(unsigned char)(255*std::pow(std::clamp(ch[k],0.f,1.f),1/2.2f)); std::fwrite(px,1,3,o); }
    std::fclose(o);
}

void verify(const MapData& map) {
    Axis ax(map);
    std::vector<std::array<Mesh,2>> tpl;
    for (int v=0;v<pp::kVariants;++v) tpl.push_back(pp::tiles(v));
    // Templates: valid, all Leaves, shared bounds, height and floret counts.
    size_t tplBytes=0;
    for (int v=0;v<pp::kVariants;++v) {
        Vec3 lo[2],hi[2];
        for (int l=0;l<2;++l) {
            const Mesh& m=tpl[v][l];
            auto err=Geo::validate(m); check(err.empty(),"Invalid tile "+std::to_string(v)+": "+err);
            lo[l]={1e9f,1e9f,1e9f}; hi[l]={-1e9f,-1e9f,-1e9f};
            for (auto& q:m.v) {
                check(q.mat==Leaves,"Tile material");
                lo[l]={std::min(lo[l].x,q.p.x),std::min(lo[l].y,q.p.y),std::min(lo[l].z,q.p.z)};
                hi[l]={std::max(hi[l].x,q.p.x),std::max(hi[l].y,q.p.y),std::max(hi[l].z,q.p.z)};
            }
            tplBytes+=m.v.size()*sizeof(Vertex)+m.i.size()*4;
        }
        check(lo[0].x==lo[1].x && lo[0].y==lo[1].y && lo[0].z==lo[1].z && hi[0].x==hi[1].x && hi[0].y==hi[1].y && hi[0].z==hi[1].z,
              "Near and far bounds differ: variant "+std::to_string(v)+" near "+std::to_string(lo[0].x)+","+std::to_string(lo[0].y)+","+std::to_string(lo[0].z)+" "+std::to_string(hi[0].x)+","+std::to_string(hi[0].y)+","+std::to_string(hi[0].z)+" far "+std::to_string(lo[1].x)+","+std::to_string(lo[1].y)+","+std::to_string(lo[1].z)+" "+std::to_string(hi[1].x)+","+std::to_string(hi[1].y)+","+std::to_string(hi[1].z));
        check(hi[0].y-pp::sink>=.20f && hi[0].y-pp::sink<=.265f,"Tile height "+std::to_string(hi[0].y));
        int petals=0, atlas=0;
        for (auto& q:tpl[v][0].v) { if (q.u>=2) ++atlas; if (q.c.x>q.c.y*2.2f+.05f || (q.c.x>.6f && q.c.y>.6f)) ++petals; }
        check(petals>=1200 && atlas>=40,"Too few florets or twig cards in variant "+std::to_string(v));
        std::printf("variant %d: near %zu v %zu tri, far %zu v %zu tri, top %.3f m above soil\n",v,tpl[v][0].v.size(),tpl[v][0].i.size()/3,
                    tpl[v][1].v.size(),tpl[v][1].i.size()/3,hi[0].y-pp::sink);
    }
    check(tplBytes<=1300u*1024u,"Templates over 1.3 MiB budget: "+std::to_string(tplBytes));

    Scene scene; auto stats=buildTerrainStats(scene,map);
    check(stats.bytes<55u*1048576u,"Terrain exceeds 55 MiB");
    Found f=find(scene,tpl);
    check(f.nears.size()==f.fars.size() && f.nears.size()>150,"Expected paired near and far tiles, got "+std::to_string(f.nears.size()));
    check(f.bytes<=1300u*1024u,"ParkPetals bytes "+std::to_string(f.bytes));
    TerrainField field(map);
    int groups[pp::Groups]{};
    float lowTop=9, highTop=0, maxOff=0;
    for (size_t k=0;k<f.nears.size();++k) {
        const Instance &n=*f.nears[k], &r=*f.fars[k];
        check(n.p.x==r.p.x && n.p.y==r.p.y && n.p.z==r.p.z && n.yaw==r.yaw && n.scale.x==r.scale.x && n.scale.y==r.scale.y && n.scale.z==r.scale.z,"Near and far tile disagree");
        check(n.nearD==0 && n.farD==pp::handoff && r.nearD==pp::handoff && r.farD==pp::farEnd,"LOD hand-off");
        int variant=f.mesh.at(n.mesh).variant;
        check(f.mesh.at(r.mesh).variant==variant,"Far tile of another variant");
        ++groups[variant%pp::Groups];
        auto [s,d]=ax.locate(n.p);
        // Rows of the soil mesh are chords of the mapped axis, so the strip
        // itself sits a few centimetres off the curved axis at a kink.
        maxOff=std::max(maxOff,std::abs(d-pp::dMid));
        check(std::abs(d-pp::dMid)<.06f,"Tile off the strip centre at s="+std::to_string(s)+" d="+std::to_string(d));
        check(std::abs(n.p.y-(pp::top-pp::sink))<1e-6f,"Tile grade");
        // Support: the whole footprint is soil at the soil grade.
        for (float x:{-.48f,0.f,.48f}) for (float z:{-.37f,0.f,.37f}) {
            Vec3 q=world(n,{x,0,z});
            check(field.kind(q.x,q.z)==Ground::Land && std::abs(field.height(q.x,q.z)-pp::top)<1e-4f,"Unsupported tile at s="+std::to_string(s));
        }
        // Height and burial on the real triangles.
        float ymax=-9;
        for (auto& q:scene.meshes[n.mesh].v) {
            Vec3 p=world(n,q.p); ymax=std::max(ymax,p.y);
            if (p.y<pp::top-.004f) check(field.height(p.x,p.z)>p.y,"Buried vertex above the surface at s="+std::to_string(s));
        }
        lowTop=std::min(lowTop,ymax-pp::top); highTop=std::max(highTop,ymax-pp::top);
    }
    check(lowTop>=.18f && highTop<=.29f,"Planting height outside 18..29 cm");
    for (int g=0;g<pp::Groups;++g) check(groups[g]>=6,"Colour group missing: "+std::to_string(g));
    check(groups[pp::Raspberry]>groups[pp::Wine] && groups[pp::Raspberry]>groups[pp::White],"Raspberry should lead");
    // Coverage in the EastWalk parametrisation (ax.point), the one that
    // measured the soil intervals: a station is planted when the strip
    // centre lies inside some near tile's footprint.
    auto planted=[&](float s) {
        Vec3 q=ax.point(s,pp::dMid);
        for (auto* n:f.nears) {
            auto b=render::rotation(n->yaw,n->pitch,n->roll);
            Vec3 w{q.x-n->p.x,0,q.z-n->p.z};
            if (std::abs(dot(w,b.x))<=.5f*n->scale.x+1e-4f && std::abs(dot(w,b.z))<=.38f) return true;
        }
        return false;
    };
    std::vector<std::pair<float,float>> runs;
    bool in=false; float from=0;
    for (float s=2300;s<=2682.001f;s+=.05f) {
        bool p=planted(s);
        if (p && !in) from=s;
        if (!p && in) runs.push_back({from,s-.05f});
        in=p;
    }
    std::printf("ParkPetals planted:");
    for (auto r:runs) std::printf(" [%.2f, %.2f]",r.first,r.second);
    std::printf("\n");
    check(runs.size()==4,"Expected four planted runs without gaps, got "+std::to_string(runs.size()));
    check(!planted(2627.f) && !planted(2678.f),"Flower tiles cross the paver joint or the last bed");
    for (size_t i=0;i<runs.size();++i) check(std::abs(runs[i].first-pp::measured[i].a)<.08f && std::abs(runs[i].second-pp::measured[i].b)<.08f,"Run "+std::to_string(i)+" does not fill its soil strip");
    std::printf("ParkPetals %zu near + %zu far instances, %zu template bytes, terrain %zu bytes (%.1f KiB below 55 MiB), groups R%d W%d P%d Wh%d, top %.3f..%.3f m, max %.3f m off the axis offset\n",
                f.nears.size(),f.fars.size(),f.bytes,stats.bytes,(55.0*1048576-stats.bytes)/1024,groups[0],groups[1],groups[2],groups[3],lowTop,highTop,maxOff);

    if (const char* p=std::getenv("PARKPETALS_PPM")) {
        still(scene,f,field,ax,p,2326,1.6f,2336);
        std::string close=std::string(p)+".close.ppm"; still(scene,f,field,ax,close.c_str(),2335.5f,6.2f,2337.5f);
    }
    {   // deterministic, one build per terrain
        Scene again; buildTerrainStats(again,map);
        Found g=find(again,tpl);
        check(g.nears.size()==f.nears.size(),"Second build differs");
        for (size_t k=0;k<g.nears.size();++k)
            check(g.nears[k]->p.x==f.nears[k]->p.x && g.nears[k]->p.z==f.nears[k]->p.z && g.nears[k]->mesh-g.nears[0]->mesh==f.nears[k]->mesh-f.nears[0]->mesh,"Nondeterministic tile");
    }
    {   // a moved control road disables the strips and the plants
        MapData m=map;
        for (auto& w:m.ways) if (w.id==151530016 && w.get("pearl")=="road") w.pts[w.pts.size()/2].x+=.1f;
        Scene s; buildTerrainStats(s,m);
        check(find(s,tpl).nears.empty(),"Plants on a moved road");
    }
    {   // a building in the band disables them
        MapData m=map; Vec3 c=ax.point(2450,6.5f), r=ax.right(2450), fw{r.z,0,-r.x};
        m.ways.push_back({-7,true,{c-r-fw,c+r-fw,c+r+fw,c-r+fw},{{"pearl","building"},{"building","yes"}}});
        Scene s; buildTerrainStats(s,m);
        check(find(s,tpl).nears.empty(),"Plants with a building in the band");
    }
    {   // a new crossing path opens the bed: plants stay only on soil
        MapData m=map;
        m.ways.push_back({-8,false,{ax.point(2340,4),ax.point(2340.4f,14)},{{"pearl","path"},{"highway","footway"}}});
        Scene s; buildTerrainStats(s,m);
        Found g=find(s,tpl);
        TerrainField fm(m);
        check(!g.nears.empty() && g.nears.size()<f.nears.size(),"Crossing path not honoured");
        for (auto* n:g.nears) for (float x:{-.48f,0.f,.48f}) for (float z:{-.37f,0.f,.37f}) {
            Vec3 q=world(*n,{x,0,z});
            check(fm.kind(q.x,q.z)==Ground::Land,"Plant over the opened crossing");
        }
        Vec3 q=ax.point(2340.2f,8.35f);
        for (auto* n:g.nears) check(length(Vec3{n->p.x-q.x,0,n->p.z-q.z})>.6f,"Tile on the crossing");
        std::printf("ParkPetals crossing at s 2340.2 opened: %zu tiles left\n",g.nears.size());
    }
}
} // namespace
int main(int argc,char** argv) try {
    check(argc==2,"Expected path to pearl.map");
    verify(loadMap(argv[1]));
    std::puts("ParkPetals OK");
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr,"ParkPetals: %s\n",e.what());
    return 1;
}
