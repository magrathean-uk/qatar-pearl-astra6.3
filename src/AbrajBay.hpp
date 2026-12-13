#pragma once
// Private to Districts.cpp. The two pairs on the inside of Abraj Bay.
// See docs/AbrajBay.md for the plan convention, level numbers and survey.
#include "DistrictsRoofs.hpp"
#include "PortalFurniture.hpp"
#include <optional>

namespace pearl::districts::abrajbay {

constexpr float pitch=4.1f, podium=14.f, roof=157.5f, parapet=162.6f;
constexpr Color cream{.969f,.923f,.853f}, sand{.891f,.815f,.729f}, reveal{.649f,.574f,.493f},
                soffit{.759f,.69f,.63f}, shadow{.459f,.402f,.358f}, room{.159f,.207f,.259f},
                smoke{.22f,.264f,.302f}, frame{.394f,.399f,.41f}, silver{.85f,.84f,.788f},
                rail{.719f,.778f,.789f}, zinc{.616f,.665f,.695f};

struct Plot {
    int64_t way;
    Vec3 centre;
    float width,depth,yaw;
    bool eastCrown;
};
constexpr Plot sites[]{
    {876258891,{-1551.53f,0,-346.13f},47.53f,32.07f,-.0218f,false},
    {876258905,{-1334.43f,0,-375.19f},46.33f,32.97f,-.3183f,true},
    {876258908,{-1248.14f,0,-411.31f},41.19f,32.51f,-.5256f,false},
    {876258909,{-1108.96f,0,-522.08f},47.40f,29.59f,-.2284f,true}
};

struct Fit {
    Vec3 origin;
    float yaw;
    Vec3 scale;
    Ring foot;
};

// Keep the surveyed kink on the plinth, but never let it bias the shaft's
// origin or select the short elevation as the sea front.
inline std::optional<Fit> fit(const Way& w,const Ring& ring) {
    auto site=std::find_if(std::begin(sites),std::end(sites),[&](auto& p){return p.way==w.id;});
    if (site==std::end(sites) || !w.closed || w.get("pearl")!="building" ||
        w.get("building")!="apartments" || buildingMinHeight(w)!=0 || buildingHeight(w)!=170 ||
        tagFloat(w,"building:levels",0)!=42 || (ring.size()!=4 && ring.size()!=5)) return {};

    Ring foot=Geo::cleanRing(ring);
    for (Vec3 p:foot) if (p.y!=0 || !std::isfinite(p.x+p.z)) return {};
    if (foot.size()<4) return {};
    auto start=site->centre-(right(site->yaw)*site->width-forward(site->yaw)*site->depth)*.5f;
    auto first=std::min_element(foot.begin(),foot.end(),[&](Vec3 a,Vec3 b){return length(a-start)<length(b-start);});
    std::rotate(foot.begin(),first,foot.end());
    Ring corners=foot;
    if (corners.size()==5) {
        // A genuine intermediate point must lie between both neighbours.
        for (size_t j=1;j<5;++j) {
            Vec3 a=foot[j-1],v=foot[(j+1)%5]-a;
            float t=dot(foot[j]-a,v)/std::max(.01f,dot(v,v));
            if (t>.015f && t<.985f && length(foot[j]-a-v*t)<.42f) {
                corners.erase(corners.begin()+j);
                break;
            }
        }
        if (corners.size()!=4) return {};
    }
    const auto& a=corners[0]; const auto& b=corners[1];
    const auto& c=corners[2]; const auto& d=corners[3];
    Vec3 centre=(a+b+c+d)*.25f, along=((c-b)+(d-a))*.5f, side=((b-a)+(c-d))*.5f;
    float x=length(along),z=length(side);
    if (length(centre-site->centre)>.8f || std::abs(x-site->width)>.65f ||
        std::abs(z-site->depth)>.65f || dot(unit(along),right(site->yaw))<.99985f ||
        dot(unit(side),-forward(site->yaw))<.99985f || std::abs(dot(unit(along),unit(side)))>.012f ||
        length((b-a)-(c-d))>.38f) return {};
    float yaw=std::atan2(along.z,along.x)+(site->eastCrown?pi:0.f);
    return Fit{centre,yaw,{x/46.f,1,z/32.f},std::move(foot)};
}

enum class Part { Wall, Slot, Vent, Sash, Deck, Bow };
enum class Detail { Close, Boulevard, Skyline };

// Profile from the small bowed end round the city side to the large bow.
// The second half of the slab reflects about Z. The opposite pair of towers
// turns the entire plan by pi, so the trellis always follows the small bow.
struct Edge {
    Vec3 a,b;
    Part part;
    int bays;
    float depth;
    Vec3 along() const {return unit(b-a);}
    Vec3 out() const {return cross(along(),up);}
    float span() const {return length(b-a);}
    Vec3 at(float x,float y,float d=0) const {return a+along()*x+up*y+out()*d;}
    Vec3 front(float t) const {
        float u=a.x<0?t:1-t;
        return a+(b-a)*t+out()*(depth-(part==Part::Bow?.96f*u*u:0.f));
    }
};

using Profile=std::vector<Edge>;
inline Profile profile(int level) {
    const bool small=level>=19, large=level>=30, pent=level==38;
    Profile p;
    Vec3 last{pent?-19.1f:small?-19.65f:-20.55f,0,0};
    auto to=[&](float x,float z,Part part=Part::Wall,int count=1,float depth=0) {
        Vec3 q{x,0,z};
        p.push_back({last,q,part,count,depth});
        last=q;
    };
    // Split balconies flank the narrow end only below the first shoulder.
    to(last.x,3.4f,Part::Bow,1,2.32f);
    to(small?-17.3f:-18.45f,3.4f);
    if (!small) {
        to(-18.45f,6.45f,Part::Deck,1,2.1f);
        to(-18.45f,8.6f,Part::Slot);
        to(-18.45f,11.4f);
        to(-16.0f,11.4f,Part::Slot);
        to(-16.0f,13.05f);
    } else {
        to(-17.3f,5.85f,Part::Slot);
        to(-17.3f,8.45f);
        to(-15.2f,8.45f);
        to(-15.2f,11.9f,Part::Slot);
        to(-13.35f,11.9f,Part::Slot);
        to(-13.35f,12.65f);
    }
    to(small?-12.4f:-13.45f,last.z,Part::Vent);
    to(-9.7f,last.z,Part::Sash);
    to(-5.05f,last.z,Part::Deck,1,1.52f);
    to(-5.05f,14.2f);
    to(6.8f,14.2f,Part::Deck,3,1.72f);
    to(6.8f,13.6f);
    if (large) {
        to(10.45f,13.6f,Part::Deck,1,1.58f);
        to(13.7f,13.6f,Part::Sash);
        to(13.7f,11.25f);
        to(16.f,11.25f,Part::Slot);
        to(16.f,8.3f,Part::Slot);
        to(18.05f,8.3f);
        to(18.05f,4.25f,Part::Slot);
    } else {
        to(10.65f,13.6f,Part::Sash);
        to(14.35f,13.6f,Part::Vent);
        to(17.55f,13.6f,Part::Slot);
        to(17.55f,8.6f,Part::Deck,1,3.1f);
        to(19.1f,8.6f);
        to(19.1f,4.25f,Part::Deck,1,1.55f);
    }
    to(pent?19.35f:large?19.95f:20.6f,4.25f);
    to(last.x,0,Part::Bow,1,2.32f);
    return p;
}

inline void wall(Geo& g,Vec3 a,Vec3 b,float y0,float y1,Color c,Material m=Stone) {
    g.quad(a+up*y0,b+up*y0,b+up*y1,a+up*y1,c,m);
}

// Four masonry margins, cut reveals and a real back plane. No backing
// sheet through any window. Keep each pane's shared first vertex for night.
inline void window(Geo& g,const Edge& e,float y,float h,float margin,float sill,float head,
                   Color plaster,Detail lod,bool tall=false) {
    float w=e.span(),l=margin,r=w-margin,b=y+sill,t=y+h-head;
    auto strip=[&](float a,float c,float low,float high,Color colour,Material mat=Stone,float d=0) {
        wall(g,e.at(a,0,d),e.at(c,0,d),low,high,colour,mat);
    };
    strip(0,w,y,b,plaster);
    strip(0,w,t,y+h,plaster);
    strip(0,l,b,t,plaster);
    strip(r,w,b,t,plaster);
    const float depth=lod==Detail::Skyline?0.f:tall?.225f:.178f;
    if (depth>0) {
        wall(g,e.at(l,0),e.at(l,0,-depth),b,t,reveal);
        wall(g,e.at(r,0,-depth),e.at(r,0),b,t,reveal);
        g.quad(e.at(l,b),e.at(r,b),e.at(r,b,-depth),e.at(l,b,-depth),sand,Stone);
        g.quad(e.at(l,t,-depth),e.at(r,t,-depth),e.at(r,t),e.at(l,t),shadow,Stone);
    }
    strip(l,r,b,t,tall?room:smoke,Glass,-depth);
    if (lod==Detail::Close) {
        int panes=tall?2:3;
        for (int k=1;k<panes;++k) {
            float x=l+(r-l)*k/panes;
            strip(x-.042f,x+.042f,b,t,frame,Metal,.053f-depth);
        }
        for (float y0=b+1.22f;y0<t-.1f;y0+=tall?pitch*.5f:pitch)
            strip(l,r,y0,y0+.075f,frame,Metal,.064f-depth);
    }
}

// A projecting slab and glass screen follow the same polygonal bow. At
// distance keep the leading edge, soffit and shadow behind the balustrade.
inline void balcony(Geo& g,const Edge& e,Detail lod) {
    const bool close=lod==Detail::Close, far=lod==Detail::Skyline, curve=e.part==Part::Bow;
    float w=e.span();
    // Lift the soffit clear of the podium and both exposed terrace roofs.
    constexpr float bottom=.065f;
    if (far) {
        // One bevel from the rear wall to the handrail replaces the
        // soffit, fascia and glass. It still joins the wall edge-on.
        wall(g,e.a,e.b,0,pitch,{.337f,.348f,.37f},Glass);
        Vec3 h=up*bottom,lip=up*1.18f;
        g.quad(e.a+h,e.b+h,e.front(1)+lip,e.front(0)+lip,cream,Stone);
        return;
    }
    for (int k=0;k<e.bays;++k) {
        Edge bay{e.at(w*k/e.bays,0),e.at(w*(k+1)/e.bays,0),Part::Deck,1,0};
        const Color c=k==1?smoke:room;
        if (close) window(g,bay,0,pitch,.52f,.365f,.59f,reveal,lod);
        else {
            // The doors are already back from the slab by 1.5 to 3 m.
            wall(g,bay.a,bay.at(.5f,0),0,pitch,reveal);
            wall(g,bay.at(.5f,0),bay.at(bay.span()-.5f,0),0,pitch-.6f,c,Glass);
            wall(g,bay.at(.5f,0),bay.at(bay.span()-.5f,0),pitch-.6f,pitch,shadow);
            wall(g,bay.at(bay.span()-.5f,0),bay.b,0,pitch,reveal);
        }
    }
    auto guard=[&](Vec3 a,Vec3 b) {
        // Even after the storey tint and linearisation, g stays above
        // Night.metal.h's .49 upper limit for occupied rooms.
        wall(g,a,b,.34f,1.34f,rail,Glass);
        wall(g,a,b,1.34f,1.44f,silver,Metal);
        if (close) {
            Vec3 axis=unit(b-a),outer=cross(axis,up);
            int n=std::max(1,int(std::round(length(b-a)/1.37f)));
            for (int k=0;k<n;++k) {
                Vec3 p=a+(b-a)*((k+.5f)/n)+outer*.036f;
                wall(g,p-axis*.043f,p+axis*.043f,.34f,1.35f,frame,Metal);
            }
            Vec3 l=a+up*1.44f,r=b+up*1.44f;
            g.quad(l+outer*.068f,r+outer*.068f,r-outer*.068f,l-outer*.068f,silver,Metal);
        }
    };
    int steps=curve?(close?5:3):1;
    for (int j=0;j<steps;++j) {
        float s=float(j)/steps,t=float(j+1)/steps;
        Vec3 a=e.front(s),b=e.front(t);
        Vec3 l=e.at(w*s,0),r=e.at(w*t,0);
        wall(g,a,b,bottom,.34f,cream);
        Vec3 h=up*bottom;
        g.quad(l+h,r+h,b+h,a+h,soffit,Stone);
        g.quad(a+up*.34f,b+up*.34f,r+up*.34f,l+up*.34f,sand,Stone);
        guard(a-e.out()*.115f,b-e.out()*.115f);
        if (close) wall(g,a+e.out()*.035f,b+e.out()*.035f,.095f,.169f,chalk);
    }
    for (bool end:{false,true}) {
        Vec3 rear=end?e.b:e.a;
        // No wall down the midline of the bow or between the two parts of
        // the L-shaped three-bed balcony. Their half decks join directly.
        if (rear.z==0 || (rear.z==8.6f && rear.x>0)) continue;
        Vec3 lip=e.front(end?1.f:0.f);
        Vec3 offset=e.along()*(end?-.047f:.047f);
        Vec3 a=(end?lip:rear)+offset,b=(end?rear:lip)+offset;
        wall(g,a,b,bottom,.34f,cream);
        guard(a,b);
    }
}

inline Geo reflected(Geo half) {
    Geo g;
    g.append(half.m,{},0,{1,1,-1});
    g.append(half.m);
    return g;
}

inline Geo storey(const Profile& edges,Detail lod) {
    Geo g;
    for (auto& e:edges) {
        switch (e.part) {
            case Part::Wall: case Part::Slot: break; // run uninterrupted over the stack
            case Part::Vent:
                if (lod!=Detail::Skyline) {
                    float x=e.span()*.45f;
                    wall(g,e.at(x-.192f,0,.068f),e.at(x+.192f,0,.068f),1.53f,1.94f,frame,Metal);
                }
                break;
            case Part::Sash:
                if (lod==Detail::Skyline) {
                    wall(g,e.a,e.b,0,pitch,cream);
                    wall(g,e.at(.55f,0,.16f),e.at(e.span()-.55f,0,.16f),1.28f,2.95f,smoke,Glass);
                } else window(g,e,0,pitch,.63f,1.26f,1.15f,cream,lod);
                break;
            case Part::Bow: case Part::Deck: balcony(g,e,lod); break;
        }
    }
    return reflected(std::move(g));
}

inline Ring outline(const Profile& edges) {
    Ring r;
    for (auto& e:edges) r.push_back(e.a);
    r.push_back(edges.back().b);
    for (size_t j=edges.size()-1;j>0;--j) r.push_back({r[j].x,0,-r[j].z});
    return r;
}

// Solid piers and three-floor slot windows continue through successive
// decks. The last section of each pier finishes at the transfer terrace.
inline Geo shaft(const Profile& edges,int rows,Detail lod) {
    Geo half;
    float top=rows*pitch;
    for (const Edge& e:edges) {
        if (e.part==Part::Wall || e.part==Part::Vent)
            wall(half,e.a,e.b,0,top,e.part==Part::Vent?cream:sand);
        if (e.part==Part::Slot) {
            float margin=e.span()*.207f;
            Vec3 a=e.at(margin,0),b=e.at(e.span()-margin,0);
            if (lod==Detail::Skyline) {
                wall(half,e.a,a,0,top,cream);
                wall(half,b,e.b,0,top,cream);
                wall(half,a,b,0,.72f,cream);
            }
            for (int i=0;i<rows;) {
                // 19 and 20 are the two transition levels below 21.
                int n=rows==11 && !i?2:std::min(3,rows-i);
                if (lod==Detail::Skyline) {
                    wall(half,a,b,i*pitch+.72f,(i+n)*pitch-.81f,room,Glass);
                    wall(half,a,b,(i+n)*pitch-.81f,(i+n)*pitch+(i+n<rows?.72f:0),cream);
                } else window(half,e,i*pitch,n*pitch,margin,.72f,.81f,cream,lod,true);
                i+=n;
            }
        }
        auto blade=[&](float a,float b,float depth,bool outer) {
            wall(half,e.at(a,0,depth),e.at(b,0,depth),0,top,outer?cream:sand);
            if (!outer && lod==Detail::Skyline) return;
            wall(half,e.at(a,0),e.at(a,0,depth),0,top,reveal);
            wall(half,e.at(b,0,depth),e.at(b,0),0,top,reveal);
            half.quad(e.at(a,top,depth),e.at(b,top,depth),e.at(b,top),e.at(a,top),sand,Stone);
        };
        if (e.part==Part::Bow) {
            // Q_1292 and Q_4818 show cream fins dividing the bow from
            // the square returns. Leave the centre of the curve open.
            float x=e.a.x<0?e.span()-.31f:0.f;
            blade(x,x+.31f,1.22f,true);
        } else if (e.part==Part::Deck && e.bays>1) {
            for (int j=0;j<=e.bays;++j) {
                bool outer=j==0 || j==e.bays;
                float x=j*e.span()/e.bays;
                float a=std::max(0.f,x-.211f), b=std::min(e.span(),x+.211f);
                blade(a,b,outer?e.depth-.19f:.45f,outer);
            }
        }
    }
    Geo g=reflected(std::move(half));
    roofSlab(g,outline(edges),top,sand,Stone);
    return g;
}

// The three mapped plinth levels and the slightly dog-legged fifth edge
// stay in world coordinates. Glazing and jambs sit inside the footprint.
inline Geo lobby(Detail lod) {
    Geo g;
    const Edge wallBay{{-3,0,0},{3,0,0},Part::Wall,1,0};
    if (lod==Detail::Skyline) {
        wall(g,wallBay.a,wallBay.b,.42f,podium-.62f,sand);
        wall(g,wallBay.at(.66f,0,.14f),wallBay.at(5.34f,0,.14f),.51f,4.73f,smoke,Glass);
    } else {
        window(g,wallBay,.42f,4.96f,.62f,.08f,.56f,sand,lod);
        window(g,wallBay,5.38f,3.91f,1.08f,.89f,1.03f,cream,lod);
        window(g,wallBay,9.29f,4.09f,.81f,.79f,.79f,cream,lod);
        if (lod==Detail::Close) {
            g.box({0,5.34f,0},{5.99f,.22f,.31f},cream,Stone);
            g.box({0,3.48f,-.068f},{4.78f,.17f,.123f},zinc,Metal);
        }
    }
    return g;
}

// The penthouse exchanges the outside flats for larger rooms. A bowed
// clerestory continues each end, below a heavy curved coping.
inline Geo penthouse(Detail lod) {
    Profile plan=profile(38);
    bool far=lod==Detail::Skyline;
    Geo half;
    for (const auto& e:plan) {
        if (e.part==Part::Bow) {
            int n=far?2:5;
            for (int i=0;i<n;++i) {
                float s=float(i)/n,t=float(i+1)/n;
                Vec3 a=e.front(s), b=e.front(t), l=e.at(e.span()*s,0), r=e.at(e.span()*t,0);
                wall(half,a,b,.065f,.54f,cream);
                wall(half,a,b,.54f,pitch-.45f,room,Glass);
                wall(half,a,b,pitch-.45f,pitch,cream);
                Vec3 h=up*.065f;
                half.quad(l+h,r+h,b+h,a+h,soffit,Stone);
                half.quad(a+up*pitch,b+up*pitch,r+up*pitch,l+up*pitch,cream,Stone);
                if (!far) wall(half,a+e.out()*.06f,a+(b-a)*.105f+e.out()*.06f,.54f,pitch-.45f,frame,Metal);
            }
            Vec3 lip=e.front(e.a.x<0?1:0),back=e.a.x<0?e.b:e.a;
            if (e.a.x>0) std::swap(lip,back);
            wall(half,lip,back,0,pitch,cream);
        } else if (e.part==Part::Deck || e.part==Part::Sash || e.part==Part::Slot) {
            if (far) {
                wall(half,e.a,e.b,0,pitch,cream);
                wall(half,e.at(.7f,0,.15f),e.at(e.span()-.7f,0,.15f),.75f,pitch-.87f,smoke,Glass);
                continue;
            }
            for (int i=0;i<e.bays;++i) {
                float w=e.span()/e.bays;
                Edge opening{e.at(w*i,0),e.at(w*(i+1),0),Part::Sash,1,0};
                window(half,opening,0,pitch,w*.19f,.75f,.87f,cream,lod);
            }
        } else wall(half,e.a,e.b,0,pitch,cream);
    }
    Geo g=reflected(std::move(half));
    roofSlab(g,outline(plan),pitch,sand,Stone);
    return g;
}

// Stagger the roof volumes and leave sky between the spokes, the handrail
// hoops and the diagonal trusses. Nothing opaque fills the oval drum.
inline Geo crown(bool far) {
    Geo g=penthouse(far?Detail::Skyline:Detail::Boulevard);
    auto attic=[&](float x0,float x1,float z,float h) {
        Ring r{{x0,0,z},{x1,0,z},{x1,0,-z},{x0,0,-z}};
        g.prism(r,{},pitch,h-roof,cream,Stone);
    };
    attic(-16.8f,-14.21f,8.32f,161.9f);
    attic(-14.24f,-4.65f,11.81f,parapet);
    attic(-4.69f,7.f,13.72f,161.18f);
    attic(6.96f,13.55f,11.f,159.93f);
    attic(13.51f,16.1f,8.f,159.1f);
    if (!far) {
        for (float sign:{-1.f,1.f}) {
            for (int j=0;j<7;++j)
                g.box({-4.44f+j*1.75f,pitch+1.09f,sign*14.68f},{.34f,.39f,2.58f},cream,Stone);
            g.box({.81f,pitch+.88f,sign*15.51f},{10.98f,.256f,.255f},sand,Stone);
        }
    }
    // The high wing carries a small plant room inside the wreath.
    float low=pitch+parapet-roof,high=pitch+170-roof;
    g.box({-9.65f,low+1.47f,0},{8.4f,3.02f,6.75f},frame,Metal);
    int n=far?12:24;
    auto point=[&](float k,float y) {
        float a=-2*pi*k/n;
        return Vec3{-9.7f+8.21f*std::cos(a),y,6.9f*std::sin(a)};
    };
    Ring rim;
    for (int j=0;j<n;++j) {
        Vec3 a=point(j,low-.13f), b=point(j+1,low-.13f), tip=point(j+.5f,high-.26f);
        rim.push_back(a);
        wall(g,a,b,high-a.y-.54f,high-a.y,zinc,Metal);
        wall(g,a,b,.27f,.56f,zinc,Metal);
        if (!far) {
            wall(g,a,b,3.34f,3.62f,zinc,Metal);
            wall(g,a,b,5.21f,5.42f,zinc,Metal);
        }
        // Flat webs are double-sided in the renderer. The near flanges
        // have a real return so the structure holds edge-on as well.
        Vec3 tangent=unit(b-a)*(far?.265f:.177f);
        for (auto foot:{a,b}) {
            g.quad(foot-tangent,foot+tangent,tip+tangent,tip-tangent,silver,Metal);
            if (!far) {
                Vec3 step=cross(unit(tangent),up)*.22f;
                g.quad(foot-tangent,tip-tangent,tip-tangent-step,foot-tangent-step,frame,Metal);
            }
        }
    }
    g.prism(rim,{},low-.38f,.52f,sand,Stone,true,true);
    return g;
}

// The city face alone carries the small fan or the two lines of lettering.
// Use the same untextured, mitred strokes as the other district furniture.
inline Geo badge(bool name) {
    Geo g;
    constexpr Color ink{.163f,.178f,.217f};
    auto draw=[&](float x,float y,std::initializer_list<GeoPt> path) {
        marsa::furniture::stroke(g,{x,y,0},.184f,ink,path);
    };
    if (name) {
        auto a=[&](float x,float y) {
            draw(x,y,{{0,0},{.255f,1},{.505f,1},{.76f,0}});
            draw(x,y,{{.127f,.336f},{.63f,.336f}});
        };
        auto b=[&](float x,float y) {
            draw(x,y,{{0,0},{0,1},{.465f,1},{.662f,.857f},{.662f,.64f},{.48f,.52f},{.085f,.52f}});
            draw(x,y,{{.41f,.52f},{.694f,.383f},{.694f,.163f},{.506f,0},{-.079f,0}});
        };
        a(0,1.32f); b(1.15f,1.32f);
        draw(2.28f,1.32f,{{0,0},{0,1},{.458f,1},{.659f,.84f},{.659f,.627f},{.483f,.49f},{.072f,.49f}});
        draw(2.28f,1.32f,{{.33f,.49f},{.706f,0}});
        a(3.33f,1.32f);
        draw(4.45f,1.32f,{{.58f,1},{.58f,.18f},{.42f,0},{.147f,0},{0,.18f}});
        b(0,0); a(1.08f,0);
        draw(2.12f,0,{{0,1},{.36f,.488f},{.71f,1}});
        draw(2.12f,0,{{.36f,.49f},{.36f,0}});
        g.transform({},{-4.f,.61f,0},0,0,0,{1.55f,1.64f,1});
    } else {
        draw(0,0,{{-2.55f,0},{-1.451f,.66f},{0,.95f},{1.451f,.66f},{2.55f,0},{-2.55f,0}});
        for (float s:{-1.f,1.f})
            draw(0,0,{{0,0},{s*.35f,.84f},{s*.96f,1.32f},{s*1.56f,1.54f},{s*1.28f,.74f},
                      {s*.83f,0},{s*.77f,.91f},{0,2.06f}});
        g.transform({},{0,.72f,0},0,0,0,{1.55f,1.64f,1});
    }
    return g;
}

struct Stack { int level,rows; };
constexpr Stack stacks[]{{4,15},{19,11},{30,8}};

struct Kit {
    using Three=std::array<uint32_t,3>;
    using Pair=std::array<uint32_t,2>;
    Scene& scene;
    Three (*store3)(Scene&,std::array<Geo,3>);
    Pair (*store2)(Scene&,std::array<Geo,2>);
    Three base{},floors[3]{};
    Pair shafts[3]{},top{};
    std::optional<uint32_t> lettering[2]{};
    bool ready=false;

