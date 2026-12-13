#pragma once
// The two ends of the Via Marsa Arabia passage. Private to Districts.cpp.
// Local +x is right on the drive out, +z looks back towards Street 110.
#include "DistrictsRoofs.hpp"

namespace pearl::districts::marsa {
constexpr Vec3 bridge{-929.09f,0,-29.49f};
constexpr int64_t building=489870262, south=489870261, north=489870263;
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

struct Plan {
    const Way* gate=nullptr;
    const Vec3 along=unit({.949f,0,.315f}), across=cross(along,up);
    const float yaw=std::atan2(across.z,across.x);
    Vec3 centre{}, quayA{}, quayB{}, quayC{};
    float half=0;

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
    }
    Vec3 at(float x,float z) const {return centre+across*x-along*z;}
    Vec3 local(Vec3 p) const {return {dot(p-centre,across),p.y,dot(centre-p,along)};}

    // The old south return carried a projecting arcade *inside* the road.
    // Tuck the party walls and their roof under the two splayed loggias.
    // Retain the original edge numbering, so the next shops keep their seeds.
    void join(int64_t id,Ring& r) const {
        if (!gate || (id!=south && id!=north)) return;
        for (Vec3& p:r) {
            auto [x,y,z]=local(p);
            if (id==south && std::abs(x-6.51f)<.5f && z> -1 && z<18)
                p=at(11.48f,std::min(z,14.6f));
            if (id==south && std::abs(x-16.54f)<.6f && std::abs(z-21.28f)<1.6f) p=at(20.43f,24.32f);
            if (id==north && std::abs(x+13.78f)<.6f && std::abs(z-19.34f)<1.6f) p=at(-20.43f,24.32f);
        }
    }
    bool behind(int64_t id,Vec3 a,Vec3 b) const {
        if (!gate || (id!=south && id!=north)) return false;
        auto inside=[&](Vec3 p) {
            Vec3 q=local(p);
            return std::abs(q.x)<21 && q.z> -2 && q.z<25;
        };
        return inside(a) && inside(b);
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

// Plain raised shop lettering from P_0838. A gilt plaque and a little
// marquetry sit above it. No texture or copy of the tenant's logo.
inline void shopSign(Geo& g) {
    const Color inlay{.823f,.738f,.553f};
    auto stroke=[&](float x,float y,float w,float h) {
        g.box({x,11.75f+y,-2.747f},{w,h,.077f},inlay,Lamp);
    };
    for (float x:{-.937f,-.46f}) {
        stroke(x-.155f,0,.064f,.458f);
        stroke(x,.217f,.305f,.062f);
        stroke(x+.155f,.141f,.061f,.134f);
    }
    stroke(-.937f,-.214f,.33f,.062f);
    stroke(-.78f,-.112f,.062f,.247f);
    stroke(-.842f,.002f,.182f,.062f);
    stroke(-.458f,.014f,.351f,.062f);
    g.beam({-.483f,11.75f,-2.747f},{-.296f,11.511f,-2.747f},.077f,.065f,inlay,Lamp);
    stroke(-.066f,0,.065f,.493f);
    for (float x:{.184f,.61f}) {
        stroke(x,0,.065f,.492f);
        stroke(x+.134f,-.213f,.295f,.068f);
    }
    for (float s:{-1.f,1.f}) {
        face(g,s*.576f,11.264f,-2.748f,.849f,.047f,brass,Metal);
        lozenge(g,s*.066f,11.29f,-2.737f,.054f,brass,Metal);
    }
    g.box({0,14.646f,-3.209f},{1.865f,.928f,.17f},brass,Metal);
    border(g,0,14.214f,-3.098f,1.801f,.858f,.043f,light,Metal);
    for (int j=-2;j<=2;++j)
        lozenge(g,j*.309f,14.643f,-3.091f,j==0?.224f:.137f,bronze,Metal);
}

inline Geo restaurant(Lod lod) {
    Geo g;
    bool far=lod==Lod::Far;
    constexpr Color oak{.518f,.349f,.245f};
    face(g,0,6.09f,-3.32f,18.6f,16.73f,{.167f,.136f,.111f},Wood);
    face(g,0,12.04f,-3.29f,13.05f,5.23f,{.262f,.247f,.201f},Wood);
    if (far) {
        for (int i=-1;i<=1;++i)
            g.disc({i*3.81f,8.23f,-2.81f},1.14f,front,{.815f,.764f,.56f},Lamp,10);
        face(g,0,12.85f,-2.83f,12.94f,1.04f,oak,Wood);
        return g;
    }
    shopSign(g);
    for (int j=-1;j<=1;++j) {
        float x=j*3.81f;
        // Round patterned lights set well behind the lower cedar rail.
        constexpr Color alabaster{.875f,.818f,.624f};
        g.disc({x,8.23f,-2.84f},1.226f,front,oak,Metal,24);
        g.disc({x,8.23f,-2.81f},1.145f,front,alabaster,Lamp,24);
        if (lod==Lod::Near) {
            for (int k=-4;k<=4;++k) for (int i=-4;i<=4;++i) {
                float dx=.247f*(i+.5f*(k&1)),dy=.231f*k;
                if (dx*dx+dy*dy>1.05f) continue;
                lozenge(g,x+dx,8.23f+dy,-2.776f,.137f,buff*.82f,Wood);
                lozenge(g,x+dx,8.23f+dy,-2.76f,.099f,alabaster,Lamp);
            }
        }
        // Small gilt eight-point rosettes in place of brand decals.
        if (j) for (int k=0;k<8;++k) {
            float a=k*pi*.25f;
            auto tip=[&](float b,float r) {return Vec3{x+std::cos(b)*r,11.72f+std::sin(b)*r,-2.77f};};
            g.tri(tip(a,.553f),tip(a+.335f,.202f),tip(a-.335f,.202f),brass,Metal);
        }
        if (j) g.disc({x,11.72f,-2.76f},.204f,front,brass,Metal,8);
        for (float s:{-1.f,1.f}) {
            float p=x+1.667f*s;
            g.box({p,13.34f,-2.89f},{.154f,4.32f,.305f},oak,Wood);
            g.box({p,15.28f,-2.84f},{.26f,.231f,.354f},buff*.73f,Wood);
            g.box({p,11.98f,-2.86f},{.304f,1.406f,.379f},oak,Wood);
        }
    }
    g.box({0,11.61f,-3.052f},{13.62f,2.16f,.503f},{.228f,.197f,.161f},Wood);
    // A deep lintel shades the three fanlights.
    g.box({0,10.48f,-2.17f},{13.14f,.196f,2.34f},recess,Wood);
    fret(g,0,12.91f,-2.806f,12.91f,1.03f,oak*1.3f,lod);
    g.box({0,12.745f,-2.884f},{13.1f,.296f,.417f},cedar,Wood);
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

inline Geo gallery(Lod lod) {
    Geo g;
    // The two closely spaced pairs of outriggers continue underneath.
    g.box({0,6.207f,-.935f},{14.56f,1.114f,2.33f},cedar,Wood);
    g.box({0,6.842f,-.375f},{14.4f,.333f,1.71f},cedar*1.1f,Wood);
    fret(g,0,7.05f,.262f,12.05f,.956f,{.644f,.438f,.323f},lod);
    if (lod==Lod::Far) return g;
    for (float x:{-5.03f,-3.72f,-.81f,.81f,3.72f,5.03f}) {
        g.disc({x,5.641f,-.142f},.101f,-up,bronze,Metal,10);
        g.disc({x,5.634f,-.142f},.074f,-up,std::abs(x)==3.72f?light:buff*.49f,Lamp,10);
    }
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
        face(g,0,5.582f,.097f,11.336f,1.592f,cedar,Wood);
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
        g.box({x,2.573f,-2.03f},{5.394f,4.998f,.246f},bronze,Metal);
        for (int j=-2;j<=2;++j) {
            float p=x+j*.989f;
            face(g,p,.265f,-1.881f,.917f,3.397f,pane,Glass);
            face(g,p,3.747f,-1.88f,.917f,.839f,seaGlass*.72f,Glass);
            g.box({p+.49f,2.453f,-1.84f},{.058f,4.41f,.138f},bronze,Metal);
            if (std::abs(j)<=1) g.box({p+.36f,1.474f,-1.759f},{.036f,.715f,.081f},brass,Metal);
        }
        border(g,x,7.915f,-2.023f,3.05f,4.37f,.125f,bronze,Metal);
        face(g,x,7.76f,-2.002f,.073f,4.415f,brass*.7f,Metal);
        border(g,s*6.056f,1.896f,.183f,1.035f,8.81f,.077f,buff);
        // Small brass medallion in the fascia, without new lettering.
        for (float t:{-1.f,1.f}) face(g,x+t*1.382f,6.365f,.125f,1.583f,.043f,brass,Metal);
        lozenge(g,x,6.386f,.138f,.417f,brass,Metal);
        lozenge(g,x,6.386f,.145f,.319f,bronze,Metal);
        lozenge(g,x,6.386f,.151f,.173f,brass,Metal);
    }
    g.box({0,5.326f,-1.14f},{11.68f,.483f,2.497f},buff,Stone);
    g.box({0,6.328f,-1.128f},{11.41f,1.521f,2.425f},{.339f,.288f,.245f},Wood);
    g.box({0,7.356f,-1.115f},{11.7f,.549f,2.531f},cream,Stone);
    for (float y:{5.534f,7.134f,15.865f,16.961f})
        g.box({0,y,-.064f},{13.49f,.157f,.551f},light,Stone);
    fret(g,0,7.606f,.042f,11.21f,1.013f,buff,lod);
    g.box({0,.659f,-.263f},{1.139f,1.808f,1.142f},buff,Stone);
    g.lathe({0,1.544f,-.264f},up,{{.521f,0},{.522f,.18f},{.457f,.24f},{.456f,8.69f},
                                  {.582f,9.338f},{.652f,9.416f},{.612f,9.687f}},cream,Stone,16);
    if (close) {
        // Shallow helical grooves, seen especially clearly in Q_5020.
        auto flute=[](int i,int j) {
            float a=2*pi*(i/9.f+j/48.f);
            return Vec3{.463f*std::sin(a),1.796f+j*.087f,.463f*std::cos(a)-.264f};
        };
        for (int i=0;i<9;++i) for (int j=0;j<96;++j) {
            Vec3 a=flute(i,j),b=flute(i,j+1);
            if (a.z<-.56f && b.z<-.56f) continue;
            g.quad(a,b,b+up*.088f,a+up*.088f,buff*.694f,Stone);
        }
    }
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

// Shadowed passage. The gaps in the colonnade at the quay end align with
// the transverse pedestrian way. Paving stops at the edges of the drive.
inline void passage(Geo& g,float z,bool detail) {
    if (!detail) {
        g.box({0,15.367f,0},{20.39f,18.527f,2*z-6.75f},cream,Stone);
        g.box({0,6.175f,0},{18.761f,.43f,2*z-.466f},recess,Wood);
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
                    g.box({s*7.461f,2.884f,v},{1.928f,6.32f,1.248f},d>z-1?cream:buff,Stone);
                    g.box({s*7.426f,.568f,v},{2.041f,1.606f,1.413f},limestone,Stone);
                    g.box({s*7.43f,1.382f,v},{2.047f,.19f,1.422f},light,Stone);
                    g.box({s*7.438f,1.524f,v},{1.968f,.13f,1.321f},buff,Stone);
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
            if (!end) {
                g.box({s*7.431f,5.736f,d},{2.105f,.52f,1.349f},buff*.84f,Stone);
                g.box({s*7.421f,5.49f,d},{2.143f,.104f,1.382f},light*.85f,Stone);
            }
            for (int j=0;j<9;++j) {
                float h=1.87f+j*.445f;
                auto mark=g.mark();
                face(g,0,h,0,1.21f,.014f,buff*.67f,Stone);
                g.transform(mark,{s*(end?6.457f:6.492f),0,d},s*pi*.5f);
                if (end) face(g,s*7.789f,h,std::copysign(z+.41f,d),2.618f,.017f,buff*.807f,Stone);
            }
        }
    }
    g.transform(shops,{driveX,0,0});
    for (float s:{-1.f,1.f}) {
        for (float x:{1.806f,2.482f})
            g.box({s*x,5.598f,0},{.314f,.476f,2*z+.98f},cedar*.857f,Wood);
    }
    for (int k=-2;k<=2;++k) {
        float v=(z-1.62f)*k*.5f;
        g.box({driveX,5.685f,v},{13.239f,.592f,.421f},cedar*.794f,Wood);
        for (int j=-3;j<=3;++j) {
            float x=j*1.59f;
            g.disc({x,5.384f,v},.097f,-up,bronze,Metal,10);
            g.disc({x,5.379f,v},.074f,-up,(j+k)%3?Color{.47f,.391f,.284f}:Color{.873f,.781f,.609f},Lamp,10);
        }
    }
    for (int j=-5;j<=5;++j) {
        if (std::abs(j)==2) continue;
        g.box({j*1.108f,5.871f,0},{.177f,.205f,2*z-.83f},cedar*.888f,Wood);
    }
    for (int j=-11;j<=11;++j)
        g.box({driveX,5.909f,j*(z-.74f)/11.f},{13.283f,.12f,.049f},cedar,Wood);
}

inline void shadePassage(Geo& g,float z) {
    // Grade the ceiling and pier returns into the darker central span.
    // Keep the aperture mouldings in daylight and the lamp glass unshaded.
    for (auto& v:g.m.v) {
        if (v.mat==Lamp || v.p.y>6.79f) continue;
        float depth=std::clamp(1-std::abs(v.p.z)/z,0.f,1.f);
        float overhead=std::clamp((v.p.y-3.82f)*.42f,0.f,1.f);
        v.c=v.c*((1-.19f*depth)*(1-.11f*overhead));
    }
}

// One repeating forged panel. +z faces the road. Only the lower part bows
// out, so the kerb remains the innermost line for almost the whole span.
inline Geo railing() {
    Geo g;
    constexpr float w=2.77f;
    g.box({0,1.138f,0},{w,.079f,.083f},patina,Metal);
    g.box({0,.262f,.117f},{w,.072f,.069f},patina,Metal);
    for (int i=0;i<=14;++i) {
        float x=(i/14.f-.5f)*(w-.211f);
        bool post=i==0 || i==14;
        float r=post?.058f:.015f;
        constexpr GeoPt path[]={{.082f,.168f},{.152f,.352f},{.154f,.481f},
                                {.045f,.737f},{.013f,.862f},{0,1.171f}};
        for (size_t j=1;j<std::size(path);++j) {
            Vec3 a{x,path[j-1].y,path[j-1].x},b{x,path[j].y,path[j].x};
            Vec3 t{r,0,0},d=unit(cross(t,b-a))*r;
            g.quad(a-t+d,a+t+d,b+t+d,b-t+d,patina,Metal);
            g.quad(a+t-d,a-t-d,b-t-d,b+t-d,patina,Metal);
            for (float s:{-1.f,1.f}) {
                Vec3 p=a+t*s,q=b+t*s;
                g.quad(p+d*s,p-d*s,q-d*s,q+d*s,patina,Metal);
            }
        }
        if (post) {
            g.sphere({x,1.265f,0},{.095f,.115f,.095f},patina,Metal,8,5);
            g.box({x,1.163f,0},{.153f,.089f,.141f},patina,Metal);
        } else for (auto p:{path[2],path[4]})
            lozenge(g,x,p.y,p.x+.025f,.043f,brass,Metal);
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
    auto place=[&](auto ids,Vec3 p,float yaw) {
        constexpr float cut[]{0,112,319,16000};
        for (int j=0;j<3;++j)
            scene.objects.push_back({ids[j],p,yaw,{1,1,1},{1,1,1},cut[j],cut[j+1]});
    };
    auto arches=variants(archivolt),balconies=variants(gallery),wings=variants(loggia);
    auto door=quayDoor().finish(scene);
    for (float s:{-1.f,1.f}) {
        Vec3 p=plan.at(0,centreZ+s*z);
        float angle=plan.yaw+(s<0?pi:0);
        place(arches,p,angle);
        place(balconies,p,angle);
        place(wings,plan.at(s*16.21f,20.39f),plan.yaw+s*.69f);
        Vec3 corner=plan.local(s>0?plan.quayB:plan.quayC);
        Vec3 foot=plan.at((corner.x+s*8.754f)*.5f,corner.z);
        scene.objects.push_back({door,foot,plan.yaw+pi,{1,1,1},{1,1,1},0,319});
    }
    place(variants(piers),plan.at(0,z-centreZ),plan.yaw);
    place(variants(restaurant),plan.at(0,centreZ+z),plan.yaw);
    scene.objects.push_back({glazing().finish(scene),plan.at(0,centreZ-z),plan.yaw+pi,{1,1,1},{1,1,1},0,16000});
    Geo ceiling,lantern;
    passage(ceiling,z,true);
    shadePassage(ceiling,z);
    roof(lantern,z,true);
    scene.objects.push_back({ceiling.finish(scene),plan.at(0,centreZ),plan.yaw,{1,1,1},{1,1,1},0,144});
    scene.objects.push_back({lantern.finish(scene),plan.at(0,centreZ),plan.yaw,{1,1,1},{1,1,1},0,180});
    auto panel=railing().finish(scene);
    for (float s:{-1.f,1.f}) {
        float pitch=(2*z+setback+2.12f-6.04f)/8;
        for (int i=0;i<8;++i) {
            float v=centreZ-z-1.06f+(i+.5f)*pitch+(i?6.04f:0);
            scene.objects.push_back({panel,plan.at(driveX+s*6.226f,v),plan.yaw+s*pi*.5f,
                                     {pitch/2.77f,1,1},{1,1,1},0,87});
        }
    }
}
} // namespace pearl::districts::marsa
