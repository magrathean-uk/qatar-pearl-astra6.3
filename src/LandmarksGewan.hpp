#pragma once
#include "AbrajPodium.hpp"
#include "MotionRoad.hpp"

namespace pearl::landmarks {
// Southern tower then northern tower, measured along the deck towards Gewan.
// The grade controls are NOT the footings. In particular road 901746793
// passes right under the northern grade control.
constexpr float southStation=kGewanPylonS[0]-10, northStation=kGewanPylonS[1]+16;
constexpr Color ashlar{.837f,.722f,.573f}, limestone{.908f,.792f,.628f},
                joint{.673f,.533f,.386f}, mahogany{.512f,.287f,.142f};
struct DeckPoint {
    Vec3 p,r;
    float s;
    Vec3 edge(float x,float h) const {return p+r*x+up*h;}
};
// Match the graded subdivision and averaged crossfall axes of the road strip.
// Interpolate between actual edge vertices, especially at the polyline bends.
struct Deck {
    std::vector<DeckPoint> row;
    explicit Deck(const Way& w) {
        float s=0,L=wayLength(w);
        for(size_t i=1;i<w.pts.size();++i) {
            Vec3 a=w.pts[i-1],d=w.pts[i]-a;
            float l=length(d);
            int n=int(std::ceil(l/3));
            for(int j=0;j<n;++j) {
                float t=float(j)/n, station=s+t*l;
                row.push_back({a+d*t+up*wayHeight(w,station,L),{},station});
            }
            s+=l;
        }
        row.push_back({w.pts.back()+up*wayHeight(w,L,L),{},L});
        for(size_t j=0;j<row.size();++j)
            row[j].r=unit(cross(row[std::min(j+1,row.size()-1)].p-row[j?j-1:0].p,up));
    }
    DeckPoint sample(float s) const {
        for(size_t k=1;k<row.size();++k) if(row[k].s>=s) {
            const auto &a=row[k-1], &b=row[k];
            float t=std::max(0.f,(s-a.s)/(b.s-a.s));
            return {a.p+(b.p-a.p)*t,a.r+(b.r-a.r)*t,s};
        }
        return row.back();
    }
};

inline void clockFace(Geo& g) {
    Vec3 c{0,32.55f,1.635f},z{0,0,1};
    g.tube(c-z*.12f,c,.934f,bronze,Metal,36);
    g.disc(c+z*.014f,.883f,z,{.988f,.942f,.828f},Paint,36);
    g.torus(c+z*.032f,z,.905f,.053f,brass,Metal,36,6);
    for(int k=0;k<60;++k) {
        float a=k*pi/30;
        Vec3 d{std::sin(a),std::cos(a),0};
        bool hour=k%5==0;
        g.beam(c+d*(hour?.632f:.771f)+z*.036f,c+d*.835f+z*.036f,
               .014f,hour?.055f:.022f,bronze);
    }
    g.beam(c+z*.067f,c+Vec3{-.405f,.27f,.067f},.037f,.065f,dark);
    g.beam(c+z*.093f,c+Vec3{.54f,.39f,.093f},.032f,.048f,dark);
    g.tube(c+z*.062f,c+z*.14f,.078f,brass);
}

inline void pylon(Scene& scene,const DeckPoint& a,const DeckPoint& b) {
    Geo form,trim;
    // Heights relative to the carriageway. One low opening under the deck,
    // an open road portal, then a much taller lantern between the stay heads.
    form.archway({0,-8.3f,0},14.25f,7.27f,8.53f,3.15f,3.82f,ashlar,Stucco,0,ArchShape::Round,20,3.55f);
    form.archway({0,-.77f,0},14,13.24f,9.44f,6.45f,3.78f,ashlar,Stucco,0,ArchShape::Round,24,4.9f);
    form.archway({0,12.72f,0},13.48f,21.24f,8.41f,14.54f,3.15f,ashlar,Stucco,0,ArchShape::Round,24,4.18f);
    for(float side:{-1.f,1.f}) {
        // The Roads foundation at +/-5.48 reaches -7.9 relative to the deck.
        // Seat the shaft on that footing, with a short stepped shoe only.
        form.box({side*5.48f,-7.71f,0},{3.95f,.63f,4.43f},joint,Concrete);
        form.box({side*5.61f,-7.34f,0},{3.49f,.24f,4.28f},limestone,Stucco);
        form.box({side*5.88f,-.964f,0},{2.98f,.47f,4.42f},limestone,Stone);
        form.box({side*5.88f,-1.34f,0},{2.77f,.305f,4.24f},ashlar,Stone);
        form.box({side*5.88f,-.61f,0},{2.85f,.28f,4.34f},ashlar,Stone);
    }
    auto course=[&](float y,float w,float h,float d,Color c){form.box({0,y,0},{w,h,d},c,Stucco);};
    course(12.445f,14.36f,.28f,4.07f,limestone);
    course(12.635f,14.57f,.11f,4.22f,joint);
    course(12.843f,14.83f,.34f,4.38f,limestone);
    course(13.105f,14.25f,.19f,3.83f,ashlar);
    course(33.97f,13.89f,.3f,3.55f,limestone);
    course(34.16f,14.18f,.14f,3.72f,joint);
    course(34.39f,14.59f,.36f,4.05f,limestone);
    course(35.26f,12.08f,1.39f,3.19f,ashlar);
    course(35.97f,12.49f,.2f,3.5f,joint);
    course(36.24f,12.95f,.35f,3.77f,limestone);
    for(float yaw:{0.f,pi}) {
        auto start=trim.mark();
        clockFace(trim);
        archivolt(trim,{0,5.68f,1.879f},4.72f,4.9f,.102f,.065f,limestone,ArchShape::Round,24);
        archivolt(trim,{0,27.26f,1.567f},4.205f,4.18f,.14f,.083f,limestone,ArchShape::Round,24);
        for(float side:{-1.f,1.f}) {
            trim.box({side*5.76f,23.53f,1.571f},{1.43f,20.55f,.103f},limestone,Stucco);
            trim.box({side*6.49f,23.53f,1.613f},{.068f,20.55f,.084f},joint,Stucco);
            trim.box({side*6.28f,5.96f,1.889f},{.046f,12.32f,.041f},joint,Stucco);
            for(int i=0;i<3;++i) {
                float x=side*(5.21f+i*.6f);
                trim.box({x,13.36f,1.767f},{.53f,.16f,.28f},dark,Metal);
                trim.box({x,-.23f,1.999f},{.51f,.127f,.24f},dark,Metal);
                if(yaw==0) trim.box({side*7.041f,-.22f,(i-1)*.86f},{.184f,.135f,.73f},dark,Metal);
            }
        }
        trim.box({0,35.25f,1.613f},{11.38f,1.26f,.08f},limestone,Stucco);
        trim.transform(start,{},yaw);
    }
    // Crossed rods in the upper opening terminate on the inside of the jambs.
    for(int k=0;k<6;++k) for(float sign:{-1.f,1.f}) {
        float z=sign*.09f;
        form.tube({-4.22f*sign,13.21f+k*1.59f,z},{4.22f*sign,19.25f+k*1.59f,z},
                  .071f,{.415f,.493f,.54f},Metal,6);
    }
    Geo latin,arabic;
    podium::Type{latin,bronze,.171f}.latin("GEWAN",{-4.44f,34.787f,1.651f},8.88f,.952f);
    podium::Type{arabic,bronze,.145f}.gewan({-4.25f,34.923f,1.651f},8.5f,.91f);
    auto mass=form.finish(scene),deco=trim.finish(scene),en=latin.finish(scene),ar=arabic.finish(scene);
    for(auto q:{a,b}) {
        put(scene,mass,q.p,angle(q.r),3200);
        put(scene,deco,q.p,angle(q.r),465);
        put(scene,q.s==a.s?ar:en,q.p,angle(q.r),465);
        put(scene,q.s==a.s?en:ar,q.p,angle(q.r)+pi,465);
    }
}

// One relief panel per road subdivision. The brown pickets are an insert
// between the existing stone parapet and its top rail, not a second guard.
inline void fascia(Scene& scene,const Deck& deck) {
    Geo relief,detail;
    constexpr Color terracotta{.713f,.568f,.466f}, rose{.84f,.715f,.615f};
    relief.box({0,.053f,.012f},{2.792f,1.97f,.14f},rose,Stucco);
    relief.box({0,1.046f,-.039f},{2.799f,.111f,.263f},mahogany,Wood);
    relief.box({0,-.878f,.092f},{2.797f,.12f,.103f},limestone,Stone);
    relief.box({1.352f,.044f,.102f},{.078f,1.85f,.11f},terracotta,Stone);
    for(float y:{-.718f,.889f})
        relief.box({0,y,.096f},{2.6f,.046f,.047f},terracotta,Stone);
    // The rosettes in Q_12827 are small radial cuts in the pale facing.
    Vec3 o{0,.092f,.09f},z{0,0,1};
    for(int k=0;k<28;++k) {
        float a=k*pi/14;
        Vec3 r{std::cos(a),std::sin(a),0}, t{-r.y,r.x,0};
        detail.tri(o+r*.294f+z*.017f,o+r*.427f-t*.018f+z*.017f,
                   o+r*.427f+t*.018f+z*.017f,joint,Stucco);
    }
    for(float sign:{-1.f,1.f}) {
        float x=1.288f*sign;
        detail.box({x,.076f,.099f},{.036f,1.616f,.046f},terracotta,Stone);
        relief.box({x,1.298f,-.098f},{.088f,.475f,.144f},mahogany,Wood);
        detail.sphere({x,1.598f,-.104f},{.066f,.096f,.066f},brass,Metal,8,5);
    }
    // Brass facing wraps just the outboard edge of Roads' white metal cap.
    relief.box({0,1.489f,-.103f},{2.798f,.087f,.05f},mahogany,Wood);
    for(int j=-7;j<=7;++j) {
        float x=j*.159f;
        detail.pipe({{x,1.095f,-.087f},{x,1.199f,-.021f},{x,1.285f,-.045f},{x,1.47f,-.103f}},
                    .018f,brass,Metal,5);
    }
    auto base=relief.finish(scene),filigree=detail.finish(scene);
    for(size_t k=1;k<deck.row.size();++k) for(float side:{-1.f,1.f}) {
        auto a=deck.row[k-1],b=deck.row[k];
        Vec3 left=a.edge(side*4.61f,0),right=b.edge(side*4.61f,0);
        Vec3 d=(right-left)*side;
        float roll=-std::atan2(d.y,std::hypot(d.x,d.z));
        for(auto id:{base,filigree})
            put(scene,id,(left+right)*.5f,angle(d),id==base?1050:175,
                {length(d)/2.8f,1,1},white,roll);
    }
}

// Q_12827 and Q_12830. The road builder supplies the continuous underside
// at -0.95. Attach shallow curved transverse brackets and square downlights
// to that surface without adding another slab or altering the road level.
inline void soffit(Scene& scene,const Deck& deck) {
    Geo bracket,light;
    constexpr Color concrete{.728f,.645f,.52f};
    for(float side:{-1.f,1.f}) {
        std::vector<GeoPt> section{{1.19f,0},{1.19f,.347f},{1.6f,.285f},{2.08f,.193f},
                                  {2.64f,.132f},{3.21f,.124f},{3.66f,.155f},{4.17f,.242f},
                                  {4.45f,.242f},{4.45f,0}};
        std::vector<Vec3> rim;
        for(auto p:section) rim.push_back({side*p.x,0,p.y});
        bracket.prism(rim,{},-.147f,.294f,concrete,Concrete,true,true);
    }
    bracket.transform({}, {0,-.948f,0},0,pi/2);
    for(float side:{-1.f,1.f}) {
        bracket.box({side*4.147f,-1.214f,0},{.218f,.115f,.186f},gunmetal,Metal);
        bracket.box({side*4.147f,-1.276f,0},{.143f,.017f,.129f},{.235f,.212f,.173f},Lamp);
    }
    light.box({0,-.975f,0},{.614f,.053f,.617f},concrete,Concrete);
    light.box({0,-1.01f,0},{.365f,.035f,.372f},dark,Metal);
    light.box({0,-1.03f,0},{.274f,.018f,.283f},{.169f,.153f,.133f},Lamp);
    auto rib=bracket.finish(scene),fixture=light.finish(scene);
    constexpr int bays=20;
    for(int j=0;j<bays;++j) {
        float s=southStation+(j+.5f)*(northStation-southStation)/bays;
        auto q=deck.sample(s);
        put(scene,rib,q.p,angle(q.r),238);
        if(j%2==0) put(scene,fixture,q.p,angle(q.r),128);
    }
}

inline void gewan(Scene& scene,const Way& way,const Way* ramp) {
    if(wayLength(way)<northStation+10) return;
    Deck deck(way);
    auto south=deck.sample(southStation),north=deck.sample(northStation);
    pylon(scene,south,north);
    fascia(scene,deck);
    soffit(scene,deck);
    Deck continuation(ramp?*ramp:way);
    for(auto q:{south,north}) for(float direction:{-1.f,1.f}) {
        Geo cables,sockets;
        Vec3 along=cross(up,unit(q.r))*direction;
        // Leave the deck-to-ramp expansion joint between sockets. The
        // northern coping steps in here and its cross-section turns.
        bool exitFan=q.s==northStation && direction>0;
        for(float side:{-1.f,1.f}) for(int i=0;i<10;++i) {
            float s=q.s+direction*(exitFan?11.05f+4.58f*i:14.2f+4.285f*i);
            bool beyond=s>deck.row.back().s;
            if(beyond && !ramp) continue;
            DeckPoint foot=beyond?continuation.sample(s-deck.row.back().s):deck.sample(s);
            Vec3 head=q.edge(side*5.463f,20.08f+1.461f*i)+along*1.56f;
            // Road's ramp footway is clipped to 2.0 m in half-metre
            // increments. The retaining-wall coping is 40 cm further in.
            Vec3 anchor=foot.edge(side*(beyond?4.05f:4.47f),.964f);
            Vec3 d=unit(anchor-head);
            cables.tube(head,anchor,.066f,{.229f,.286f,.337f},Metal,7);
            sockets.cone(head-d*.07f,head+d*.87f,.225f,.146f,dark,Metal,10);
            sockets.tube(head+d*.83f,head+d*.982f,.158f,steel,Metal,8);
            sockets.tube(anchor-d*1.59f,anchor,.124f,steel,Metal,8);
            sockets.cone(anchor-d*.87f,anchor,.151f,.235f,bronze,Metal,8);
            sockets.box(anchor,{.37f,.41f,.47f},joint,Stone,angle(foot.r));
        }
        put(scene,cables.finish(scene),{},0,1550);
        put(scene,sockets.finish(scene),{},0,365);
    }
}
} // namespace pearl::landmarks
