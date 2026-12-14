#pragma once
// Private to Districts. The four Floresta Gardens towers and their parking
// base at the last Pearl Boulevard fountain. Stations and heights in
// docs/FlorestaRow.md. Wall i of a tower runs from point i to point i+1 of
// its mapped ring, which is already counter-clockwise from above.
#include "GiardinoRow.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <vector>

namespace pearl::districts::florestarow {

using giardinorow::Wall;
using giardinorow::Pair;
using giardinorow::Store;
constexpr float change=230, horizon=16000;
// Rectified elevation of 1430846536 wall 6 (17 cameras): the tower bands rise
// from the deck in eight paired-floor bands of 7.48 m to the crown storey.
constexpr float foot=15.61f, band=7.48f, crownBase=foot+8*band, deck=16.f;
constexpr int bands=8, stackBands=4;
// Parapet: plinth, open balustrade and coping above the arches.
constexpr float plinth=.5f, coping=.4f, rail=1.1f;
constexpr float columnW=2.6f, chamferW=3.4f, archW=4.8f, narrowW=2.6f, archH=5.5f, baseW=6.f, baseH=15.1f;
constexpr Color plaster{.948f,.910f,.832f}, sand{.860f,.785f,.640f}, ivory{.962f,.935f,.865f},
    shade{.80f,.75f,.66f}, glass{.235f,.300f,.360f}, darkGlass{.115f,.135f,.165f}, railDark{.150f,.150f,.160f},
    guard{.55f,.66f,.70f}, baseWhite{.972f,.962f,.935f}, baseShade{.86f,.85f,.82f}, screen{.300f,.320f,.330f},
    mullion{.88f,.87f,.84f}, farGuard{.50f,.49f,.47f};

struct Plot {
    int64_t id;
    Vec3 p[8];
    float top;      // top of the coping above the balustrade
    bool measured;  // false: obscured by scaffolding, height estimated
};
constexpr Plot plots[]{
    {1430846536,{{1172.97f,0,170.74f},{1180.96f,0,194.62f},{1188.34f,0,196.7f},{1210.05f,0,190.14f},{1214.79f,0,182.84f},{1206.25f,0,155.52f},{1200.74f,0,153.25f},{1175.72f,0,162.56f}},84.f,true},
    {1430846535,{{1194.84f,0,217.28f},{1200.15f,0,241.87f},{1207.26f,0,244.74f},{1229.57f,0,240.6f},{1235.08f,0,233.85f},{1229.6f,0,205.77f},{1224.38f,0,202.91f},{1198.48f,0,209.43f}},83.f,true},
    {1430846537,{{1197.93f,0,271.75f},{1201.46f,0,296.65f},{1208.34f,0,300.02f},{1230.9f,0,297.47f},{1236.88f,0,291.14f},{1233.41f,0,262.73f},{1228.41f,0,259.51f},{1202.12f,0,264.17f}},86.f,false},
    {1430846538,{{1213.93f,0,322.94f},{1215.76f,0,348.03f},{1222.4f,0,351.87f},{1245.08f,0,350.84f},{1251.48f,0,344.92f},{1249.96f,0,316.35f},{1245.19f,0,312.8f},{1218.64f,0,315.67f}},86.f,false}
};
constexpr int64_t baseId=1430846534;
constexpr Vec3 base[8]={{1163.05f,0,183.85f},{1186.78f,0,267.56f},{1195.78f,0,306.71f},{1201.98f,0,363.46f},{1263.06f,0,368.71f},{1264.01f,0,324.17f},{1252.93f,0,257.19f},{1223.62f,0,154.86f}};

inline bool inside(const Vec3* r,int n,float x,float z) {
    bool in=false;
    for (int i=0,j=n-1;i<n;j=i++)
        if ((r[i].z>z)!=(r[j].z>z) && x<(r[j].x-r[i].x)*(z-r[i].z)/(r[j].z-r[i].z)+r[i].x) in=!in;
    return in;
}
inline bool matches(const Ring& ring,const Vec3* p) {
    if (ring.size()!=8) return false;
    for (int i=0;i<8;++i) {
        int j=0;
        while (j<8 && length(ring[(i+j)%8]-p[j])<.002f) ++j;
        if (j==8) return true;
    }
    return false;
}
// Exactly the mapped tags with the derived height of the plot. Anything else
// (another survey, a second part, new tags) keeps the ordinary Districts path.
inline const Plot* fitTower(const Way& w,const Ring& ring) {
    const Plot* plot=nullptr;
    for (auto& p:plots) if (p.id==w.id) plot=&p;
    if (!plot || !w.closed || w.pts.size()!=8 || w.tags.size()!=6 || w.get("osm")!="way" ||
        w.get("pearl")!="buildingpart" || w.get("building:part")!="yes" || w.get("height")!="110" ||
        w.get("pearl:min_height")!="0.0" || buildingHeight(w)!=plot->top || !matches(ring,plot->p)) return nullptr;
    return plot;
}
inline bool fitBase(const Way& w,const Ring& ring) {
    return w.id==baseId && w.closed && w.pts.size()==8 && w.tags.size()==5 && w.get("osm")=="way" &&
        w.get("pearl")=="building" && w.get("building")=="yes" && w.get("pearl:min_height")=="0.0" &&
        buildingHeight(w)==deck && matches(ring,base);
}

// ---------------------------------------------------------------------------
// Shared inserts. Each faces +z, is centred on x=0, starts at y=0 and fills
// its whole cut in the shell, so there is no plane behind it.
enum class Part { Column, Chamfer, Arch, Narrow, Rail, ShortRail, Base };

struct Insert {
    Geo g;
    bool fine;
    explicit Insert(bool f):fine(f) {}
    void face(float l,float r,float lo,float hi,float z,Color c,Material m=Stucco) {
        if (r-l<1e-4f || hi-lo<1e-4f) return;
        g.quad({l,lo,z},{r,lo,z},{r,hi,z},{l,hi,z},c,m);
    }
    // Four reveals of a recessed rectangle back to depth "back" (negative).
    void reveals(float l,float r,float lo,float hi,float back,Color c) {
        g.quad({l,lo,0},{r,lo,0},{r,lo,back},{l,lo,back},c*.92f,Stone);
        g.quad({l,hi,back},{r,hi,back},{r,hi,0},{l,hi,0},c*.62f);
        g.quad({l,lo,back},{l,lo,0},{l,hi,0},{l,hi,back},c*.8f);
        g.quad({r,lo,0},{r,lo,back},{r,hi,back},{r,hi,0},c*.8f);
    }
    // A bar or slab standing proud of the plane z0, front at z1: front, top,
    // bottom and both ends.
    void block(float l,float r,float lo,float hi,float z0,float z1,Color c,Material m=Stucco,bool ends=true) {
        g.quad({l,lo,z1},{r,lo,z1},{r,hi,z1},{l,hi,z1},c,m);
        g.quad({l,hi,z1},{r,hi,z1},{r,hi,z0},{l,hi,z0},c*1.02f,m);
        g.quad({l,lo,z0},{r,lo,z0},{r,lo,z1},{l,lo,z1},c*.7f,m);
        if (!ends) return;
        g.quad({l,lo,z0},{l,lo,z1},{l,hi,z1},{l,hi,z0},c*.85f,m);
        g.quad({r,lo,z1},{r,lo,z0},{r,hi,z0},{r,hi,z1},c*.85f,m);
    }
    // Tall window in a moulded surround. Juliet rail when "juliet", else a
    // small projecting balcony at the sill.
    void window(float half,float lo,float hi,bool juliet) {
        const float back=-.28f;
        face(-half,half,lo,hi,back,glass,Glass);
        reveals(-half,half,lo,hi,back,plaster);
        if (!fine) {
            if (juliet) face(-half,half,lo+.05f,lo+.95f,.02f,railDark,Metal);
            else {
                block(-half-.25f,half+.25f,lo-.18f,lo,0,.7f,sand);
                face(-half-.25f,half+.25f,lo,lo+1.f,.7f,farGuard,Metal);
            }
            return;
        }
        // Architrave, mullion, transom and the sill.
        for (float s:{-1.f,1.f}) block(s*half-.07f,s*half+.07f,lo,hi+.12f,0,.06f,ivory,Stone,false);
        block(-half-.07f,half+.07f,hi,hi+.14f,0,.06f,ivory,Stone);
        block(-half-.16f,half+.16f,lo-.12f,lo,0,.12f,sand,Stone);
        face(-.025f,.025f,lo,hi,back+.03f,mullion,Metal);
        face(-half,half,lo+(hi-lo)*.68f,lo+(hi-lo)*.68f+.05f,back+.03f,mullion,Metal);
        if (juliet) {
            block(-half,half,lo+.92f,lo+.97f,.02f,.07f,railDark,Metal,false);
            for (int k=0;k<6;++k) {
                float x=-half+(k+.5f)*2*half/6;
                face(x-.012f,x+.012f,lo,lo+.92f,.05f,railDark,Metal);
            }
            return;
        }
        // Balcony slab on two brackets, open bar guard on three sides.
        const float l=-half-.25f,r=half+.25f,d=.72f;
        block(l,r,lo-.18f,lo,0,d,sand);
        for (float s:{-1.f,1.f}) block(s*(half+.05f)-.06f,s*(half+.05f)+.06f,lo-.55f,lo-.18f,0,.45f,sand,Stone,false);
        block(l,r,lo+.97f,lo+1.02f,d-.06f,d,railDark,Metal,false);
        for (int k=0;k<9;++k) {
            float x=l+.08f+(k+.5f)*(r-l-.16f)/9;
            face(x-.012f,x+.012f,lo,lo+.97f,d-.03f,railDark,Metal);
        }
        for (float s:{-1.f,1.f}) {
            float x=s<0?l:r;
            g.quad({x,lo+.97f,0},{x,lo+.97f,d},{x,lo+1.02f,d},{x,lo+1.02f,0},railDark,Metal);
            g.quad({x,lo,.02f},{x,lo,d},{x,lo+.05f,d},{x,lo+.05f,.02f},railDark,Metal);
        }
    }
    // Arched window with a fanlight under an archivolt, a dark balcony
    // glazing at its foot and a keystone. Cell width w, height archH.
    void arch(float w,float half,float spring) {
        const float back=-.45f,l=-w*.5f,r=w*.5f,sill=.35f;
        const int segs=fine?16:8;
        auto curve=Geo::archCurve(half,half,ArchShape::Round,segs);
        // Spandrels and side strips.
        face(l,-half,0,archH,0,plaster);
        face(half,r,0,archH,0,plaster);
        face(-half,half,0,sill,0,plaster);
        for (int k=0;k<segs;++k) {
            Vec3 a{curve[k].x,spring+curve[k].y,0},b{curve[k+1].x,spring+curve[k+1].y,0};
            g.quad(a,b,{b.x,archH,0},{a.x,archH,0},plaster);
            // Soffit of the arch, facing the opening.
            g.quad({b.x,b.y,back},{a.x,a.y,back},a,b,plaster*.7f);
        }
        // Dark glazing: rectangle up to the spring, fan above it.
        face(-half,half,sill,spring,back,darkGlass,Glass);
        uint32_t c=g.vtx({0,spring,back},{0,0,1},0,0,darkGlass,Glass);
        for (int k=0;k<segs;++k) {
            uint32_t a=g.vtx({curve[k].x,spring+curve[k].y,back},{0,0,1},0,0,darkGlass,Glass);
            uint32_t b=g.vtx({curve[k+1].x,spring+curve[k+1].y,back},{0,0,1},0,0,darkGlass,Glass);
            g.tri3(c,b,a);
        }
        // Side and sill reveals below the spring.
        g.quad({-half,sill,0},{half,sill,0},{half,sill,back},{-half,sill,back},plaster*.92f,Stone);
        g.quad({-half,sill,back},{-half,sill,0},{-half,spring,0},{-half,spring,back},plaster*.8f);
        g.quad({half,sill,0},{half,sill,back},{half,spring,back},{half,spring,0},plaster*.8f);
        // Archivolt: a raised moulded ring, then the keystone.
        const float t=fine?.2f:.24f,z=fine?.07f:.05f;
        for (int k=0;k<segs;++k) {
            Vec3 a{curve[k].x,curve[k].y,0},b{curve[k+1].x,curve[k+1].y,0};
            Vec3 ao=unit(a)*(half+t),bo=unit(b)*(half+t);
            g.quad({b.x,spring+b.y,z},{a.x,spring+a.y,z},{ao.x,spring+ao.y,z},{bo.x,spring+bo.y,z},ivory,Stone);
        }
        block(-.18f,.18f,spring+half-.05f,spring+half+t+.12f,0,z+.04f,ivory,Stone);
        block(-half-.12f,half+.12f,spring-.1f,spring,0,.08f,ivory,Stone);
        // Dark top balcony guard across the foot of the opening.
        face(-half,half,sill+.95f,sill+1.f,.03f,railDark,Metal);
        if (fine) {
            for (float x:{-half*.5f,0.f,half*.5f}) face(x-.02f,x+.02f,sill,spring,back+.03f,mullion,Metal);
            for (int k=1;k<4;++k) {
                float a=3.14159265f*k/4;
                Vec3 d{-std::cos(a),std::sin(a),0};
                Vec3 p0=Vec3{0,spring,back+.03f}+d*.3f,p1=Vec3{0,spring,back+.03f}+d*(half-.03f);
                Vec3 n=Vec3{-d.y,d.x,0}*.02f;
                g.quad(p0-n,p1-n,p1+n,p0+n,mullion,Metal);
            }
            for (int k=0;k<10;++k) {
                float x=-half+(k+.5f)*2*half/10;
                face(x-.012f,x+.012f,sill,sill+.95f,.05f,railDark,Metal);
            }
        }
    }
};

inline Geo part(Part type,bool fine) {
    Insert in(fine);
    switch (type) {
    case Part::Column:
        // A French window with a Juliet rail below, the same window with a
        // small balcony above, in each paired-floor band.
        for (int j=0;j<stackBands;++j) {
            const float y=j*band,h=band*.5f,half=.65f;
            const float l=-columnW*.5f,r=columnW*.5f;
            const float a0=y+.45f,a1=y+3.35f,b0=y+h+.45f,b1=y+band-.4f;
            in.face(l,-half,y,y+band,0,plaster);
            in.face(half,r,y,y+band,0,plaster);
            in.face(-half,half,y,a0,0,plaster);
            in.face(-half,half,a1,b0,0,plaster);
            in.face(-half,half,b1,y+band,0,plaster);
            in.window(half,a0,a1,true);
            in.window(half,b0,b1,false);
        }
        break;
    case Part::Chamfer:
        // Stepped corner balconies: a recessed loggia on every storey with a
        // glass guard on a projecting slab.
        for (int j=0;j<2*stackBands;++j) {
            const float y=j*band*.5f,h=band*.5f,l=-chamferW*.5f,r=chamferW*.5f,half=1.2f,back=-1.f;
            const float lo=y+.3f,hi=y+h-.35f,step=(j%2?.22f:0.f);
            in.face(l,-half,y,y+h,0,plaster);
            in.face(half,r,y,y+h,0,plaster);
            in.face(-half,half,y,lo,0,plaster);
            in.face(-half,half,hi,y+h,0,plaster);
            in.face(-half,half,lo,hi,back,glass,Glass);
            in.reveals(-half,half,lo,hi,back,plaster);
            const float d=.5f+step;
            in.block(-half-.1f,half+.1f,lo-.16f,lo,0,d,sand);
            in.face(-half-.1f,half+.1f,lo,lo+1.f,d,guard,Glass);
            in.block(-half-.1f,half+.1f,lo+1.f,lo+1.05f,d-.05f,d+.01f,railDark,Metal,false);
            if (fine) {
                for (float x:{-.4f,.4f}) in.face(x-.025f,x+.025f,lo,hi,back+.03f,mullion,Metal);
                for (float s:{-1.f,1.f}) {
                    float x=s*(half+.1f);
                    in.g.quad({x,lo,0},{x,lo,d},{x,lo+1.f,d},{x,lo+1.f,0},guard,Glass);
                }
            }
        }
        break;
    case Part::Arch: in.arch(archW,1.85f,3.2f); break;
    case Part::Narrow: in.arch(narrowW,.8f,4.f); break;
    case Part::Rail:
    case Part::ShortRail: {
        // Open balustrade: bottom and top rails, turned balusters near,
        // a shaded screen far. The plinth and coping are the shell's.
        const float L=type==Part::Rail?24.f:8.f,l=-L*.5f,r=L*.5f;
        if (!fine) {
            in.face(l,r,0,rail,-.05f,shade);
            in.face(l,r,0,rail,-.15f,shade*.8f);
            break;
        }
        in.block(l,r,0,.14f,-.15f,0,ivory,Stone,false);
        in.block(l,r,rail-.12f,rail,-.15f,0,ivory,Stone,false);
        const int n=int(L/.3f);
        for (int k=0;k<n;++k) {
            float x=l+(k+.5f)*L/n;
            in.block(x-.055f,x+.055f,.14f,rail-.12f,-.12f,-.03f,ivory,Stone,false);
            in.g.quad({x-.055f,.14f,-.12f},{x-.055f,.14f,-.03f},{x-.055f,rail-.12f,-.03f},{x-.055f,rail-.12f,-.12f},ivory*.85f,Stone);
            in.g.quad({x+.055f,.14f,-.03f},{x+.055f,.14f,-.12f},{x+.055f,rail-.12f,-.12f},{x+.055f,rail-.12f,-.03f},ivory*.85f,Stone);
        }
        break;
    }
    case Part::Base:
        // Screened parking atrium: three tall tiers of close small panes
        // between white piers.
        for (int j=0;j<3;++j) {
            const float y=j*baseH/3,t=baseH/3,l=-baseW*.5f,r=baseW*.5f,half=2.45f,lo=y+.35f,hi=y+t-.3f,back=-.35f;
            in.face(l,-half,y,y+t,0,baseWhite);
            in.face(half,r,y,y+t,0,baseWhite);
            in.face(-half,half,y,lo,0,baseWhite);
            in.face(-half,half,hi,y+t,0,baseWhite);
            in.face(-half,half,lo,hi,back,screen,Glass);
            in.reveals(-half,half,lo,hi,back,baseWhite);
            if (!fine) {
                for (float x:{-half*.34f,half*.34f}) in.face(x-.05f,x+.05f,lo,hi,back+.02f,baseShade,Metal);
                continue;
            }
            for (int k=1;k<12;++k) {
                float x=-half+k*2*half/12;
                in.face(x-.025f,x+.025f,lo,hi,back+.03f,baseShade,Metal);
            }
            for (int k=1;k<8;++k) {
                float yy=lo+k*(hi-lo)/8;
                in.face(-half,half,yy-.02f,yy+.02f,back+.035f,baseShade,Metal);
            }
        }
        break;
    }
    return std::move(in.g);
}

// ---------------------------------------------------------------------------
struct Cut { float l,r,lo,hi; };

struct Kit {
    Scene& scene;
    Store store;
    std::map<Part,Pair> parts;
    Kit(Scene& s,Store st):scene(s),store(st) {}
    void place(Part type,const Wall& w,float u,float y,Vec3 scale={1,1,1}) {
        auto [it,first]=parts.try_emplace(type);
        if (first) it->second=store(scene,{part(type,true),part(type,false)});
        Vec3 p=w.at(u,y);
        scene.objects.push_back({it->second[0],p,w.yaw,scale,{1,1,1},0,change});
        scene.objects.push_back({it->second[1],p,w.yaw,scale,{1,1,1},change,horizon});
    }
    bool build(const Way& w,const Ring& ring);
};

// Plaster wall of one ring edge with rectangular cuts left open for inserts.
inline void wallWithCuts(Geo& g,const Wall& w,float lo,float hi,std::vector<Cut> cuts,Color c) {
    std::vector<float> u{0,w.width};
    for (auto& k:cuts) {
        k.l=std::clamp(k.l,0.f,w.width); k.r=std::clamp(k.r,0.f,w.width);
        u.push_back(k.l); u.push_back(k.r);
    }
    std::sort(u.begin(),u.end());
    u.erase(std::unique(u.begin(),u.end(),[](float a,float b){return std::abs(a-b)<1e-3f;}),u.end());
    for (size_t i=0;i+1<u.size();++i) {
        const float l=u[i],r=u[i+1],m=(l+r)*.5f;
        std::vector<std::pair<float,float>> spans;
        for (auto& k:cuts) if (k.l<m && k.r>m) spans.push_back({k.lo,k.hi});
        std::sort(spans.begin(),spans.end());
        float y=lo;
        auto quad=[&](float a,float b){ if (b-a>1e-3f) g.quad(w.at(l,a),w.at(r,a),w.at(r,b),w.at(l,b),c); };
        for (auto [a,b]:spans) { quad(y,std::min(a,hi)); y=std::max(y,b); }
        quad(y,hi);
    }
}

// A horizontal moulding all round a ring at height y, mitred at the corners:
// front face and soffit, plus the top when "top".
inline void moulding(Geo& g,const Ring& r,float y,float h,float d,Color c,bool top=false) {
    const size_t n=r.size();
    std::vector<Vec3> o(n);
    for (size_t i=0;i<n;++i) {
        Wall a(r[(i+n-1)%n],r[i]),b(r[i],r[(i+1)%n]);
        Vec3 m=a.z+b.z;
        o[i]=r[i]+m*(d/std::max(.3f,dot(m,b.z)));
    }
    for (size_t i=0;i<n;++i) {
        size_t j=(i+1)%n;
        Vec3 ya{0,y,0},yb{0,y+h,0};
        g.quad(o[i]+ya,o[j]+ya,o[j]+yb,o[i]+yb,c,Stone);
        g.quad(r[i]+ya,r[j]+ya,o[j]+ya,o[i]+ya,c*.72f,Stone);
        if (top) g.quad(o[i]+yb,o[j]+yb,r[j]+yb,r[i]+yb,c*1.02f,Stone);
    }
}

inline void tower(Kit& kit,const Plot& plot) {
    const Ring ring(std::begin(plot.p),std::end(plot.p));
    const float railBase=plot.top-coping-rail,plinthBase=railBase-plinth;
    const float archBase=plinthBase-archH;
    Geo g;
    for (int i=0;i<8;++i) {
        const Wall w(ring[i],ring[(i+1)%8]);
        const float c=w.width*.5f;
        std::vector<Cut> cuts;
        const bool longWall=w.width>15;
        // Lower storeys standing outside the base read as the base screen.
        Vec3 out=w.at(c,0,.6f);
        if (!inside(base,8,out.x,out.z)) {
            int n=std::max(1,int(std::lround(w.width/7.5f)));
            float s=w.width/n,scale=std::min(1.f,(s-.8f)/baseW);
            for (int k=0;k<n;++k) {
                float u=(k+.5f)*s;
                cuts.push_back({u-baseW*scale*.5f,u+baseW*scale*.5f,.6f,.6f+baseH});
                kit.place(Part::Base,w,u,.6f,{scale,1,1});
            }
        }
        if (longWall) {
            std::vector<float> cols{c-5.85f,c-1.95f,c+1.95f,c+5.85f};
            if (c>=12) { cols.insert(cols.begin(),2.2f); cols.push_back(w.width-2.2f); }
            for (float u:cols) {
                cuts.push_back({u-columnW*.5f,u+columnW*.5f,foot,crownBase});
                for (int s=0;s<bands/stackBands;++s) kit.place(Part::Column,w,u,foot+s*stackBands*band);
            }
            for (float u:{c-3.9f,c+3.9f}) {
                cuts.push_back({u-archW*.5f,u+archW*.5f,archBase,plinthBase});
                kit.place(Part::Arch,w,u,archBase);
            }
            // Paired ivory pilasters framing the window columns.
            for (float s:{-1.f,1.f}) for (float o:{7.55f,8.35f}) {
                float u=c+s*o;
                Vec3 a=w.at(u-.2f,foot),b=w.at(u+.2f,foot),up2{0,crownBase-foot,0},d=w.z*.1f;
                g.quad(a+d,b+d,b+d+up2,a+d+up2,ivory,Stone);
                g.quad(a,a+d,a+d+up2,a+up2,ivory*.85f,Stone);
                g.quad(b+d,b,b+up2,b+d+up2,ivory*.85f,Stone);
            }
        } else {
            cuts.push_back({c-chamferW*.5f,c+chamferW*.5f,foot,crownBase});
            for (int s=0;s<bands/stackBands;++s) kit.place(Part::Chamfer,w,c,foot+s*stackBands*band);
            cuts.push_back({c-narrowW*.5f,c+narrowW*.5f,archBase,plinthBase});
            kit.place(Part::Narrow,w,c,archBase);
        }
        // The open balustrade, one insert per edge.
        const bool shortRail=w.width<15;
        const float L=shortRail?8.f:24.f;
        cuts.push_back({0,w.width,railBase,railBase+rail});
        kit.place(shortRail?Part::ShortRail:Part::Rail,w,c,railBase,{w.width/L,1,1});
        wallWithCuts(g,w,-.25f,plot.top-coping,cuts,plaster);
    }
    // Wrap cornices at every paired floor, the crown cornice and the coping.
    for (int k=0;k<=bands;++k) moulding(g,ring,foot+k*band-.15f,.3f,.2f,sand,k==bands);
    moulding(g,ring,plinthBase,.25f,.3f,sand,true);
    moulding(g,ring,plot.top-coping,coping,.15f,ivory,true);
    // Roof behind the balustrade and the coping top inside it.
    Ring roof=ring;
    for (Vec3& p:roof) p.y=railBase;
    g.polygon(roof,plaster*.82f,Concrete);
    kit.scene.objects.push_back({g.finish(kit.scene),{},0,{1,1,1},{1,1,1},0,horizon});
}

inline void podium(Kit& kit) {
    const Ring ring(std::begin(base),std::end(base));
    Geo g;
    for (int i=0;i<8;++i) {
        const Wall w(ring[i],ring[(i+1)%8]);
        int n=std::max(1,int(std::lround(w.width/7.5f)));
        float s=w.width/n,scale=std::min(1.f,(s-.8f)/baseW);
        std::vector<Cut> cuts;
        for (int k=0;k<n;++k) {
            float u=(k+.5f)*s;
            // Hidden inside a tower: leave plain wall.
            bool hidden=false;
            for (auto& p:plots) {
                for (float e:{-.5f,0.f,.5f}) {
                    Vec3 q=w.at(u+e*baseW*scale,0,0);
                    hidden=hidden || inside(p.p,8,q.x,q.z);
                }
            }
            if (hidden) continue;
            cuts.push_back({u-baseW*scale*.5f,u+baseW*scale*.5f,.6f,.6f+baseH});
            kit.place(Part::Base,w,u,.6f,{scale,1,1});
        }
        wallWithCuts(g,w,-.25f,deck,cuts,baseWhite);
    }
    moulding(g,ring,deck-.3f,.3f,.15f,baseWhite,true);
    Ring roof=ring;
    for (Vec3& p:roof) p.y=deck;
    g.polygon(roof,baseShade*.9f,Concrete);
    kit.scene.objects.push_back({g.finish(kit.scene),{},0,{1,1,1},{1,1,1},0,horizon});
}

inline bool Kit::build(const Way& w,const Ring& ring) {
    if (fitBase(w,ring)) { podium(*this); return true; }
    const Plot* p=fitTower(w,ring);
    if (!p) return false;
    // By id: the constexpr table is per translation unit.
    for (auto& q:plots) if (q.id==p->id) tower(*this,q);
    return true;
}

} // namespace pearl::districts::florestarow