    void prepare() {
        if (ready) return;
        base=store3(scene,{lobby(Detail::Close),lobby(Detail::Boulevard),lobby(Detail::Skyline)});
        for (size_t i=0;i<std::size(stacks);++i) {
            const auto [level,n]=stacks[i];
            auto p=profile(level);
            floors[i]=store3(scene,{storey(p,Detail::Close),storey(p,Detail::Boulevard),storey(p,Detail::Skyline)});
            shafts[i]=store2(scene,{shaft(p,n,Detail::Close),shaft(p,n,Detail::Skyline)});
        }
        top=store2(scene,{crown(false),crown(true)});
        ready=true;
    }

    bool build(const Way& w,const Ring& ring) {
        auto site=fit(w,ring);
        if (!site) return false;
        prepare();
        const auto& [origin,yaw,scale,foot]=*site;
        constexpr Color white{1,1,1};
        Geo g;
        g.walls(foot,-.25f,.42f,reveal,Stone);
        g.walls(foot,podium-.62f,podium,cream,Stone);
        roofSlab(g,foot,podium,sand,Stone);
        scene.objects.push_back({g.finish(scene),{},0,{1,1,1},white,0,16000});
        for (size_t i=0;i<foot.size();++i) {
            Vec3 a=foot[i],d=foot[(i+1)%foot.size()]-a;
            int n=std::max(1,int(std::round(length(d)/6.f)));
            float angle=std::atan2(d.z,d.x);
            constexpr float ranges[]{0,128,465,16000};
            for (int j=0;j<n;++j) for (size_t k=0;k<base.size();++k)
                scene.objects.push_back({base[k],a+d*((j+.5f)/n),angle,{length(d)/(6*n),1,1},
                                         white,ranges[k],ranges[k+1]});
        }
        auto place=[&](uint32_t mesh,float y,float from,float to,Color tint={1,1,1}) {
            scene.objects.push_back({mesh,origin+up*y,yaw,scale,tint,from,to});
        };
        for (size_t i=0;i<std::size(stacks);++i) {
            const auto [level,n]=stacks[i];
            float bottom=podium+(level-4)*pitch;
            place(shafts[i][0],bottom,0,517);
            place(shafts[i][1],bottom,517,16000);
            constexpr float cuts[]{0,168,682,16000};
            for (int j=0;j<n;++j) {
                float tone=1.f-.009f*((level+j*3+w.id)%5);
                for (size_t k=0;k<floors[i].size();++k)
                    place(floors[i][k],bottom+j*pitch,cuts[k],cuts[k+1],{tone,tone,tone});
            }
        }
        place(top[0],roof-pitch,0,725);
        place(top[1],roof-pitch,725,16000);
        bool name=w.id==876258891 || w.id==876258909;
        auto& sign=lettering[name];
        if (!sign) sign=badge(name).finish(scene);
        bool east=w.id==876258905 || w.id==876258909;
        float city=yaw-(east?pi:0.f);
        Vec3 at=origin-right(yaw)*(9.45f*scale.x)-forward(city)*(11.94f*scale.z);
        scene.objects.push_back({*sign,at+up*roof,city,scale,white,0,725});
        return true;
    }
};

} // namespace pearl::districts::abrajbay
