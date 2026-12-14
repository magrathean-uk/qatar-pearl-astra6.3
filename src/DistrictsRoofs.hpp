#pragma once
#include "DistrictsFacades.hpp"
#include "Map.hpp"

namespace pearl::districts {
using Ring = std::vector<Vec3>;
constexpr Color clay{.617f,.369f,.277f}, umber{.535f,.426f,.353f}, copper{.714f,.477f,.371f};
constexpr Vec3 up{0,1,0};

// A cap belongs to the footprint even on skinny or L-shaped sites. Test
// candidate centres against every edge before sizing the roof furniture.
struct RoofSite {
    Vec3 centre;
    float radius=0;
    float yaw=0;

    RoofSite(const Ring& ring,Vec3 centreGuess) {
        float longest=0;
        auto tryPoint=[&](Vec3 p) {
            if (!pointInRing(ring,p.x,p.z)) return;
            float clearance=1e10f;
            for (size_t i=0;i<ring.size();++i) {
                Vec3 a=ring[i], d=ring[(i+1)%ring.size()]-a;
                float t=std::clamp(dot(p-a,d)/std::max(.00001f,dot(d,d)),0.f,1.f);
                clearance=std::min(clearance,length(p-a-d*t));
            }
            if (clearance>radius) { radius=clearance; centre=p; }
        };
        tryPoint(centreGuess);
        for (size_t j=0;j<ring.size();++j) {
            Vec3 a=ring[j], b=ring[(j+1)%ring.size()];
            if (length(b-a)>longest) {
                longest=length(b-a);
                yaw=std::atan2(b.z-a.z,b.x-a.x);
            }
            tryPoint((a+b+centreGuess)*(.33333333f));
        }
    }
};

inline void roofSlab(Geo& g,const Ring& outline,float height,Color tint,Material m,bool down=false) {
    Ring top=outline;
    for (auto &p:top) p.y=height;
    auto start=g.mark();
    g.polygon(top,tint,m);
    if (down) {
        for (size_t j=start.v;j<g.m.v.size();++j) g.m.v[j].n=-up;
        for (size_t j=start.i;j<g.m.i.size();j+=3) std::swap(g.m.i[j],g.m.i[j+1]);
    }
}

// Small hips on four-sided villas, clerestories and pyramid chimney caps.
inline void hip(Geo& g,const Ring& outline,float spring,float rise,Color tile) {
    auto p=outline;
    if (length(p[1]-p[0])<length(p[2]-p[1])) std::rotate(p.begin(),p.begin()+1,p.end());
    for (Vec3& v:p) v.y=spring;
    Vec3 s=(p[0]+p[3])*.5f, t=(p[1]+p[2])*.5f;
    float f=std::min(.5f,.44f*length(p[0]-p[3])/std::max(.01f,length(t-s)));
    Vec3 a=s+(t-s)*f+up*rise, b=t+(s-t)*f+up*rise;
    if (length(b-a)<.05f) {
        for (int i=0;i<4;++i) g.tri(p[i],p[(i+1)%4],(a+b)*.5f,tile,Tile);
    } else {
        g.quad(p[0],p[1],b,a,tile,Tile);
        g.tri(p[1],p[2],b,tile,Tile);
        g.quad(p[2],p[3],a,b,tile,Tile);
        g.tri(p[3],p[0],a,tile,Tile);
    }
}
inline Ring rectangle(float x,float z) {return {{-x,0,z},{x,0,z},{x,0,-z},{-x,0,-z}};}

// Low pitched clay eaves on concave palazzi lead to the flat service deck.
// Adjacent edges meet at a shared mitre. Reject insets which cross a return.
inline void tiledRoof(Geo& g,const Ring& ring,float y,Color tile) {
    if (ring.size()==4) {
        Vec3 centre=(ring[0]+ring[1]+ring[2]+ring[3])*.25f;
        if (pointInRing(ring,centre.x,centre.z)) {
            float narrow=std::min(length(ring[0]-ring[1]),length(ring[1]-ring[2]));
            if (narrow>2.f) {
                hip(g,ring,y,std::min(2.61f,narrow*.135f),tile);
                return;
            }
        }
    }
    Ring deck=ring;
    size_t n=ring.size();
    float run=2.59f;
    for (size_t i=0;i<n;++i) {
        Vec3 incoming=ring[i]-ring[(i+n-1)%n], outgoing=ring[(i+1)%n]-ring[i];
        Vec3 l=cross(up,unit(incoming)), r=cross(up,unit(outgoing));
        Vec3 delta=(l+r)/std::max(.123f,1.f+dot(l,r));
        float d=std::min({run,.40f*length(incoming),.40f*length(outgoing)});
        deck[i]=ring[i]+delta*d;
        if (!pointInRing(ring,deck[i].x,deck[i].z)) {
            roofSlab(g,ring,y,tile,Tile);
            return;
        }
    }
    float h=y+1.21f;
    for (size_t i=0;i<n;++i) {
        size_t j=(i+1)%n;
        Vec3 a=ring[i]+up*y, b=ring[j]+up*y, c=deck[j]+up*h, d=deck[i]+up*h;
        g.tri(a,b,c,tile,Tile);
        g.tri(a,c,d,tile,Tile);
    }
    roofSlab(g,deck,h,limestone*.92f,Concrete);
}

enum class Head { Flue, Lantern, Belvedere, Lattice, Screen, Stepped, Minaret, Cupola, Attic };

// Crown templates have the same physical dimensions at every distance.
inline Geo crown(Head kind,bool detailed) {
    Geo g;
    if (kind==Head::Attic) {
        // Viva's five lancets stand on a stepped attic in front of the dome.
        // Their height is independent of the span of the two outer wings.
        Elevation e(Bay::Lancet,1,detailed?Lod::Middle:Lod::Far);
        e.g.box({0,2.083f,-1.263f},{21.004f,4.224f,2.526f},ivory,Stone);
        for (int j=-2;j<=2;++j) {
            float x=j*3.866f;
            e.glass(x,.301f,2.62f,2.112f,-2,.101f);
            e.arch(x,2.413f,1.31f,1.342f,.168f,limestone,seaGlass,ArchShape::Pointed,.31f,true,true);
            if (detailed) {
                e.relief(x,.218f,.095f,3.35f,.219f,bronze,Metal);
                e.relief(x,.258f,2.886f,.176f,.254f,limestone,Stone);
            }
        }
        e.g.box({0,4.238f,-1.244f},{21.741f,.319f,3.091f},limestone,Stone);
        for (float s : {-1.f,1.f})
            e.g.box({s*11.396f,1.191f,-1.262f},{1.926f,2.466f,2.54f},ivory,Stone);
        return std::move(e.g);
    }
    if (kind==Head::Flue) {
        g.box({0,.633f,0},{1.02f,1.31f,1.02f},ivory);
        for (int j=0;j<4;++j) {
            float a=j*pi*.5f;
            g.box(-forward(a)*.52f+up*.94f,{.568f,.485f,.044f},iron,Metal,a);
            if (detailed) for (int k=0;k<3;++k)
                g.box(-forward(a)*.553f+up*(.775f+k*.15f),{.61f,.034f,.059f},limestone,Metal,a);
        }
        g.box({0,1.286f,0},{1.44f,.148f,1.44f},ivory);
        hip(g,rectangle(.726f,.726f),1.357f,.296f,umber);
        return g;
    }
    if (kind==Head::Minaret) {
        g.cone({},up*15,1.36f,.917f,limestone,Stone,10);
        g.cone(up*12,up*13.2f,1.12f,1.69f,ivory,Stone,10);
        g.tube(up*13.2f,up*13.83f,1.71f,ivory,Stone,10);
        g.tube(up*15,up*17.41f,.749f,ivory,Stone,10);
        g.cone(up*17.41f,up*20,.847f,0,copper,Metal,10);
        return g;
    }
    if (kind==Head::Lattice || kind==Head::Cupola) {
        Color colour=kind==Head::Lattice ? copper : ivory;
        int sides=detailed?32:16;
        g.tube({},up*1.96f,10.77f,limestone,Stone,sides);
        g.tube(up*1.91f,up*2.36f,11.38f,ivory,Stone,sides);
        g.dome(up*2.35f,{10.36f,9.57f,10.36f},kind==Head::Lattice?bronze:limestone,
               kind==Head::Lattice?Metal:Stucco,sides,detailed?9:5);
        // Opposing helical ribs make the crossed rose-coloured crowns on Viva.
        for (int k=0;k<(detailed?16:10);++k) {
            for (int sign : {-1,1}) {
                if (sign==1 && kind==Head::Cupola) continue;
                Ring path;
                int n=detailed?8:4;
                for (int i=0;i<=n;++i) {
                    float angle=1.505f*i/n;
                    float a=k*2*pi/(detailed?16:10)+sign*(kind==Head::Lattice?.871f:0.f)*angle;
                    path.push_back(right(a)*((10.517f+.069f*sign)*std::cos(angle))+
                                   up*(2.353f+9.681f*std::sin(angle)));
                }
                if (detailed) g.pipe(path,.224f,colour,Metal,5);
                else for (int j=0;j<n;++j) {
                    Vec3 offset=unit(cross(path[j+1]-path[j],path[j]-up*2.35f))*.277f;
                    g.quad(path[j]-offset,path[j]+offset,path[j+1]+offset,path[j+1]-offset,colour,Metal);
                }
            }
        }
        g.tube(up*11.77f,up*12.285f,.93f,colour,Metal,10);
        return g;
    }
    if (kind==Head::Screen) {
        g.tube({},up*4.17f,10.33f,iron,Metal,16);
        for (int i=0;i<20;++i) {
            float a=i*pi*.1f;
            Vec3 b=right(a)*10.589f, t=right(a)*8.275f+up*8.51f;
            g.beam(b,t,.422f,.619f,ivory,Metal);
            if (detailed) g.beam(b,right(a+.31416f)*8.275f+up*8.51f,.17f,.20f,limestone,Metal);
        }
        g.tube(up*8.39f,up*8.84f,8.58f,limestone,Metal,20);
        return g;
    }
    if (kind==Head::Stepped) {
        for (int j=0;j<3;++j) {
            float y=j*3.022f;
            g.box(up*(y+1.528f),{22.f-4*j,3.061f,17.f-3*j},seaGlass,Glass);
            g.box(up*(y+2.957f),{22.5f-4*j,.295f,17.57f-3*j},ivory,Metal);
            if (detailed) for (float s : {-1.f,1.f}) for (int k=-3;k<=3;++k)
                g.box({k*(3.33f-.63f*j),y+1.464f,s*(8.52f-1.5f*j)},{.247f,2.913f,.22f},ivory,Metal);
        }
        return g;
    }
    g.box({0,1.27f,0},{21.703f,2.546f,17.507f},limestone,Stone);
    g.box({0,2.594f,0},{22.644f,.464f,18.485f},ivory);
    hip(g,rectangle(11.33f,9.258f),2.816f,3.94f,umber);
    if (kind==Head::Lantern) {
        g.box({0,6.72f,0},{5.942f,3.38f,5.94f},ivory);
        g.box({0,8.614f,0},{6.511f,.435f,6.50f},limestone);
        for (int j=0;j<4;++j) {
            float a=j*pi*.5f;
            g.box(-forward(a)*2.991f+up*7.257f,{4.531f,1.84f,.06f},pane,Glass,a);
            for (float s : {-1.f,1.f})
                g.box(-forward(a)*3.06f+right(a)*s*.724f+up*7.244f,{.357f,2.02f,.239f},ivory,Stucco,a);
        }
        g.dome(up*8.811f,{3.013f,2.22f,3.013f},copper,Metal,12,4);
        g.cone(up*10.85f,up*12.277f,.10f,.021f,bronze,Metal,6);
    }
    return g;
}

// The opposite shore is visible from several kilometres out. Model bands of
// glass and stone on the real rings, with setbacks or twisting floor plates.
// There are no repeated unit windows to submit at this angular size.
inline void skyline(Geo& g,const Way& way,const Ring& ring,Vec3 centre,uint32_t seed) {
    constexpr Color hues[]={{.312f,.466f,.548f},{.392f,.537f,.571f},{.425f,.49f,.567f},
                             {.468f,.533f,.579f},{.519f,.617f,.649f},{.526f,.506f,.486f}};
    float h=buildingHeight(way), base=buildingMinHeight(way);
    bool twist=way.id==153463293, waist=way.id==152653058, palms=way.id==153463375 || way.id==153463378;
    bool lusail=way.id>=1100898653 && way.id<=1100898656;
    int n=std::clamp(int(h/11.f),8,23);
    auto at=[&](Vec3 p,float f) {
        float turn=twist?1.037f*f:lusail?.259f*f:0.f;
        float scale=waist ? 1-.31f*std::sin(f*pi) :
                    lusail ? 1-.242f*std::sin(f*pi*.833f) :
                    palms ? 1-.39f*std::max(0.f,(f-.774f)/.226f) :
                    1-(seed%4)*.039f*f-.151f*std::max(0.f,8*f-7);
        Vec3 offset=p-centre;
        return centre+(right(turn)*offset.x-forward(turn)*offset.z)*scale
                     +up*((base>0?base:-.25f)*(1-f)+h*f);
    };
    bool residential=way.get("building")=="residential" || way.get("building")=="apartments";
    for (size_t k=0;k<ring.size();++k) {
        Vec3 p=ring[k], q=ring[(k+1)%ring.size()];
        for (int j=0;j<n;++j) {
            float a=float(j)/n, b=(j+(residential?.674f:.862f))/n, c=float(j+1)/n;
            Vec3 l=at(p,a), r=at(q,a), lt=at(p,b), rt=at(q,b);
            g.quad(l,r,rt,lt,hues[seed%6]*(j%3==0?.915f:1.f),Glass);
            g.quad(lt,rt,at(q,c),at(p,c),residential?limestone:hues[seed%6]*1.24f,
                   residential?Stone:Metal);
            if (length(q-p)>12.f && (waist || lusail || (seed%3==0))) {
                Vec3 d=unit(cross(r-l,up))*.143f;
                float f=std::min(.26f,1.1f/length(r-l));
                Vec3 a0=at(p,c), a1=at(q,c);
                g.quad(l+d,l+(r-l)*f+d,a0+(a1-a0)*f+d,a0+d,ivory,Metal);
            }
        }
    }
    Ring top;
    for (Vec3 p:ring) top.push_back(at(p,1));
    g.polygon(top,limestone,Concrete);
}
} // namespace pearl::districts
