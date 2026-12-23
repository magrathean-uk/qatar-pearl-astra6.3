#pragma once
// The two ends of the Via Marsa Arabia passage. Private to Districts.cpp.
// Local +x is right on the drive out, +z looks back towards Street 110.
#include "DistrictsRoofs.hpp"
#include "MarsaShopfront.hpp"
#include "PortalFurniture.hpp"
#include "SolidShapes.hpp"

namespace pearl::districts::marsa {
constexpr Vec3 bridge=marsa_span::origin;
constexpr int64_t building=489870262, south=489870261, north=489870263;
constexpr int64_t jeweller=1245834920; // Zabarjad, also mapped inside the south retail block
constexpr Color cream{.965f,.868f,.702f}, light{.995f,.917f,.763f}, buff{.895f,.735f,.542f},
                earth{.765f,.389f,.258f}, garnet{.568f,.248f,.176f}, recess{.195f,.151f,.128f},
                cedar{.421f,.262f,.197f}, brass{.849f,.573f,.273f}, patina{.116f,.136f,.129f};
constexpr Vec3 front{0,0,1};
// The street-side arch is set well behind the pair of sconce pilasters.
// This offset centres the vaulted part between the two arch planes.
constexpr float setback=3.44f, centreZ=-setback*.5f;
// The two mapped lanes reach +6.36 m and -4.94 m at their widest.
// Bias only the ground passage. The ornament is on the survey axis.
constexpr float driveX=.66f;

// Match one consecutive chain on each footprint. Keep both end corners
// and every original edge index. Recess the intermediate roof vertices
// under the finished balcony, including on the narrow nested shop.
struct Frontage {
    Ring original, inset;

    void fit(const MapData& map,int64_t id,std::initializer_list<GeoPt> ties) {
        const Way* plot=nullptr;
        for (auto& w:map.ways) if (w.id==id) {
            if (plot || !w.closed || w.get("pearl")!="building" || w.get("building")!="retail" ||
                buildingMinHeight(w)!=0 || std::abs(buildingHeight(w)-8)>.01f) return;
            plot=&w;
        }
        if (!plot) return;
        auto r=Geo::cleanRing(plot->pts);
        if (id==jeweller?r.size()!=ties.size():r.size()<=ties.size()) return;
        for (size_t i=0;i<r.size();++i) {
            Ring chain;
            for (auto tie:ties) {
                Vec3 p=r[(i+chain.size())%r.size()];
                if (length(p-marsa_span::point(tie.x,tie.y))>.16f) break;
                chain.push_back(p);
            }
            if (chain.size()!=ties.size()) continue;
            original=inset=chain;
            float depth=id==jeweller?2.08f:3.62f;
            for (size_t j=1;j+1<chain.size();++j)
                inset[j]+=unit(chain[j]-marsa_span::point(-65.8f,0))*depth;
            return;
        }
    }
    void tuck(Vec3& p) const {
        for (size_t i=1;i+1<original.size();++i) if (length(p-original[i])<.001f) {
            p=inset[i];
            return;
        }
    }
    bool replaces(Vec3 a,Vec3 b) const {
        for (size_t i=1;i<inset.size();++i)
            if (length(a-inset[i-1])<.001f && length(b-inset[i])<.001f) return true;
        return false;
    }
};

struct Plan {
    const Way* gate=nullptr;
    const Vec3 along=marsa_span::axis, across=marsa_span::across;
    const float yaw=std::atan2(across.z,across.x);
    Vec3 centre{}, quayA{}, quayB{}, quayC{};
    float half=0;
    Frontage left,right,overlap;

    // Register in the measured bridge frame. The shallow notch on the south
    // belongs to the adjoining shop. Use the full depth, not the centroid.
    explicit Plan(const MapData& map) {
        for (const Way& w:map.ways) if (w.id==building && w.get("pearl")=="building") {
            if (gate) {gate=nullptr; return;}
            if (!w.closed || buildingMinHeight(w)!=0 || buildingHeight(w)<=0) return;
            auto r=Geo::cleanRing(w.pts);
            if (r.size()<4) return;
            float start=0,end=-100;
            for (auto p:r) {
                float t=dot(p-bridge,along), x=dot(p-bridge,across);
                if (!std::isfinite(t+x) || std::abs(x)>16) return;
                start=std::min(start,t);
                end=std::max(end,t);
            }
            if (start< -37.5f || start> -34 || end< -7 || end> -4) return;
            // Locate the two intact quay edges in either winding. Small
            // changes to the frontage or its start vertex need no remap.
            for (size_t j=0;j<r.size();++j) {
                Vec3 a=r[j],b=r[(j+1)%r.size()],c=r[(j+2)%r.size()];
                if (dot(b-bridge,along)<end-.6f || dot(c-bridge,along)<end-.6f ||
                    dot(b-bridge,across)<12 || dot(c-bridge,across)>-12 ||
                    std::abs(dot(a-b,across))>1 || dot(b-a,along)<12) continue;
                quayA=a; quayB=b; quayC=c;
                half=(end-start)*.5f;
                centre=bridge+along*((start+end)*.5f);
                if (pointInRing(r,centre.x,centre.z)) gate=&w;
                break;
            }
        }
        if (!gate) return;
        left.fit(map,north,{{-77.45f,-28.62f},{-64.84f,-30.36f},{-54.08f,-27.39f},
                            {-49.16f,-24.90f},{-40.07f,-13.78f}});
        right.fit(map,south,{{-42.01f,16.54f},{-52.23f,26.f},{-66.70f,30.76f},{-75.84f,29.17f},
                             {-81.19f,26.60f},{-84.43f,25.51f},{-88.26f,23.24f}});
        // The two junctions follow the existing splay correction in join().
        if (!left.inset.empty()) left.inset.back()=wingCorner(north);
        if (!right.inset.empty()) {
            right.inset.front()=wingCorner(south);
            // The Zabarjad polygon is a second ground-to-8 m shell across
            // the fourth bay. Its back edge stays in the district builder.
            overlap.fit(map,jeweller,{{-70.31f,35.88f},{-69.56f,30.25f},{-75.84f,29.17f},
                                      {-75.82f,30.40f},{-77.63f,33.38f}});
            // A map without the nested plot needs no cuts. A changed or
            // split shop still occupying this bay must keep its own facade.
            if (overlap.inset.empty()) {
                auto inBay=[](Vec3 p){return length(p-marsa_span::point(-73,31))<6;};
                for (auto& w:map.ways) if (w.id==jeweller && w.closed &&
                    std::any_of(w.pts.begin(),w.pts.end(),inBay)) right={};
            }
        }
    }
    Vec3 at(float x,float z) const {return centre+across*x-along*z;}
    Vec3 wingCorner(int64_t id) const {return id==north?at(-20.43f,24.32f):at(20.90f,22.37f);}
    Vec3 local(Vec3 p) const {return {dot(p-centre,across),p.y,dot(centre-p,along)};}

