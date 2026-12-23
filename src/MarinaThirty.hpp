#pragma once
// Private to Districts.cpp. The two mouths of the porte-cochère and the
// stepped shop line behind the arcades share the inbound driver's frame.
#include "DistrictsRoofs.hpp"
#include "SolidShapes.hpp"

namespace pearl::districts::thirty {

constexpr Vec3 centre{-681.64f,0,591.28f}, junction{-648.93f,0,624.91f};
constexpr float half=8, throat=14.65f, street=29.4f, depth=.92f, vault=6.56f, gallery=5.24f;
constexpr Color travertine{.925f,.823f,.681f}, honey{.802f,.636f,.473f},
                pale{.982f,.924f,.805f}, basalt{.246f,.225f,.215f},
                patina{.105f,.238f,.231f}, gold{.887f,.678f,.367f}, ember{1,.794f,.489f};
struct Axes {
    Vec3 z=unit(junction-centre), x=cross(up,z);
    float yaw=std::atan2(x.z,x.x);
    Vec3 world(Vec3 p) const {return centre+x*p.x+up*p.y+z*p.z;}
    Vec3 local(Vec3 p) const {return {dot(p-centre,x),p.y,dot(p-centre,z)};}
};

// cleanRing has already normalised winding. Register on the two shoulders
// and the ends of the waterside break before indexing the surveyed returns.
inline bool fit(const Way& w,Ring& r) {
    if (w.id!=876258924 || w.get("pearl")!="building" || r.size()!=59 ||
        buildingMinHeight(w)!=0 || buildingHeight(w)!=10) return false;
    auto at=std::find_if(r.begin(),r.end(),[](Vec3 p){return length(p-Vec3{-758.38f,0,602.18f})<.03f;});
    if (at==r.end()) return false;
    auto matches=[&](size_t i,float x,float z) {
        return length(r[(at-r.begin()+i)%r.size()]-Vec3{x,0,z})<.03f;
    };
    if (!matches(9,-673.74f,619.76f) || !matches(10,-662.68f,613.05f) ||
        !matches(11,-651.61f,603.65f) || !matches(41,-688.19f,570.9f) ||
        !matches(48,-672.6f,602.05f) || !matches(55,-700.06f,581.77f)) return false;
    std::rotate(r.begin(),at,r.end());
    return true;
}

// The stone face follows the same ellipse and subdivisions as the opening.
// Each voussoir turns into the reveal, with a deeper key and a narrow hood.
inline void surround(Geo& g,float radius,float spring,float rise,float width,int n,bool drive) {
    auto curve=[&](int i,float offset,float z) {
        float t=pi*i/n;
        return Vec3{-(radius+offset)*std::cos(t),spring+(rise+offset)*std::sin(t),z};
    };
    for (int j=0;j<n;++j) {
        bool key=j==n/2;
        float d=key?.255f:drive?.145f:.096f;
        float w=width*(key?1.32f:1.f);
        Vec3 a=curve(j,0,d),b=curve(j+1,0,d),c=curve(j+1,w,d),e=curve(j,w,d);
        Color tint=key?pale:j%2?travertine:pale*.975f;
        g.quad(a,b,c,e,tint,Stone);
        g.quad(curve(j,0,0),curve(j+1,0,0),b,a,travertine*.76f,Stone);
        g.quad(e,c,curve(j+1,w,0),curve(j,w,0),travertine,Stone);
        if (key) {
            g.quad(curve(j,0,0),a,e,curve(j,w,0),honey,Stone);
            g.quad(b,curve(j+1,0,0),curve(j+1,w,0),c,honey,Stone);
        }
        if (drive) {
            Vec3 l=curve(j,width+.11f,.11f),r=curve(j+1,width+.11f,.11f);
            g.quad(curve(j,width+.045f,0),curve(j+1,width+.045f,0),r,l,honey,Stone);
            g.quad(l,r,curve(j+1,width+.11f,0),curve(j,width+.11f,0),pale,Stone);
        }
    }
}

// Raised brass numerals on a green stone cartouche. The strokes sit on
// the panel, including the small waist between the bowls of the three.
inline void number(Geo& g) {
    g.box({0,8.14f,.136f},{3.14f,1.84f,.34f},pale,Stone);
    g.box({0,8.14f,.313f},{2.87f,1.59f,.046f},gold,Metal);
    g.box({0,8.14f,.345f},{2.79f,1.51f,.038f},patina,Stone);
    auto stroke=[&](float x,float y,float w,float h,float start,float sweep,int count) {
        constexpr float waist=8.153f;
        Vec3 back{0,0,-.025f};
        auto pt=[&](int i,float delta) {
            float a=start+sweep*i/count;
            float py=y+(h+delta)*std::sin(a);
            if (x<0) py=y>waist?std::max(py,waist):std::min(py,waist);
            return Vec3{x+(w+delta)*std::cos(a),py,.386f};
        };
        for (int i=0;i<count;++i) {
            auto a=pt(i,-.048f),b=pt(i,.048f),c=pt(i+1,.048f),d=pt(i+1,-.048f);
            g.quad(a,b,c,d,gold,Metal);
            g.quad(b,b+back,c+back,c,bronze,Metal);
            g.quad(d,d+back,a+back,a,bronze,Metal);
            if (x<0 && i==0) g.quad(a,a+back,b+back,b,bronze,Metal);
            if (x<0 && i==count-1) g.quad(c,c+back,d+back,d,bronze,Metal);
        }
    };
    stroke(.449f,8.14f,.327f,.523f,0,2*pi,20);
    stroke(-.475f,8.403f,.303f,.25f,-.5f*pi,1.31f*pi,10);
    stroke(-.475f,7.878f,.339f,.275f,-.83f*pi,1.33f*pi,10);
}

inline Geo portal(bool fine) {
    Geo g;
    constexpr float spring=3.71f,rise=2.43f,r=5.54f;
    // Front at z=0, the back rebated into the passage at -depth.
    g.archway({0,-.25f,-depth*.5f},2*half,10.23f,2*r,spring+.25f,depth,
              travertine,Stone,0,ArchShape::Round,fine?27:13,rise);
    g.box({0,9.70f,-.19f},{16.34f,.44f,1.63f},pale,Stone);
    g.box({0,10.10f,-.31f},{16.54f,.27f,1.74f},travertine,Stone);
    g.box({0,10.44f,-.359f},{16.14f,.46f,.91f},limestone,Stone);
    g.box({0,10.705f,-.359f},{16.39f,.162f,1.135f},pale,Stone);
    for (float side:{-1.f,1.f}) {
        float x=side*6.74f;
        g.box({x,4.70f,.091f},{1.65f,9.56f,.39f},pale,Stone);
        g.box({x,.35f,.175f},{1.92f,.95f,.68f},honey,Stone);
        g.box({x,3.63f,.211f},{2.12f,.26f,.72f},pale,Stone);
        g.box({side*3.72f,8.13f,.023f},{3.42f,1.82f,.128f},pane,Glass);
        g.box({x,10.508f,-.36f},{1.803f,.77f,1.272f},travertine,Stone);
        g.box({x,10.937f,-.36f},{2.003f,.157f,1.447f},pale,Stone);
        if (!fine) continue;
        for (float y:{.86f,3.38f,3.85f,9.12f,9.38f})
            g.box({x,y,.209f},{1.91f,.126f,.582f},y==3.38f?honey:pale,Stone);
        for (int i=1;i<=5;++i)
            g.box({x,.89f+.403f*i,.29f},{1.65f,.022f,.019f},limestone*.73f,Stone);
        for (float a:{-.62f,.62f}) {
            g.box({x+a,6.48f,.306f},{.157f,5.14f,.14f},travertine,Stone);
            g.box({x+a,2.10f,.315f},{.128f,2.30f,.16f},pale,Stone);
        }
        // Fluted bronze lanterns fixed into the projecting imposts.
        g.box({x,2.25f,.395f},{.522f,1.62f,.243f},bronze,Metal);
        g.box({x,2.25f,.559f},{.325f,1.28f,.19f},ember,Lamp);
        for (float u:{-.173f,0.f,.173f})
            g.box({x+u,2.25f,.654f},{.032f,1.34f,.057f},bronze,Metal);
        for (float y:{1.56f,2.94f}) g.box({x,y,.49f},{.51f,.102f,.44f},gold,Metal);
        // Paired clerestories above the entrance, recessed behind a grille.
        float centreX=side*3.72f;
        for (float y:{7.17f,9.09f}) g.box({centreX,y,.101f},{3.83f,.19f,.37f},pale,Stone);
        for (int j=-6;j<=6;++j)
            g.box({centreX+.282f*j,8.13f,.113f},{j%3?.036f:.082f,1.81f,.10f},bronze,Metal);
        for (float y:{7.57f,8.69f}) g.box({centreX,y,.164f},{3.45f,.052f,.068f},gold,Metal);
    }
    if (fine) {
        surround(g,r,spring,rise,.46f,27,true);
        // Continue the cut stone on the passage side of the opening.
        auto back=g.mark();
        surround(g,r,spring,rise,.282f,27,false);
        for (float s:{-1.f,1.f}) {
            g.box({s*5.757f,1.79f,.048f},{.381f,3.789f,.208f},pale,Stone);
            g.box({s*5.777f,.322f,.072f},{.626f,.834f,.323f},honey,Stone);
            g.box({s*5.749f,3.61f,.103f},{.652f,.231f,.36f},pale,Stone);
        }
        g.transform(back,{0,0,-depth},pi);
        number(g);
        for (int i=-14;i<=14;++i) g.box({i*.52f,9.38f,.269f},{.235f,.27f,.43f},travertine,Stone);
        g.box({0,9.20f,.132f},{15.78f,.119f,.411f},pale,Stone);
    }
    return g;
}

// A continuous arcade behind the piers. Glazing only occurs at the back
// of the walk. Wall, bronze transom and the door pair form one shared bay.
inline Geo shop(bool fine,bool cafe) {
    Elevation e(Bay::Shop,1,fine?Lod::Near:Lod::Far);
    auto& g=e.g;
    e.face(0,-.25f,6,gallery+.25f,0,travertine*.76f,Stone);
    for (float side:{-1.f,1.f}) {
        float x=side*1.286f;
        e.glass(x,.225f,2.508f,2.877f,cafe?2:3,.063f);
        e.face(x,3.17f,2.512f,.95f,.053f,pane,Glass);
        if (!fine) continue;
        e.relief(side*2.709f,.09f,.305f,4.237f,.23f,travertine,Stone);
        e.relief(side*2.537f,.206f,.105f,3.972f,.117f,bronze,Metal);
        e.relief(side*.862f,.214f,.064f,3.95f,.104f,bronze,Metal);
        e.relief(side*.139f,1.057f,.041f,.65f,.176f,gold,Metal,.08f);
        for (float y:{1.073f,1.65f})
            e.relief(side*.139f,y,.055f,.053f,.137f,bronze,Metal,.056f);
    }
    e.relief(0,.179f,.095f,3.99f,.119f,bronze,Metal);
    e.relief(0,3.084f,5.18f,.106f,.134f,bronze,Metal);
    e.relief(0,4.114f,5.195f,.616f,.124f,cafe?patina:bronze,Wood);
    if (fine) {
        for (float y:{4.132f,4.66f}) e.relief(0,y,5.177f,.045f,.149f,gold,Metal);
        e.relief(0,.164f,5.19f,.12f,.187f,bronze,Metal);
        e.relief(0,4.754f,5.875f,.19f,.427f,pale,Stone);
        for (int j=-2;j<=2;++j) e.relief(j*.85f,3.186f,.033f,.93f,.091f,bronze,Metal);
        // A short valance shades the café transoms. The other merchants
        // have a raised geometric brass motif in the dark timber fascia.
        if (cafe) {
            g.quad({-2.61f,4.08f,.043f},{-2.61f,3.73f,.893f},
                   {2.61f,3.73f,.893f},{2.61f,4.08f,.043f},patina,Cloth);
            e.face(0,3.557f,5.22f,.173f,.893f,patina,Cloth);
            e.face(0,3.583f,5.215f,.022f,.9f,gold,Cloth);
            for (float s:{-1.f,1.f}) {
                float x=s*2.61f;
                Vec3 tip{x,3.73f,.893f},base{x,3.73f,.043f};
                if (s<0) std::swap(tip,base);
                g.tri({x,4.08f,.043f},tip,base,patina,Cloth);
                g.beam({x,3.56f,.041f},{x,3.75f,.871f},.042f,.043f,bronze,Metal);
            }
        } else for (int i=-2;i<=2;++i) {
            float x=i*.413f;
            g.obox({x,4.416f,.132f},{.218f,.218f,.046f},gold,Metal,0,0,pi*.25f);
            g.obox({x,4.416f,.155f},{.145f,.145f,.023f},bronze,Metal,0,0,pi*.25f);
        }
    }
    return std::move(g);
}

// Local chord 5 m, partly sunk into the arcade deck. The same voussoirs
// and intrados turn along the two sides of the covered drive.
inline Geo arch(bool fine) {
    Geo g;
    g.archway({0,-.25f,-.31f},5,gallery+.535f,4.03f,3.28f,.62f,
              travertine,Stone,0,ArchShape::Round,fine?13:7,1.603f);
    if (fine) {
        surround(g,2.015f,3.03f,1.603f,.208f,13,false);
        Vec3 rose{0,gallery,-1.34f};
        g.tube(rose+up*.012f,rose-up*.12f,.281f,bronze,Metal,8);
        g.cone(rose-up*.11f,rose-up*.282f,.238f,.13f,ember,Lamp,8);
        g.tube(rose-up*.268f,rose-up*.304f,.145f,gold,Metal,8);
    }
    return g;
}

inline Geo upper(bool fine) {
    Elevation e(Bay::Marina,1,fine?Lod::Near:Lod::Far);
    auto& g=e.g;
    e.face(0,gallery+.285f,5,10-gallery-.285f,0,travertine,Stucco);
    g.box({0,5.471f,.174f},{5,.228f,.576f},pale,Stone);
    g.box({0,9.80f,.124f},{5,.37f,.406f},pale,Stone);
    e.relief(0,5.925f,3.74f,3.071f,.039f,pane,Glass);
    if (fine) {
        for (float s:{-1.f,1.f}) {
            e.glass(s*.871f,6.003f,1.638f,2.457f,s<0?0:1,.055f);
            e.relief(s*1.876f,5.831f,.192f,3.285f,.188f,pale,Stone);
            e.relief(s*.845f,5.962f,.051f,3.008f,.094f,bronze,Metal);
        }
        e.relief(0,5.991f,.103f,3.01f,.097f,bronze,Metal);
        e.relief(0,8.45f,3.74f,.089f,.112f,bronze,Metal);
        e.relief(0,9.005f,4.104f,.173f,.275f,pale,Stone);
        e.relief(0,5.672f,4.402f,.242f,.724f,limestone,Stone);
        for (float y:{5.933f,6.73f})
            g.box({0,y,.635f},{4.13f,.069f,.081f},bronze,Metal);
        for (int i=-10;i<=10;++i)
            g.box({.20f*i,6.262f,.635f},{i%5?.034f:.059f,.967f,.043f},iron,Metal);
        for (float s:{-1.f,1.f}) g.box({s*2,6.73f,.332f},{.069f,.069f,.644f},bronze,Metal);
        for (int i=-1;i<=1;++i) for (float side:{-1.f,1.f}) {
            Vec3 p{float(i)+side*.201f,6.328f,.664f};
            for (float dir:{-1.f,1.f})
                g.beam(p,{float(i),6.328f+dir*.31f,.664f},.025f,.032f,bronze,Metal);
        }
    }
    return std::move(g);
}

// One full post per joint, including the joint at each change of bearing.
// Its return seals the gap between the backs of the adjacent chord walls.
inline Geo post(bool fine) {
    Geo g;
    g.box({0,2.51f,-.32f},{.875f,5.32f,.851f},travertine,Stone);
    g.box({0,.368f,-.32f},{1.034f,.769f,1.033f},honey,Stone);
    g.box({0,3.032f,-.32f},{1.166f,.188f,1.159f},pale,Stone);
    if (fine) {
        g.box({0,.774f,-.32f},{1.108f,.119f,1.121f},pale,Stone);
        g.box({0,2.859f,-.32f},{1.006f,.157f,.966f},limestone,Stone);
        for (int j=1;j<=5;++j)
            g.box({0,.827f+.331f*j,.109f},{.866f,.016f,.021f},limestone*.73f,Stone);
        g.box({0,2.096f,.148f},{.228f,.808f,.127f},bronze,Metal);
        g.box({0,2.096f,.228f},{.145f,.612f,.089f},ember,Lamp);
        for (float y:{1.76f,2.432f}) g.box({0,y,.217f},{.28f,.069f,.197f},gold,Metal);
    }
    return g;
}

// The road kit carries two sloping footways all the way to the last node.
// Let the tesserae turn over those shoulders and back down into the square.
// Split at every change of crossfall so a long chord cannot slice a kerb.
struct Inlay {
    Geo g;
    static constexpr float cuts[]{-8.72f,-5.37f,-3.08f,-2.62f,2.62f,3.08f,5.37f,8.72f};
    static float level(Vec3 p) {
        float x=std::abs(p.x);
        float lift=std::clamp(std::min({(x-2.62f)/.46f,(8.72f-x)/3.35f,(p.z+3.6f)/3.6f}),0.f,1.f);
        return .024f+lift*(.117f+.0149f*std::clamp(x-3.08f,0.f,2.29f));
    }
    // Break the exposed riser at exactly the same stations as the top,
    // including where it crosses the two existing kerbs.
    void edge(Vec3 a,Vec3 b,Color c) {
        auto span=[&](Vec3 p,Vec3 q) {
            g.quad(p-up*.126f,q-up*.126f,q+up*level(q),p+up*level(p),c,Stone);
        };
        bool reverse=a.x>b.x;
        if (reverse) std::swap(a,b);
        Vec3 p=a;
        for (float x:cuts) if (a.x<x && x<b.x) {
            Vec3 q=a+(b-a)*((x-a.x)/(b.x-a.x));
            if (reverse) span(q,p); else span(p,q);
            p=q;
        }
        if (reverse) span(b,p); else span(p,b);
    }
    void patch(Ring r,Color tint,Material m) {
        // A patch never crosses the z=0 diameter. On the quay side only,
        // ease the raised paving down over the first 3.6 m.
        auto emit=[&](Ring& piece) {
            if (piece.size()<3) return;
            for (auto& p:piece) p.y=level(p);
            for (size_t i=2;i<piece.size();++i) {
                Vec3 a=piece[0],b=piece[i-1],c=piece[i];
                auto n=cross(b-a,c-a);
                if (std::abs(n.y)<.000001f) continue;
                if (n.y<0) {std::swap(b,c); n=-n;}
                n=unit(n);
                auto pt=[&](Vec3 p){return g.vtx(p,n,p.x*.67f,p.z*.67f,tint,m);};
                auto first=pt(a);
                pt(b); pt(c); g.tri3(first,first+1,first+2);
            }
        };
        for (float cut:cuts) {
            if (r.empty()) break;
            if (std::none_of(r.begin(),r.end(),[&](Vec3 p){return p.x<cut;})) continue;
            if (std::all_of(r.begin(),r.end(),[&](Vec3 p){return p.x<cut;})) break;
            Ring left,right;
            Vec3 a=r.back();
            for (Vec3 b:r) {
                if ((a.x<cut)!=(b.x<cut)) {
                    Vec3 p=a+(b-a)*((cut-a.x)/(b.x-a.x));
                    p.x=cut;
                    left.push_back(p);
                    right.push_back(p);
                }
                (b.x<cut?left:right).push_back(b);
                a=b;
            }
            emit(left);
            r=std::move(right);
        }
        emit(r);
    }
};

inline Geo court(bool fine) {
    Inlay floor;
    constexpr Color brick{.584f,.375f,.311f}, smoke{.435f,.339f,.29f},
                    olive{.42f,.461f,.399f}, cream{.903f,.839f,.711f};
    constexpr int n=64;
    auto spoke=[](int i,float r) {
        float t=(i%n)*(2*pi/n);
        return Vec3{r*std::sin(t),0,r*std::cos(t)};
    };
    for (int i=0;i<n;++i) {
        auto a=[&](float r){return spoke(i,r);};
        auto b=[&](float r){return spoke(i+1,r);};
        auto band=[&](float from,float to,Color tint,Material m=Stone) {
            floor.patch({a(from),b(from),b(to),a(to)},tint,m);
        };
        if (fine) {
            // Eight long and eight short compass points cut into olive tile.
            // All rings and rays meet edge to edge on a single surface.
            auto tip=[](int j){return j%4?1.28f:j%8?3.77f:4.56f;};
            floor.patch({{},a(.72f),b(.72f)},honey,Stone);
            band(.72f,.87f,basalt);
            band(.87f,1.28f,cream);
            float ra=tip(i),rb=tip(i+1);
            if (ra>1.28f) floor.patch({a(1.28f),b(1.28f),a(ra)},cream,Stone);
            if (rb>1.28f) floor.patch({a(1.28f),b(1.28f),b(rb)},honey,Stone);
            floor.patch({a(ra),b(rb),b(4.94f),a(4.94f)},olive,Tile);
            band(4.94f,5.11f,smoke);
            band(5.11f,5.35f,cream);
            band(5.35f,5.51f,olive);
            band(5.51f,6.57f,i%4?cream:travertine);
            band(6.57f,6.82f,smoke);
        } else {
            floor.patch({{},a(5.26f),b(5.26f)},olive,Tile);
            band(5.26f,6.82f,cream);
        }
        band(6.82f,14.83f,brick*(.97f+.009f*((i*3)%7)),Pavers);
        band(14.83f,15.12f,smoke);
        band(15.12f,15.56f,cream);
        floor.edge(a(15.56f),b(15.56f),smoke);
    }
    return std::move(floor.g);
}

// Recessed coffers over the drive. Each crosses from one side arcade to
// the other. Lamps are held on bronze ceiling roses between the beams.
inline Geo coffer() {
    Geo g;
    for (float side:{-1.f,1.f}) {
        float x=side*2.674f;
        g.box({x,vault-.082f,0},{4.822f,.171f,3.701f},honey,Wood);
        g.box({x,vault-.164f,0},{4.671f,.053f,3.552f},pale,Stucco);
        g.box({x,vault-.185f,0},{4.23f,.06f,3.126f},travertine,Stucco);
        Vec3 anchor{x,vault,0};
        g.tube(anchor-up*.303f,anchor-up*.20f,.352f,bronze,Metal,12);
        g.tube(anchor-up*.535f,anchor-up*.274f,.053f,bronze,Metal,8);
        g.lathe(anchor,-up,{{0,.491f},{.228f,.554f},{.157f,.90f},{0,.96f}},ember,Lamp,8);
        g.tube(anchor-up*.58f,anchor-up*.507f,.25f,bronze,Metal,8);
        g.cone(anchor-up*.89f,anchor-up*1.027f,.182f,.036f,bronze,Metal,8);
        for (float s:{-1.f,1.f})
            g.beam(anchor+Vec3{s*.218f,-.564f,0},anchor+Vec3{s*.159f,-.903f,0},.034f,.034f,bronze,Metal);
    }
    g.box({0,vault-.14f,0},{.227f,.31f,4.36f},pale,Stone);
    return g;
}

using Pair=std::array<uint32_t,2>;
struct Assembly {
    Scene& scene;
    Axes axes;
    Pair door,archway,shopfront,cafe,windows,pier,tiles;
    uint32_t soffit;
    template<class Store>
    Assembly(Scene& s,Store save):scene(s) {
        auto pair=[&](auto model){return save(s,{model(true),model(false)});};
        door=pair(portal); archway=pair(arch);
        shopfront=pair([](bool fine){return shop(fine,false);});
        cafe=pair([](bool fine){return shop(fine,true);});
        windows=pair(upper); pier=pair(post); tiles=pair(court);
        soffit=coffer().finish(scene);
    }
    void put(Pair ids,Vec3 p,float angle,float width=1,float range=116) {
        Vec3 scale{width,1,1},white{1,1,1};
        scene.objects.push_back({ids[0],axes.world(p),axes.yaw+angle,scale,white,0,range});
        scene.objects.push_back({ids[1],axes.world(p),axes.yaw+angle,scale,white,range,16000});
    }
    // The model stands with its front on the wall line. The plinth is
    // centred 32 cm behind it and carries the contact at bumper height.
    void column(Vec3 p,float angle) {
        put(pier,p,angle);
        solid::post(scene,axes.world(p+forward(angle)*.32f),.55f,5.f);
    }
    void bay(Pair ids,Vec3 a,Vec3 b,float span) {
        Vec3 d=b-a;
        put(ids,(a+b)*.5f,std::atan2(d.z,d.x),length(d)/span);
    }
};

// The pale coping and the second, lower parapet sit on the same roof
// polygon as the two long wings. Mitres follow the actual chord joins.
inline void parapets(Geo& shell,const Ring& front,const Ring& back) {
    auto strip=[&](float lo,float hi,float base,float height,Color tint) {
        Ring band;
        auto p=[&](int i,float t){return front[i]+(back[i]-front[i])*t;};
        for (int i=0;i<int(front.size());++i) band.push_back(p(i,lo));
        for (int i=int(front.size())-1;i>=0;--i) band.push_back(p(i,hi));
        shell.prism(band,{},base,height,tint,Stone,true,true);
    };
    strip(0,.081f,9.94f,.578f,travertine);
    strip(-.035f,.115f,10.48f,.158f,pale);
    strip(.861f,.942f,9.955f,.383f,limestone);
    strip(.828f,.962f,10.308f,.108f,pale);
}

// Full-depth reveals and a separate roof for the sheltered walk. Unlike
// the upper chord, the rear shop wall follows the larger radius. Its last
// bay lands exactly on the original end of the waterside wing.
inline Ring promenade(Assembly& kit,Geo& shell,float side,Vec3 end) {
    Vec3 first{side*half,0,throat};
    const float start=std::atan2(half,throat),finish=std::atan2(std::abs(end.x),-end.z);
    const int count=side>0?7:8;
    Ring front,back,walk;
    auto facing=[&](Pair id,Vec3 a,Vec3 b,float width) {
        if (side>0) std::swap(a,b);
        kit.bay(id,a,b,width);
    };
    for (int i=0;i<=count;++i) {
        float a=start+(pi-finish-start)*i/count;
        Vec3 dir{side*std::sin(a),0,std::cos(a)};
        Vec3 p=i?dir*length(first):first;
        Vec3 q=i==count?end:dir*21.2f;
        front.push_back(p);
        back.push_back(q);
        walk.push_back(dir*15.52f);
        kit.column(p,pi-side*a);
        if (i) {
            facing(kit.archway,front[i-1],p,5);
            facing(kit.windows,front[i-1],p,5);
            facing((i+(side<0))%4<2?kit.cafe:kit.shopfront,back[i-1],q,6);
        }
    }
    // Meet the portico and the pavement outside the two shop doors.
    Vec3 corner{side*half,0,back[0].z};
    Ring cover=front;
    cover.insert(cover.end(),back.rbegin(),back.rend());
    cover.push_back(corner);
    roofSlab(shell,cover,gallery,travertine*.80f,Stone,true);
    walk.front()={side*5.34f,0,throat};
    walk.insert(walk.end(),back.rbegin(),back.rend());
    walk.push_back(corner);
    walk.push_back(first);
    shell.prism(walk,{},-.14f,.326f,limestone,Stone);
    auto close=[&](Vec3 a,Vec3 b,float low,float high) {
        if (side>0) std::swap(a,b);
        shell.quad(a+up*low,b+up*low,b+up*high,a+up*high,travertine,Stone);
    };
    close(corner,back.front(),-.25f,gallery);
    facing(kit.archway,front.back(),back.back(),5);
    facing(kit.windows,front.back(),back.back(),5);
    kit.put(kit.pier,back.back(),side*(finish+pi*.5f));
    parapets(shell,front,back);
    return front;
}

inline void passage(Assembly& kit,Geo& shell) {
    constexpr float a=throat+depth,b=street-depth,step=(b-a)/3;
    kit.put(kit.door,{0,0,street},0,1,183);
    kit.put(kit.door,{0,0,throat},pi,1,183);
    kit.put(kit.tiles,{},0,1,231);
    roofSlab(shell,{{-half,0,a},{half,0,a},{half,0,b},{-half,0,b}},vault,travertine*.83f,Stone,true);
    for (float s:{-1.f,1.f}) {
        // A raised shop sill continues the pavement, leaving the kerb
        // and the entire 6.2 m asphalt strip open between the two portals.
        float x=s*5.34f;
        shell.prism({{x,0,throat},{x,0,street},{s*half,0,street},{s*half,0,throat}},
                    {},-.163f,.339f,travertine,Stone);
        auto sideBay=[&](Pair ids,float offset,float z,float width) {
            Vec3 p{s*offset,0,z},q{s*offset,0,z+step};
            if (s<0) std::swap(p,q);
            kit.bay(ids,p,q,width);
        };
        for (int i=0;i<3;++i) {
            float z=a+step*i;
            sideBay(kit.archway,5.86f,z,5);
            sideBay(i==1?kit.cafe:kit.shopfront,half,z,6);
            if (i) kit.column({s*5.86f,0,z},s*pi*.5f);
        }
        // The mapped outline is solid across the two mouths only. Follow
        // the shop fronts and the returns of both portals inside it.
        constexpr float jamb=5.54f, plinth=.5f;
        Ring wall;
        for (Vec3 p:{Vec3{half,0,throat-plinth},{jamb,0,throat-plinth},{jamb,0,a},{half,0,a},
                     {half,0,b},{jamb,0,b},{jamb,0,street+plinth},{half,0,street+plinth}})
            wall.push_back(kit.axes.world({s*p.x,0,p.z}));
        solid::walls(kit.scene,wall,gallery,false);
        // Stone haunch above the side arches, soffit beneath the gallery.
        Vec3 l{s*5.86f,0,a},r{s*5.86f,0,b};
        if (s<0) std::swap(l,r);
        shell.quad(l+up*(gallery+.285f),r+up*(gallery+.285f),r+up*vault,l+up*vault,limestone,Stone);
        roofSlab(shell,{l,r,{s*half,0,r.z},{s*half,0,l.z}},gallery,honey,Stone,true);
    }
    for (int i=0;i<3;++i) {
        float z=a+step*(i+.5f);
        kit.scene.objects.push_back({kit.soffit,kit.axes.world({0,0,z}),kit.axes.yaw,
                                     {1,1,step/4.36f},{1,1,1},0,143});
        if (i) shell.box({0,vault-.165f,z-step*.5f},{11.89f,.381f,.322f},pale,Stone);
    }
}

template<class Library,class Wing,class Store>
void build(Library& lib,const Ring& r,Wing wing,Store save) {
    for (size_t j=0;j<r.size();++j) if (j<9 || (j>=11 && j<41) || j>=55) wing(j);
    Assembly kit(lib.scene,save);
    Geo& g=lib.block(centre);
    auto start=g.mark();
    passage(kit,g);
    const Axes& axes=kit.axes;
    Ring east=promenade(kit,g,1,axes.local(r[41])),west=promenade(kit,g,-1,axes.local(r[55]));
    g.transform(start,centre,axes.yaw);
    Vec3 left=axes.world({-half,0,street}),right=axes.world({half,0,street});
    // Use the same back wall and upper windows on the two short splays.
    for (auto edge:{std::pair{r[9],left},std::pair{right,r[11]}}) {
        auto a=axes.local(edge.first),b=axes.local(edge.second);
        kit.bay(kit.cafe,a,b,6);
        kit.bay(kit.windows,a,b,5);
        Vec3 p=edge.first+up*gallery,q=edge.second+up*gallery;
        g.quad(p,q,q+up*.285f,p+up*.285f,travertine,Stone);
    }
    Ring roof(r.begin(),r.begin()+10);
    roof.insert(roof.end(),{left,right});
    roof.insert(roof.end(),r.begin()+11,r.begin()+42);
    for (auto i=east.rbegin();i!=east.rend();++i) roof.push_back(axes.world(*i));
    for (Vec3 p:west) roof.push_back(axes.world(p));
    roof.insert(roof.end(),r.begin()+55,r.end());
    roofSlab(g,roof,10,limestone*.92f,Concrete);
}

} // namespace pearl::districts::thirty