    // The old south return carried a projecting arcade *inside* the road.
    // Tuck the party walls and their roof under the two splayed loggias.
    // Retain the original edge numbering, so the next shops keep their seeds.
    void join(int64_t id,Ring& r) const {
        if (id==jeweller) {
            for (Vec3& p:r) overlap.tuck(p);
            return;
        }
        if (!gate || (id!=south && id!=north)) return;
        for (Vec3& p:r) {
            auto [x,y,z]=local(p);
            if (id==south && std::abs(x-6.51f)<.5f && z> -1 && z<18)
                p=at(11.48f,std::min(z,14.6f));
            // Keep the covered corner inside the outer jamb. At the old
            // splay the 8 m party roof cut through the right-hand grille.
            if (id==south && std::abs(x-16.54f)<.6f && std::abs(z-21.28f)<1.6f) p=wingCorner(id);
            if (id==north && std::abs(x+13.78f)<.6f && std::abs(z-19.34f)<1.6f) p=wingCorner(id);
            (id==north?left:right).tuck(p);
        }
    }
    bool behind(int64_t id,Vec3 a,Vec3 b) const {
        if (id==jeweller) return overlap.replaces(a,b);
        if (!gate || (id!=south && id!=north)) return false;
        auto inside=[&](Vec3 p) {
            Vec3 q=local(p);
            return std::abs(q.x)<21 && q.z> -2 && q.z<25;
        };
        return (inside(a) && inside(b)) || (id==north?left:right).replaces(a,b);
    }
};

inline void face(Geo& g,float x,float y,float z,float w,float h,Color c,Material m=Stucco) {
    float l=x-w*.5f, r=x+w*.5f;
    g.quad({l,y,z},{r,y,z},{r,y+h,z},{l,y+h,z},c,m);
}

// A rectangular moulding with a shadow line along the inside edge.
inline void border(Geo& g,float x,float y,float z,float w,float h,float d,Color c,Material m=Stone) {
    for (float s:{-1.f,1.f}) {
        face(g,x+s*(w-d)*.5f,y,z,d,h,c,m);
        face(g,x,s<0?y:y+h-d,z,w-2*d,d,s<0?c:c*.84f,m);
    }
}

inline void lozenge(Geo& g,float x,float y,float z,float r,Color c,Material m=Stucco) {
    g.quad({x-r,y,z},{x,y-r,z},{x+r,y,z},{x,y+r,z},c,m);
}

// The arch goes well below the horizontal diameter. The concentric bands
// are elliptical in elevation. Both feet land on the projecting springers.
inline Vec3 curve(float angle,float f,float z) {
    return {std::sin(angle)*(6.37f+2.07f*f),12.96f+std::cos(angle)*(6.84f+2.4f*f),z};
}
constexpr float sweep=2.275f;

inline void spandrels(Geo& g,Lod lod) {
    // Fill only the corners outside the voussoirs. A square red panel
    // behind the ring would mask the recessed grille and the fanlights.
    int n=lod==Lod::Far?12:36;
    for (float s:{-1.f,1.f}) {
        for (int j=0;j<n;++j) {
            Vec3 a=curve(s*sweep*j/n,.935f,0),b=curve(s*sweep*(j+1)/n,.935f,0);
            Vec3 c{s*8.84f,b.y,0},d{s*8.84f,a.y,0};
            if (s>0) g.quad(a,b,c,d,garnet,Tile);
            else g.quad(d,c,b,a,garnet,Tile);
        }
        face(g,s*7.41f,6.91f,0,2.86f,curve(sweep,.935f,0).y-6.91f,garnet,Tile);
    }
    float top=curve(0,.935f,0).y;
    face(g,0,top,0,17.68f,22.48f-top,garnet,Tile);
    if (lod==Lod::Far) return;
    // Interlocking fired-clay diamonds, with a dark centre and a glint at
    // the foot of each incision. Keep every corner behind the outer roll.
    for (int j=0;j<56;++j) for (int i=-15;i<=15;++i) {
        float x=.556f*(i+.5f*(j%2)),y=7.24f+j*.272f;
        float dx=x/8.44f, dy=(y-12.96f)/9.24f;
        if (dx*dx+dy*dy<1.008f || std::abs(x)>8.61f || y>22.25f) continue;
        lozenge(g,x,y,.016f,.238f,earth*.94f,Tile);
        lozenge(g,x,y,.029f,.166f,garnet*.76f,Tile);
        if (lod==Lod::Near) lozenge(g,x,y,.041f,.074f,buff*.81f,Stone);
    }
}

inline Geo archivolt(Lod lod) {
    Geo g;
    const bool close=lod==Lod::Near, far=lod==Lod::Far;
    spandrels(g,lod);
    // 15 sunken red stones alternate with 16 warm voussoirs. The cream
    // ribs, outer lip and dark soffit continue around both lower returns.
    constexpr int stones=31;
    for (int j=0;j<stones;++j) {
        float a=sweep*(2.f*j/stones-1),b=sweep*(2.f*(j+1)/stones-1);
        bool red=(j&1)!=0;
        float z=red?.876f:.937f;
        Color c=(red?earth:cream)*(1-.012f*((j*7)%4));
        auto band=[&](float f0,float f1,float z0,float z1,Color tint) {
            g.quad(curve(a,f0,z0),curve(b,f0,z0),curve(b,f1,z1),curve(a,f1,z1),tint,Stone);
        };
        band(0,0,-3.37f,z,c*.68f);
        band(0,.957f,z,z,c);
        band(.957f,1,z,z+.036f,light);
        if (!far) band(1,1,z+.036f,-.04f,buff);
        if (!far) {
            // A bevel and a fine shadow groove on the radial joints.
            for (float t:{a,b}) {
                float k=t==a?.008f:-.008f;
                Vec3 p=curve(t,0,.959f),q=curve(t,1,.978f);
                Vec3 r=curve(t+k,.97f,z),s=curve(t+k,0,z);
                if (k>0) g.quad(p,s,r,q,cream,Stone);
                else g.quad(q,r,s,p,buff,Stone);
                if (red) g.quad(curve(t,0,z),curve(t,1,z),q,p,garnet,Stone);
            }
        }
        if (red && close) {
            band(.036f,.057f,z+.009f,z+.022f,garnet);
            band(.875f,.898f,z+.023f,z+.01f,garnet);
            // Twin curled leaves on the red keystones.
            float t=(a+b)*.5f;
            for (float s:{-1.f,1.f}) {
                Vec3 p=curve(t+s*.056f,.88f,.897f);
                for (auto v:std::array<GeoPt,5>{{{.026f,.868f},{.006f,.81f},{.002f,.747f},
                                                 {.013f,.726f},{.018f,.769f}}}) {
                    Vec3 q=curve(t+s*v.x,v.y,.897f);
                    g.beam(p,q,.029f,.032f,buff*.83f,Stone);
                    p=q;
                }
            }
        }
    }
    for (float s:{-1.f,1.f}) {
        float a=s*sweep;
        Vec3 p=curve(a,0,-3.37f),q=curve(a,1,-3.37f),r=curve(a,1,.974f),t=curve(a,0,.937f);
        if (s>0) g.quad(p,q,r,t,buff*.77f,Stone);
        else g.quad(t,r,q,p,buff*.77f,Stone);
        g.box({s*9.51f,15.59f,-1.46f},{1.43f,17.82f,3.65f},cream,Stone);
        g.box({s*7.79f,6.93f,-.15f},{3.12f,.33f,1.37f},buff,Stone);
        g.box({s*7.81f,7.112f,-.14f},{3.17f,.096f,1.45f},light,Stone);
    }
    g.box({0,23.39f,-1.52f},{20.44f,1.99f,3.76f},cream,Stone);
    g.box({0,24.51f,-1.56f},{20.85f,.27f,3.99f},light,Stone);
    if (!far) {
        for (float s:{-1.f,1.f}) {
            g.box({s*8.85f,14.69f,.33f},{.162f,15.68f,.26f},light,Stone);
            g.box({s*10.06f,15.58f,.36f},{.18f,17.23f,.21f},light,Stone);
            for (int i=0;i<27;++i) lozenge(g,s*9.48f,7.49f+i*.55f,.381f,.254f,buff*1.03f,Stone);
        }
        for (float y:{22.46f,24.12f}) g.box({0,y,.353f},{20.28f,.163f,.24f},light,Stone);
        for (int i=-17;i<=17;++i) lozenge(g,i*.55f,23.29f,.39f,.252f,buff*1.04f,Stone);
    }
    return g;
}

// Open square fretwork. Each course is offset by half a cell. The back of
// the lower rail is lit by three fanlights, visible through the holes.
inline void fret(Geo& g,float x,float y,float z,float w,float h,Color c,Lod lod) {
    int rows=lod==Lod::Far?0:lod==Lod::Near?6:4;
    if (!rows) {face(g,x,y,z,w,h,c*.86f,Wood); return;}
    float dy=h/rows;
    int cols=int(w/(1.25f*dy));
    float dx=w/cols;
    for (int j=0;j<rows;++j) {
        float base=y+dy*j;
        face(g,x,base,z,w,dy*.34f,c,Wood);
        for (int i=0;i<=cols;++i) {
            if (j%2 && i==cols) break;
            float u=x-w*.5f+(i+.5f*(j%2))*dx;
            face(g,u,base+.34f*dy,z,dx*.43f,.66f*dy,c*.93f,Wood);
        }
    }
    for (float b:{y,y+h}) g.box({x,b,z-.019f},{w+.04f,.083f,.149f},c*.81f,Wood);
}

// A row of blind cusped arches under the timber screen. The cut-out line
// follows the rolled heads rather than a rectangular row of punched holes.
inline float head(float x) {
    float u=std::abs(x-std::round(x/3.81f)*3.81f)/1.905f;
    return 15.14f+1.94f*(1-u*u*.43f-u*.57f)+.082f*std::cos(u*8*pi);
}

// Two courses of pierced lattice, cut flush with the edges of the inset.
// Each diagonal is one strip, even where it crosses a dozen openings.
inline void lattice(Geo& g,float x,float y,float z,float w,float h,float pitch,
                    float gauge,Color c,Material material) {
    for (float s:{-1.f,1.f}) for (float t=.5f*pitch-h;t<w;t+=pitch) {
        float a=std::max(0.f,t),b=std::min(w,t+h);
        auto at=[&](float u,float dy) {
            return Vec3{x-w*.5f+u,y+h*.5f+s*(u-t-h*.5f)+dy,z+s*.006f};
        };
        g.quad(at(a,-gauge),at(b,-gauge),at(b,gauge),at(a,gauge),s>0?c:c*.88f,material);
    }
}

inline Geo restaurant(Lod lod) {
    Geo g;
    bool far=lod==Lod::Far;
    constexpr Color oak{.518f,.349f,.245f};
    constexpr Color alabaster{.979f,.933f,.735f},walnut{.292f,.261f,.223f};
    constexpr float board=-.68f;
    face(g,0,6.09f,-3.32f,18.6f,16.73f,{.167f,.136f,.111f},Wood);
    face(g,0,12.04f,-3.29f,13.05f,5.23f,{.262f,.247f,.201f},Wood);
    if (far) {
        for (int i=-1;i<=1;++i)
            g.disc({i*3.81f,8.23f,-2.81f},1.14f,front,alabaster,Lamp,10);
        face(g,0,9.96f,board,13.62f,2.16f,walnut,Wood);
        face(g,0,12.28f,board,12.94f,1.04f,oak,Wood);
        return g;
    }
    // Keep the lower lines clear of the lintel when seen from a driver's
    // eye. The face of the board projects 2.13 m beyond the round lights.
    auto letters=g.mark();
    shopfront::restaurant(g,lod);
    g.transform(letters,{0,10.89f,board});
    if (lod==Lod::Near) {
        // Fine horizontal rails visible in the shade between the lights.
        for (int i=0;i<17;++i)
            face(g,0,7.852f+i*.112f,-3.27f,12.32f,.028f,recess*1.42f,Wood);
    }
    g.box({0,14.646f,-3.209f},{1.865f,.928f,.17f},brass,Metal);
    border(g,0,14.214f,-3.098f,1.801f,.858f,.043f,light,Metal);
    for (int j=-2;j<=2;++j)
        lozenge(g,j*.309f,14.643f,-3.091f,j==0?.224f:.137f,bronze,Metal);
    for (int j=-1;j<=1;++j) {
        float x=j*3.81f;
        // Round patterned lights set well behind the lower cedar rail.
        g.disc({x,8.23f,-2.84f},1.226f,front,oak,Metal,24);
        g.disc({x,8.23f,-2.81f},1.145f,front,alabaster,Lamp,24);
        if (lod==Lod::Near) {
            // Interlocking pierced hexagons. The glazing remains continuous
            // behind the grille, with no second layer of emitting surfaces.
            for (int k=-2;k<=2;++k) for (int i=-2;i<=2;++i) {
                float dx=.431f*(i+.5f*(k&1)),dy=.374f*k;
                if (dx*dx+dy*dy>.811f) continue;
                Vec3 centre{x+dx,8.23f+dy,-2.766f};
                for (int n=0;n<6;++n) {
                    auto knot=[&](int j,float r) {
                        float a=j*pi/3;
                        return centre+Vec3{std::sin(a)*r,std::cos(a)*r,0};
                    };
                    g.quad(knot(n,.207f),knot(n+1,.207f),knot(n+1,.249f),knot(n,.249f),
                           n%2?cream:buff,Stone);
                }
            }
        }
        for (float s:{-1.f,1.f}) {
            float p=x+1.667f*s;
            g.box({p,13.34f,-2.89f},{.154f,4.32f,.305f},oak,Wood);
            g.box({p,15.28f,-2.84f},{.26f,.231f,.354f},buff*.73f,Wood);
            g.box({p,11.41f,board-.055f},{.304f,1.406f,.379f},oak,Wood);
            g.box({p,12.793f,board-.072f},{.153f,1.293f,.286f},oak,Wood);
        }
    }
    g.box({0,11.04f,board-1.312f},{13.62f,2.16f,2.624f},walnut,Wood);
    g.box({0,9.915f,board-1.302f},{13.14f,.196f,2.69f},recess,Wood);
    constexpr Color maple{.816f,.627f,.472f};
    lattice(g,0,12.34f,board-.026f,12.91f,1.03f,lod==Lod::Near?.29f:.41f,.055f,maple,Wood);
    for (float h:{12.34f,13.37f}) g.box({0,h,board-.041f},{12.95f,.119f,.149f},maple,Wood);
    g.box({0,12.175f,board-.105f},{13.1f,.296f,.417f},cedar,Wood);
    int steps=lod==Lod::Near?96:48;
    for (int j=0;j<steps;++j) {
        float x=-6.46f+j*12.92f/steps,u=x+12.92f/steps;
        Vec3 a{x,head(x),-2.847f},b{u,head(u),-2.847f};
        g.quad(a,b,{u,20.37f,b.z},{x,20.37f,a.z},oak*.837f,Wood);
        g.quad(a-front*.378f,b-front*.378f,b,a,recess,Wood);
    }
    // Staggered octagonal wells, a lighter arris on the lower cheek.
    for (int j=0;j<14;++j) for (int i=-10;i<=10;++i) {
        float x=(i+.5f*(j%2))*.645f, y=15.34f+j*.335f;
        if (y<head(x)+.137f || x*x+(y-12.96f)*(y-12.96f)*.867f>40.45f) continue;
        lozenge(g,x,y,-2.81f,.305f,oak*1.1f,Wood);
        lozenge(g,x,y,-2.79f,.238f,oak*.75f,Wood);
        g.disc({x,y,-2.769f},.115f,front,{.093f,.079f,.061f},Wood,8);
        if (lod==Lod::Near)
            for (float s:{-1.f,1.f}) lozenge(g,x+s*.181f,y,-2.756f,.047f,buff*.83f,Wood);
    }
    return g;
}

inline Geo glazing() {
    Geo g;
    face(g,0,6.11f,-3.315f,18.64f,16.43f,{.308f,.357f,.355f},Glass);
    for (int i=-3;i<=3;++i)
        g.box({i*1.892f,13.36f,-3.174f},{.096f,13.94f,.292f},bronze,Metal);
    for (int i=-3;i<=3;++i)
        g.box({0,13.12f+1.924f*i,-3.21f},{13.06f,.091f,.244f},bronze,Metal);
    return g;
}

// The quay has a glazed arched door on each shoulder, independent of
// the much larger curtain wall above the carriageway.
inline Geo quayDoor() {
    Geo g;
    constexpr float spring=3.23f;
    auto arc=[](float a,float r,float z) {
        return Vec3{r*std::sin(a),spring+r*std::cos(a),z};
    };
    for (int i=0;i<18;++i) {
        float a=pi*(float(i)/18-.5f),b=pi*(float(i+1)/18-.5f);
        Vec3 p=arc(a,1.234f,.31f),q=arc(b,1.234f,.31f);
        g.quad(p,q,arc(b,1.527f,.31f),arc(a,1.527f,.31f),i%3?cream:light,Stone);
        g.quad(p-front*.33f,q-front*.33f,q,p,buff*.71f,Stone);
        g.quad(arc(a,1.527f,.31f),arc(b,1.527f,.31f),arc(b,1.527f,0),arc(a,1.527f,0),buff,Stone);
        g.tri({0,spring,.042f},arc(b,1.25f,.042f),arc(a,1.25f,.042f),pane,Glass);
        if (i%3==0) g.beam({0,spring,.069f},arc(a,1.232f,.069f),.037f,.046f,bronze,Metal);
    }
    for (float s:{-1.f,1.f}) {
        g.box({1.38f*s,1.581f,.124f},{.293f,3.3f,.368f},cream,Stone);
        g.box({1.38f*s,spring,.154f},{.436f,.134f,.388f},light,Stone);
        face(g,.61f*s,.145f,.048f,1.209f,3.087f,pane,Glass);
        border(g,.61f*s,.145f,.092f,1.211f,3.087f,.058f,bronze,Metal);
        g.box({s*.124f,1.483f,.142f},{.052f,.814f,.145f},brass,Metal);
    }
    for (float y:{.236f,2.618f,spring})
        g.box({0,y,.085f},{2.492f,.103f,.113f},bronze,Metal);
    g.box({0,.053f,.272f},{3.137f,.208f,.584f},limestone,Stone);
    border(g,0,5.251f,.042f,2.934f,1.756f,.122f,cream);
    for (int j=-2;j<=2;++j) {
        lozenge(g,j*.477f,6.12f,.061f,.235f,cream);
        lozenge(g,j*.477f,6.12f,.076f,.162f,buff*.82f);
    }
    g.box({0,7.561f,.11f},{3.837f,.253f,.334f},light,Stone);
    return g;
}

// The two waterfront returns have different lengths. Stretch this upper
// floor in x only, keeping reveal depth and the stone sill in metres.
inline Geo quayWindows() {
    Geo g;
    for (float y:{4.773f,7.596f}) g.box({0,y,.077f},{15.96f,.173f,.31f},cream,Stone);
    for (int j=0;j<4;++j) {
        float x=(j-1.5f)*4.f;
        g.box({x,5.978f,.075f},{2.357f,1.767f,.177f},light,Stone);
        face(g,x,5.222f,.178f,2.029f,1.472f,pane,Glass);
        face(g,x,5.222f,.202f,.064f,1.472f,bronze,Metal);
        g.box({x,5.131f,.144f},{2.681f,.13f,.354f},cream,Stone);
        for (float s:{-1.f,1.f})
            g.box({x+s*1.153f,5.975f,.173f},{.107f,1.689f,.205f},cream,Stone);
        g.box({x,6.891f,.14f},{2.638f,.161f,.369f},light,Stone);
        lozenge(g,x,7.235f,.027f,.215f,cream);
    }
    return g;
}

constexpr Color smokedCedar{.137f,.115f,.091f}, sillBronze{.484f,.428f,.363f};

inline void downlight(Geo& g,float x,float y,float z,bool lit) {
    // The rolled lip sits 10 mm below the diffuser and shades it at a rake.
    g.lathe({x,y,z},-up,{{.096f,.014f},{.064f,-.001f}},sillBronze*.71f,Metal,8);
    g.disc({x,y-.004f,z},.073f,-up,lit ? Color{1,.972f,.851f} : Color{.48f,.456f,.41f},
           lit ? Lamp : Paint,8);
}

inline Geo gallery(Lod lod) {
    Geo g;
    // The two closely spaced pairs of outriggers continue underneath.
    g.box({0,6.207f,-.935f},{14.56f,1.114f,2.33f},cedar,Wood);
    for (auto& v:g.m.v) if (v.n.y<-.9f) v.c=smokedCedar;
    g.box({0,6.842f,-.375f},{14.4f,.333f,1.71f},cedar*1.1f,Wood);
    fret(g,0,7.05f,.262f,12.05f,.956f,{.644f,.438f,.323f},lod);
    if (lod==Lod::Far) return g;
    for (float x:{-5.03f,-3.72f,-.81f,.81f,3.72f,5.03f})
        downlight(g,x,5.65f,-.142f,std::abs(x)==3.72f);
    for (float s:{-1.f,1.f}) for (float x:{1.806f,2.482f}) {
        g.box({x*s,6.236f,.42f},{.324f,1.752f,.424f},cedar*1.16f,Wood);
        g.box({x*s,7.568f,.315f},{.23f,1.147f,.214f},cedar,Wood);
        if (lod==Lod::Near) {
            g.box({x*s,8.111f,.315f},{.276f,.095f,.253f},buff*.84f,Wood);
            g.box({x*s,6.895f,.586f},{.351f,.063f,.047f},brass*.79f,Metal);
        }
    }
    return g;
}

// A caged bronze wall lamp, just under three metres high. The amber glass
// is luminous but the pierced caps and the bands are ordinary metal.
inline void sconce(Geo& g,float x,float z,bool detail) {
    g.box({x,4.45f,z-.181f},{.664f,2.549f,.206f},bronze,Metal);
    g.tube({x,3.37f,z},{x,5.53f,z},.338f,{.792f,.467f,.188f},Lamp,8);
    for (float s:{-1.f,1.f}) {
        g.lathe({x,4.45f+1.076f*s,z},up*s,{{.372f,0},{.368f,.084f},{.178f,.249f},{.063f,.265f},{0,.335f}},brass,Metal,8);
        if (detail) g.tube({x,4.45f+s*.488f,z},{x,4.45f+s*.488f+.042f,z},.354f,bronze,Metal,8);
    }
    if (detail) for (int j=-2;j<=2;++j) {
        float a=j*pi*.25f;
        g.box({x+.34f*std::sin(a),4.45f,z+.34f*std::cos(a)},{.036f,2.19f,.036f},bronze,Metal);
    }
}

inline Geo piers(Lod lod) {
    Geo g;
    for (float s:{-1.f,1.f}) {
        float x=s*10.36f;
        g.box({x,9.121f,1.24f+centreZ},{2.169f,18.66f,2.92f+setback},cream,Stone);
        g.box({x,.613f,1.31f+centreZ},{2.401f,1.65f,2.938f+setback},buff,Stone);
        g.box({x,1.459f,1.39f},{2.431f,.152f,2.83f},brass,Metal);
        g.box({x,18.46f,1.29f+centreZ},{2.36f,.241f,3.083f+setback},light,Stone);
        if (lod!=Lod::Far) {
            for (auto [base,h]:std::array<GeoPt,3>{{{1.91f,5.85f},{8.09f,3.03f},{11.52f,5.88f}}}) {
                border(g,x,base,2.718f,1.658f,h,.146f,buff);
                border(g,x,base+.071f,2.742f,1.524f,h-.142f,.094f,light);
            }
            sconce(g,x,2.97f,lod==Lod::Near);
        }
    }
    return g;
}

// One continuous room image behind each set of real door leaves. The two
// upper lights and the fine transom sit just in front of the reveal.
inline void showroom(Geo& g,float s,bool close) {
    float x=2.575f*s;
    constexpr float w=3.214f, glass=-1.934f;
    constexpr Color stone{.764f,.591f,.423f}, timber{.305f,.191f,.131f};
    face(g,2.825f*s,.05f,-2.113f,5.65f,5.087f,stone,Stucco);
    g.box({x,2.589f,-2.024f},{w+.327f,4.962f,.157f},timber,Wood);
    float left=x-w*.5f,right=x+w*.5f,u=s<0?.006f:.506f;
    g.quadUV({left,.231f,glass},{right,.231f,glass},{right,3.142f,glass},{left,3.142f,glass},
             {.983f,.911f,.806f},Facade,u,.994f,u+.488f,.506f);
    face(g,x,3.146f,glass,w,.743f,pane*.81f,Glass);
    g.box({x,4.4575f,-1.893f},{w+.18f,1.081f,.134f},{.204f,.181f,.147f},Wood);
    for (float p:{left,x,right}) g.box({p,2.037f,-1.902f},{.075f,3.746f,.133f},iron,Metal);
    for (float y:{.244f,3.146f,3.902f}) g.box({x,y,-1.891f},{w+.103f,.083f,.149f},iron,Metal);
    for (float t:{-1.f,1.f}) {
        float a=x+t*(w*.5f+.113f);
        g.box({a,2.585f,-1.902f},{.151f,4.943f,.306f},timber,Wood);
        if (!close) continue;
        // Narrow timber beads and the warm metal return of each pull.
        face(g,a-t*.055f,.238f,-1.737f,.018f,4.694f,brass,Metal);
        face(g,x+t*.792f,3.18f,-1.857f,.048f,.687f,iron,Metal);
        face(g,x+t*1.465f,.34f,-1.905f,.024f,2.634f,buff,Glass);
        g.box({x+t*.133f,1.475f,-1.778f},{.047f,.861f,.091f},brass,Metal);
        for (float y:{1.103f,1.847f})
            g.box({x+t*.133f,y,-1.872f},{.043f,.045f,.133f},brass*.76f,Metal);
        face(g,x+t*.143f,1.081f,-1.726f,.013f,.788f,light,Metal);
    }
    if (!close) return;
    face(g,x,3.073f,-1.85f,w,.039f,cedar*1.36f,Wood);
    face(g,x,3.173f,-1.808f,w,.016f,brass,Metal);
    face(g,x,.338f,-1.858f,w,.04f,timber,Wood);
    // The dark pierced inserts on the stone returns are visible obliquely.
    float p=s*4.986f;
    face(g,p,.359f,-2.084f,.522f,2.39f,recess,Wood);
    lattice(g,p,.384f,-2.05f,.47f,2.34f,.26f,.029f,sillBronze,Metal);
    border(g,p,.313f,-2.03f,.603f,2.477f,.071f,buff);
    downlight(g,x,5.084f,-.617f,true);
}

// Keep the shaft ahead of all three horizontal mouldings. Follow the same
// 16 meridians as the turned core, sharing a pair of vertices at each one.
inline void twistedColumn(Geo& g,bool close) {
    constexpr float z=.214f;
    g.box({0,.659f,z},{1.139f,1.808f,1.142f},buff,Stone);
    g.lathe({0,1.544f,z},up,{{.543f,0},{.543f,.18f},{.509f,.24f},{.509f,8.69f},
                             {.582f,9.338f},{.652f,9.416f},{.612f,9.687f}},cream,Stone,16);
    if (!close) return;
    for (int course=-2;course<=26;++course) {
        bool join=false;
        for (int j=-5;j<=5;++j) {
            float y=1.796f+.347f*(course+j*.5f);
            if (y<1.78f || y>10.17f) continue;
            float a=j*pi/8;
            Vec3 n{std::sin(a),0,std::cos(a)};
            Vec3 p{0,y,z};
            auto k=g.vtx(p+n*.517f,n,a,y,buff*.431f,Stone);
            g.vtx(p+n*.528f+up*.109f,unit(n-up*.3f),a,y+.109f,cream,Stone);
            if (join) g.quad4(k-2,k,k+1,k-1);
            join=true;
        }
    }
}

// Two smaller open arches follow the splayed plan on either side of the
// entrance. The balcony, recessed doors and spiral flute sit at different
// depths. Both hands instance the same pair, turned in plan.
inline Geo loggia(Lod lod) {
    Geo g;
    bool close=lod==Lod::Near,far=lod==Lod::Far;
    g.box({0,8.337f,-4.18f},{13.33f,17.04f,4.09f},buff*.833f,Stucco);
    if (far) {
        g.box({0,8.345f,-1.13f},{13.42f,17.253f,2.39f},cream,Stone);
        for (float s:{-1.f,1.f}) {
            float x=s*2.836f;
            face(g,x,.17f,.09f,5.01f,4.958f,pane,Glass);
            face(g,x,8.618f,.09f,4.86f,2.59f,bronze,Wood);
            g.disc({x,11.193f,.113f},2.434f,front,bronze,Wood,12);
        }
        face(g,0,5.582f,.097f,11.336f,1.592f,{.439f,.418f,.388f},Wood);
        face(g,0,7.53f,.105f,11.336f,1.128f,buff,Stone);
        return g;
    }
    g.box({0,15.741f,-1.09f},{13.38f,2.472f,2.254f},cream);
    for (float s:{-1.f,1.f}) {
        float x=s*2.836f;
        g.box({s*6.07f,7.316f,-1.073f},{1.27f,15.1f,2.48f},cream,Stone);
        g.box({s*6.098f,.622f,-1.023f},{1.335f,1.698f,2.517f},buff,Stone);
        g.box({s*6.121f,1.491f,-1.011f},{1.383f,.12f,2.575f},light,Stone);
        g.box({s*5.81f,9.561f,-1.116f},{1.05f,3.489f,2.346f},cream,Stone);
        auto arc=[&](float a,float r,float z) {
            return Vec3{x+std::sin(a)*r,11.18f+std::cos(a)*r*1.093f,z};
        };
        constexpr int n=13;
        for (int j=0;j<n;++j) {
            float a=pi*(float(j)/n-.5f), b=pi*(float(j+1)/n-.5f);
            Vec3 p=arc(a,2.441f,.115f),q=arc(b,2.441f,.115f);
            Vec3 u=arc(a,2.84f,.115f),v=arc(b,2.84f,.115f);
            g.quad(p,q,v,u,j%2?light:buff*.847f,Stone);
            g.quad(p-front*2.28f,q-front*2.28f,q,p,buff*.688f,Stucco);
            g.quad(u,v,{v.x,14.541f,v.z},{u.x,14.541f,u.z},cream);
        }
        // Deep shade behind the open head, narrow blind windows upstairs.
        face(g,x,7.72f,-2.11f,4.65f,5.432f,{.376f,.299f,.233f},Stucco);
        face(g,x,7.76f,-2.082f,2.879f,4.424f,pane,Glass);
        showroom(g,s,close);
        border(g,x,7.915f,-2.023f,3.05f,4.37f,.125f,bronze,Metal);
        face(g,x,7.76f,-2.002f,.073f,4.415f,brass*.7f,Metal);
        border(g,s*6.056f,1.896f,.183f,1.035f,8.81f,.077f,buff);
        // Alternating narrow punched standards and wider diagonal panels.
        for (float t:{-1.f,1.f}) {
            float mid=x+t*1.122f;
            lattice(g,mid,7.709f,.033f,1.975f,.788f,close?.211f:.328f,.039f,cream,Stone);
            border(g,mid,7.631f,.067f,2.073f,.958f,.086f,buff);
        }
        for (float p:{x-2.24f,x,x+2.24f}) {
            face(g,p,7.641f,.082f,.298f,.971f,cream,Stone);
            for (int j=0;j<3;++j) lozenge(g,p,7.858f+j*.268f,.098f,.102f,bronze,Wood);
        }
    }
    g.box({0,5.326f,-1.14f},{11.68f,.483f,2.497f},buff,Stone);
    g.box({0,6.328f,-1.128f},{11.41f,1.521f,2.425f},recess,Wood);
    // A muted grey receiver for the relief. Use plain Sign UVs so the
    // shaded board and letters retain contrast in the night pass.
    g.quadUV({-5.44f,5.628f,.089f},{5.44f,5.628f,.089f},{5.44f,7.013f,.089f},
             {-5.44f,7.013f,.089f},{.449f,.425f,.392f},Sign,0,0,1,1);
    for (float y:{5.611f,7.015f}) face(g,0,y,.114f,10.89f,.033f,sillBronze,Metal);
    g.box({0,7.356f,-1.115f},{11.7f,.549f,2.531f},cream,Stone);
    for (float y:{5.534f,7.134f,15.865f,16.961f})
        g.box({0,y,-.064f},{13.49f,.157f,.551f},light,Stone);
    g.box({0,8.618f,.025f},{11.07f,.127f,.297f},cream,Stone);
    twistedColumn(g,close);
    return g;
}

inline void roof(Geo& g,float z,bool detail) {
    // Low copper-coloured cap behind the parapet and a smaller pale dome
    // on the south lantern. No finials on the main dome in either view.
    if (!detail) {
        g.box({0,24.694f,0},{19.959f,.942f,z*2-2.91f},buff,Stone);
        g.box({0,25.12f,0},{20.21f,.174f,z*2-2.56f},light,Stone);
        g.lathe({0,25.19f,0},up,{{8.87f,0},{8.69f,.38f},{8.01f,.872f},{6.82f,1.684f},
                                {5.41f,2.368f},{3.58f,3.197f},{1.865f,3.576f},{0,3.74f}},
                {.752f,.49f,.378f},Stucco,36);
        g.box({15.61f,13.149f,8.41f},{9.91f,14.11f,12.867f},buff,Stucco);
        g.box({15.61f,20.248f,8.41f},{10.06f,.408f,13.045f},cream,Stone);
        for (float s:{-1.f,1.f}) {
            g.box({s*11.108f,13.504f,.43f},{3.703f,13.719f,24.063f},cream,Stucco);
            g.box({s*11.109f,20.413f,.431f},{4.049f,.283f,24.389f},light,Stone);
            g.box({s*11.649f,15.812f,-11.634f},{1.545f,3.416f,.13f},buff,Stone);
            g.box({s*11.649f,15.812f,-11.72f},{1.244f,3.07f,.095f},pane,Glass);
        }
        g.box({16.045f,25.128f,8.529f},{5.568f,9.424f,5.51f},cream,Stone);
        for (float y:{20.61f,28.59f,29.79f})
            g.box({16.045f,y,8.529f},{5.829f,.248f,5.798f},light,Stone);
        g.lathe({16.045f,29.89f,8.529f},up,{{2.298f,0},{2.12f,.678f},{1.556f,1.299f},
                                             {.955f,1.683f},{0,1.901f}},cream,Stucco,16);
        return;
    }
    for (int side=0;side<4;++side) {
        auto mk=g.mark();
        float f=side%2?2.79f:2.76f;
        border(g,0,20.994f,f+.018f,5.116f,7.317f,.129f,buff);
        for (int j=0;j<15;++j) for (int i=-4;i<=4;++i) {
            float x=i*.501f+.124f*(j%2?1:-1),y=21.43f+j*.451f;
            lozenge(g,x,y,f+.026f,.189f,buff,Stone);
            lozenge(g,x,y,f+.044f,.113f,light,Stone);
        }
        for (int j=-5;j<=5;++j)
            g.box({j*.49f,29.522f,f},{.193f,.357f,.231f},light,Stone);
        g.transform(mk,{16.045f,0,8.529f},side*pi*.5f);
    }
}

// The inner ceiling is higher than the two dark transverse headers. In the
// survey the fine cross battens pass above uninterrupted pairs of bearers.
// Keep the bronze lips flush with the underside of the structural timber.
inline void soffit(Geo& g,float z) {
    const float header=z-2.46f, span=header-.227f;
    auto strip=[&](float x,float y,float v,float w,float length,Color c,Material m) {
        Vec3 a{x-w*.5f,y,v-length*.5f},b{x+w*.5f,y,v-length*.5f};
        g.quad(a,b,b+front*length,a+front*length,c,m);
    };
    for (float s:{-1.f,1.f}) {
        float v=s*header;
        g.box({driveX,5.687f,v},{13.24f,.59f,.454f},smokedCedar,Wood);
        strip(driveX,5.388f,v,13.24f,.389f,sillBronze,Metal);
        for (float x:{-4.99f,-3.72f,-.81f,.81f,3.72f,4.99f}) {
            downlight(g,x,5.388f,v,false);
            downlight(g,x,5.65f,s*(z-1.32f),false);
        }
        for (float x:{1.806f,2.482f}) {
            // Deep cheeks, paired satin bronze returns and a narrow inset.
            g.box({s*x,5.601f,0},{.314f,.47f,2*span},smokedCedar*1.16f,Wood);
            // The ends exposed beneath each outer gallery remain timber.
            float length=z+.208f-(header+.227f);
            for (float end:{-1.f,1.f})
                g.box({s*x,5.601f,end*(z+.208f-length*.5f)},{.314f,.47f,length},smokedCedar,Wood);
            strip(s*x,5.363f,0,.298f,2*span,sillBronze,Metal);
            for (float side:{-1.f,1.f})
                strip(s*x+side*.135f,5.36f,0,.014f,2*span,buff*.77f,Metal);
        }
    }
    for (int i=-7;i<=7;++i) {
        float v=i*span/8;
        g.box({driveX,5.892f,v},{13.28f,.143f,.048f},smokedCedar,Wood);
        strip(driveX,5.816f,v,13.28f,.036f,sillBronze,Metal);
    }
    for (float s:{-1.f,1.f}) for (float x:{.757f,4.04f,5.55f}) {
        // Slim edge fixtures. The underside is divided into small inset
        // panels, with bronze stringers and both dark and illuminated studs.
        g.box({s*x,5.872f,0},{.311f,.184f,2*span},smokedCedar,Wood);
        for (float side:{-1.f,1.f})
            strip(s*x+side*.142f,5.773f,0,.02f,2*span,buff*.67f,Metal);
        for (int i=-8;i<8;++i) {
            float v=(i+.5f)*span/8;
            strip(s*x,5.775f,v,.23f,span/8-.054f,sillBronze*(i%2?.84f:.95f),Metal);
            if ((i+8)%4==0) downlight(g,s*x,5.775f,v,x==4.04f || (x<1 && i==0));
        }
    }
}

// Shadowed passage. The gaps in the colonnade at the quay end align with
// the transverse pedestrian way. Paving stops at the edges of the drive.
inline void passage(Geo& g,float z,bool detail) {
    constexpr float shaft=6.735f;
    if (!detail) {
        g.box({0,15.367f,0},{20.39f,18.527f,2*z-6.75f},cream,Stone);
        g.box({0,6.175f,0},{18.761f,.43f,2*z-.466f},smokedCedar,Wood);
        auto verge=g.mark();
        for (float s:{-1.f,1.f}) {
            g.box({s*8.963f,3.002f,0},{1.536f,6.49f,2*z-.598f},buff*.701f,Stone);
            g.box({s*7.55f,.002f,-centreZ},{2.802f,.332f,2*z+setback+2.29f},limestone*.884f,Pavers);
            g.box({s*6.082f,.065f,-centreZ},{.222f,.224f,2*z+setback+2.294f},light,Stone);
            for (float end:{-1.f,1.f}) {
                // Door jambs, coursed ashlar piers and deep plinths.
                g.box({s*7.793f,3.268f,end*(z-.246f)},{2.657f,7.024f,1.293f},cream,Stone);
                for (float d:{z-.246f,z-3.96f,0.f}) {
                    if (d==0 && end<0) continue;
                    float v=end*d;
                    bool jamb=d>z-1;
                    // The internal shafts step back from their heavy plinths.
                    // Keep the rear arris against the wall, clear of the two
                    // signal borders seen edge-on beside these columns.
                    float inset=jamb ? 0 : shaft-6.497f;
                    g.box({s*(7.461f+.5f*inset),2.884f,v},{1.928f-inset,6.32f,1.248f},
                          jamb?cream:buff,Stone);
                    g.box({s*7.426f,.568f,v},{2.041f,1.606f,1.413f},limestone,Stone);
                    g.box({s*7.43f,1.382f,v},{2.047f,.19f,1.422f},light,Stone);
                    if (jamb) g.box({s*7.438f,1.524f,v},{1.968f,.13f,1.321f},buff,Stone);
                    else {
                        // Splayed shoulder with two short returns into the wall.
                        auto shoulder=[&](float k) {
                            return Vec3{s*6.422f,1.477f,v+k*.69f};
                        };
                        auto arris=[&](float k) {
                            return Vec3{s*shaft,1.685f,v+k*.624f};
                        };
                        g.quad(shoulder(-s),shoulder(s),arris(s),arris(-s),cream,Stone);
                        for (float k:{-s,s}) {
                            Vec3 a=shoulder(k),b=arris(k),c{s*8.42f,b.y,b.z},q{s*8.42f,a.y,a.z};
                            if (k==s) g.quad(a,q,c,b,buff,Stone);
                            else g.quad(b,c,q,a,buff,Stone);
                        }
                    }
                }
            }
        }
        g.transform(verge,{driveX,0,0});
        return;
    }
    auto shops=g.mark();
    for (float s:{-1.f,1.f}) {
        // Glass behind the openings in the side walls, with bronze frames.
        for (float v:{-z+2.12f,-z*.359f,z*.359f,z-2.12f}) {
            float w=std::abs(v)>z*.6f?2.632f:7.706f;
            g.box({s*8.146f,2.44f,v},{.165f,4.565f,w},pane*.757f,Glass);
            for (int k=-2;k<=2;++k)
                g.box({s*8.045f,2.45f,v+k*w*.237f},{.116f,4.553f,.083f},bronze,Metal);
            for (float h:{.456f,3.674f,4.735f})
                g.box({s*8.038f,h,v},{.116f,.142f,w},bronze,Metal);
            for (float k:{-1.f,1.f})
                g.box({s*7.948f,1.431f,v+k*.125f},{.116f,.785f,.046f},brass,Metal);
        }
        for (float v:{-z,-z+3.96f,0.f,z-3.96f,z}) {
            bool end=std::abs(v)>z-1;
            float d=end?v-std::copysign(.246f,v):v;
            // The narrow skirting turns both corners. Shade its foot into
            // the joint instead of laying another surface on the paving.
            auto foot=g.mark();
            g.box({s*7.426f,.224f,d},{2.066f,.134f,1.439f},limestone,Stone);
            for (size_t i=foot.v;i<g.m.v.size();++i) {
                auto& point=g.m.v[i];
                point.c=point.c*(point.p.y<.2f?.29f:.87f);
            }
            if (!end) {
                g.box({s*7.431f,5.736f,d},{2.105f,.52f,1.349f},buff*.84f,Stone);
                g.box({s*7.421f,5.49f,d},{2.143f,.104f,1.382f},light*.85f,Stone);
                g.box({s*7.43f,5.415f,d},{2.029f,.054f,1.285f},buff*.456f,Stone);
            }
            for (int j=0;j<9;++j) {
                float h=1.87f+j*.445f;
                auto mark=g.mark();
                face(g,0,h,0,1.21f,.014f,buff*.67f,Stone);
                g.transform(mark,{s*(end?6.457f:shaft-.005f),0,d},s*pi*.5f);
                if (end) face(g,s*7.789f,h,std::copysign(z+.41f,d),2.618f,.017f,buff*.807f,Stone);
            }
        }
    }
    g.transform(shops,{driveX,0,0});
    soffit(g,z);
}

inline void shadePassage(Geo& g,float z) {
    // Grade the ceiling and pier returns into the darker central span.
    // Keep the aperture mouldings in daylight and the lamp glass unshaded.
    for (auto& v:g.m.v) {
        if (v.mat==Lamp || v.p.y>6.79f) continue;
        float depth=std::clamp((z-std::abs(v.p.z))*.21f,0.f,1.f);
        float overhead=std::clamp((v.p.y-3.82f)*.42f,0.f,1.f);
        if (v.mat==Metal || v.mat==Paint) continue;
        float wall=(v.mat==Stone || v.mat==Glass) ? .48f : .22f;
        v.c=v.c*((1-wall*depth)*(1-.24f*overhead));
    }
}

// Two bays of the continuous wrought iron rail. Local +z faces the drive.
// The broad standards have a bright arris. Slim triangular pickets follow
// the same bend and carry five staggered courses of cast brass buttons.
inline Geo railing() {
    Geo g;
    constexpr Color black{.055f,.069f,.061f}, edge{.251f,.267f,.242f};
    constexpr GeoPt bow[]={{.056f,.176f},{.151f,.346f},{.165f,.46f},
                           {.011f,.842f},{0,1.235f}};
    // Keep the two extra bends on the broad standards that form the silhouette.
    constexpr GeoPt standard[]={bow[0],{.128f,.288f},bow[1],bow[2],{.051f,.72f},bow[3],{0,1.247f}};
    g.sweep({{-2,0,0},{2,0,0}},{{-.044f,1.176f},{.044f,1.176f},{.044f,1.22f},
            {.028f,1.236f},{-.044f,1.236f}},black,Metal,false,true,true);
    for (auto& v:g.m.v) if (v.n.z>.6f && v.n.y>.6f) v.c=edge;
    g.box({0,.21f,.073f},{4,.062f,.076f},black,Metal);
    for (float mid:{-1.f,1.f}) for (int i=-5;i<=5;++i) {
        const bool post=std::abs(i)==5;
        float x=mid+i*.178f, r=post?.073f:.017f;
        auto path=post ? standard : bow;
        size_t count=post ? std::size(standard) : std::size(bow);
        for (size_t j=1;j<count;++j) {
            Vec3 a{x,path[j-1].y,path[j-1].x},b{x,path[j].y,path[j].x};
            Vec3 t{r,0,0},d{0,0,r};
            g.quad(a+t-d,a-t-d,b-t-d,b+t-d,black,Metal);
            if (post) {
                g.quad(a-t+d,a+t+d,b+t+d,b-t+d,black,Metal);
                g.quad(a+t+d,a+t-d,b+t-d,b+t+d,patina,Metal);
                g.quad(a-t-d,a-t+d,b-t+d,b-t-d,patina,Metal);
            } else {
                g.quad(a-t-d,a+d,b+d,b-t-d,black,Metal);
                g.quad(a+d,a+t-d,b+t-d,b+d,patina,Metal);
            }
        }
        if (post) {
            g.box({x,.181f,.063f},{.177f,.04f,.191f},black,Metal);
            Vec3 cap{x,standard[count-1].y,0},t{r,0,0},d{0,0,r};
            g.quad(cap-t+d,cap+t+d,cap+t-d,cap-t-d,patina,Metal);
            g.lathe(cap,up,{{.039f,0},{.093f,.098f},{.077f,.173f},
                     {0,.212f}},patina,Metal,7,false,55);
            continue;
        }
        for (int j=0;j<5;++j) {
            if ((i+j)%2) continue;
            float y=.413f+j*.134f;
            size_t k=1;
            while (bow[k].y<y) ++k;
            auto a=bow[k-1],b=bow[k];
            float z=a.x+(b.x-a.x)*(y-a.y)/(b.y-a.y);
            Vec3 c{x,y,z+.008f},tip=c+front*.041f;
            Vec3 h{.033f,0,0},v{0,.034f,0};
            g.tri(c+h,c+v,tip,{1,.874f,.496f},Metal);
            g.tri(c+v,c-h,tip,{1,.792f,.354f},Metal);
            g.tri(c-h,c-v,tip,brass,Metal);
            g.tri(c-v,c+h,tip,brass*.75f,Metal);
        }
    }
    return g;
}

// Permanent massing and covered verge. Finish the outside of the south
// shop on the two actual quay corners so the neighbouring gallery meets it.
inline Geo shell(const Plan& plan,float z) {
    Geo g;
    passage(g,z,false);
    shadePassage(g,z);
    roof(g,z,false);
    g.transform({},{0,0,centreZ});
    for (float s:{-1.f,1.f}) {
        Vec3 p=plan.local(s>0?plan.quayB:plan.quayC);
        Vec3 q=plan.local(plan.quayA);
        Ring wall{{s*8.754f,0,p.z},p,s>0?q:Vec3{p.x,0,1.85f},
                  {s*11.49f,0,15.385f},{s*8.754f,0,15.385f}};
        g.extrude(wall,-.25f,7.97f,buff,Stone);
        // Set-back shoulders behind the principal square.
        g.box({s*9.641f,12.51f,centreZ+.105f},{1.113f,11.991f,2*z-.06f},cream,Stone);
        g.box({s*9.843f,3.129f,centreZ-z+.412f},{2.461f,6.723f,2.904f},cream,Stone);
    }
    return g;
}

} // namespace pearl::districts::marsa

#include "MarsaArcades.hpp"

namespace pearl::districts::marsa {
template<class Library,class Site,class Store>
void build(Library& lib,const Site& site,const Plan& plan,Store store) {
    Scene& scene=lib.scene;
    float z=plan.half-2.25f+centreZ;
    Geo mass=shell(plan,z);
    mass.transform({},plan.centre,plan.yaw);
    scene.objects.push_back({mass.finish(scene),{},0,{1,1,1},{1,1,1},0,16000});
    // Both existing tenancies now face the south promenade. Continue the
    // same arcade around the north side, just short of the adjoining wall.
    auto windows=quayWindows().finish(scene);
    auto promenade=[&](Vec3 a,Vec3 b) {
        Vec3 walk=b-a;
        float angle=std::atan2(walk.z,walk.x);
        for (int j=0;j<2;++j)
            lib.bay(Bay::Arcade,1,a+walk*(.25f+.5f*j),angle,length(walk)*.5f,4.67f,site,site.seed+j);
        scene.objects.push_back({windows,(a+b)*.5f,angle,{length(walk)/16,1,1},{1,1,1},0,319});
    };
    promenade(plan.quayA,plan.quayB);
    promenade(plan.quayC,plan.at(plan.local(plan.quayC).x,-.96f));

    auto variants=[&](auto generate) {return store(scene,{generate(Lod::Near),generate(Lod::Middle),
                                                         generate(Lod::Far)});};
    auto place=[&](auto ids,Vec3 p,float yaw,Vec3 scale=Vec3{1,1,1}) {
        constexpr float cut[]{0,112,319,16000};
        for (int j=0;j<3;++j)
            scene.objects.push_back({ids[j],p,yaw,scale,{1,1,1},cut[j],cut[j+1]});
    };
    auto arches=variants(archivolt),balconies=variants(gallery),wings=variants(loggia);
    auto door=quayDoor().finish(scene);
    // Set the right-hand loggia back against its surveyed fascia. Both
    // hands still use the same masonry, balustrade, glass and door fittings.
    constexpr float wingX=16.21f,wingYaw=.69f,shopZ=18.9f;
    for (float s:{-1.f,1.f}) {
        Vec3 p=plan.at(0,centreZ+s*z);
        float angle=plan.yaw+(s<0?pi:0);
        place(arches,p,angle);
        place(balconies,p,angle);
        place(wings,plan.at(s*wingX,s>0?shopZ:20.39f),plan.yaw+s*wingYaw);
        Vec3 corner=plan.local(s>0?plan.quayB:plan.quayC);
        Vec3 foot=plan.at((corner.x+s*8.754f)*.5f,corner.z);
        scene.objects.push_back({door,foot,plan.yaw+pi,{1,1,1},{1,1,1},0,319});
    }
    // The pier pair is unique to the approach. Batch the tenant with it,
    // using the exact transform of the right wing, never the shared mesh.
    auto approach=[&](Lod lod) {
        Geo g=piers(lod);
        auto mark=g.mark();
        shopfront::tenant(g,lod);
        g.transform(mark,{wingX,0,shopZ-(z-centreZ)},wingYaw);
        return g;
    };
    place(variants(approach),plan.at(0,z-centreZ),plan.yaw);
    place(variants(restaurant),plan.at(0,centreZ+z),plan.yaw);
    scene.objects.push_back({glazing().finish(scene),plan.at(0,centreZ-z),plan.yaw+pi,{1,1,1},{1,1,1},0,16000});
    Geo ceiling,lantern;
    passage(ceiling,z,true);
    shadePassage(ceiling,z);
    roof(lantern,z,true);
    scene.objects.push_back({ceiling.finish(scene),plan.at(0,centreZ),plan.yaw,{1,1,1},{1,1,1},0,144});
    scene.objects.push_back({lantern.finish(scene),plan.at(0,centreZ),plan.yaw,{1,1,1},{1,1,1},0,180});
    auto panel=railing().finish(scene);
    auto run=[&](float from,float to,int pairs) {
        float pitch=(to-from)/pairs;
        for (float side:{-1.f,1.f}) for (int i=0;i<pairs;++i) {
            auto p=marsa_span::point(from+(i+.5f)*pitch,driveX+side*6.21f);
            scene.objects.push_back({panel,p,plan.yaw+side*pi*.5f,{pitch/4,1,1},{1,1,1},0,87});
        }
        // One plain face per run, on the rail line, for the car.
        for (float side:{-1.f,1.f})
            solid::walls(scene,{marsa_span::point(from,driveX+side*6.21f),
                                marsa_span::point(to,driveX+side*6.21f)},1.24f,false);
    };
    // Leave the opposing pedestrian repeaters and the crosswalk unobstructed.
    run(-34.86f,-19.61f,4);
    run(-13.21f,-6.65f,2);
    // Behind the rails the shop glass and the five plinths on each side. The
    // mapped outline runs up to 7 m further back on the north side.
    for (float s:{-1.f,1.f}) {
        constexpr float shopfront=8.05f, plinth=6.41f, deep=.71f;
        Ring wall;
        for (float v:{.246f-z,3.96f-z,0.f,z-3.96f,z-.246f})
            for (Vec3 p:{Vec3{shopfront,0,v-deep},{plinth,0,v-deep},{plinth,0,v+deep},{shopfront,0,v+deep}})
                wall.push_back(plan.at(driveX+s*p.x,centreZ+p.z));
        solid::walls(scene,wall,1.37f,false);
    }
    furniture::place(scene,plan.yaw);
    arcades::install(scene,plan,variants,place);
}
} // namespace pearl::districts::marsa
