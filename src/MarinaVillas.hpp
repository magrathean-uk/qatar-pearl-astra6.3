#pragma once
// Three surveyed compounds beyond Marina Drive. Private to Landmarks.cpp.
// Coordinates and evidence limits in docs/MarinaVillas.md. All plans use x,z metres.
#include "LandmarksKit.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include <string_view>

namespace pearl::landmarks::marinavillas {
constexpr Vec3 at(float x,float z,float y=0) { return {x,y,z}; }
using Ring=std::vector<Vec3>;

// Clockwise convex lot limits from the registered plan, used only for clearance.
// Clip the whole segment against each expanded half-plane, including long ways
// with both end points outside the peninsula.
inline bool crosses(const Ring& lot,Vec3 a,Vec3 b,float margin) {
    float lo=0,hi=1;
    for(size_t i=0;i<lot.size();++i) {
        Vec3 p=lot[i],edge=lot[(i+1)%lot.size()]-p;
        Vec3 n{-edge.z,0,edge.x};
        float u=dot(n,a-p)+margin*length(n),v=dot(n,b-p)+margin*length(n);
        if(u<0 && v<0) return false;
        if(u<0) lo=std::max(lo,u/(u-v));
        if(v<0) hi=std::min(hi,u/(u-v));
        if(hi<lo) return false;
    }
    return true;
}

inline bool registered(const MapData& map) {
    const Way *loop=nullptr,*circle=nullptr,*shore=nullptr;
    for(const Way& w:map.ways) {
        if(w.id==1035752408) loop=&w;
        if(w.id==1320148234) circle=&w;
        if(w.id==13 && w.get("pearl")=="land") shore=&w;
    }
    auto residential=[](const Way* w) {
        return w && w->get("pearl")=="road" && w->get("highway")=="residential" &&
            w->get("access")=="private" && isDrivable(*w) && !isBridge(*w) && !isTunnel(*w);
    };
    if(!residential(loop) || !residential(circle) || !shore || !shore->closed ||
       loop->closed || !circle->closed || circle->pts.size()!=20 || !isOneway(*circle) ||
       isOneway(*loop) || std::abs(roadWidth(*loop)-6.2f)>.1f ||
       std::abs(surveyedRoadWidth(*loop)-6.2f)>.1f) return false;
    constexpr Vec3 trace[]{
        at(-115.84f,-1141.23f),at(-117.08f,-1148.77f),at(-118.63f,-1165.96f),at(-116.85f,-1197.63f),
        at(-116.55f,-1225.15f),at(-115.41f,-1230.73f),at(-113.04f,-1236.13f),at(-109.74f,-1239.13f),
        at(-103.97f,-1242.61f),at(-97.30f,-1244.51f),at(-89.66f,-1244.51f),at(-83.46f,-1241.35f),
        at(-78.21f,-1235.01f),at(-75.02f,-1226.16f),at(-72.47f,-1213.39f),at(-70.63f,-1194.25f),
        at(-71.50f,-1168.30f),at(-73.01f,-1143.40f),at(-74.64f,-1137.15f),at(-76.93f,-1132.72f),
        at(-80.23f,-1129.64f),at(-84.29f,-1127.28f),at(-87.41f,-1127.04f),at(-109.58f,-1132.83f)
    };
    if(loop->pts.size()!=std::size(trace)) return false;
    for(size_t i=0;i<std::size(trace);++i)
        if(!(length(loop->pts[i]-trace[i])<.85f)) return false;
    // Both ends must meet distinct nodes on the same ordered, one-way ring.
    constexpr Vec3 hub=at(-115.55f,-1134.85f);
    bool start=false,end=false;
    Vec3 previous=circle->pts.back();
    for(Vec3 p:circle->pts) {
        if(!(std::abs(length(p-hub)-6.37f)<.65f) || length(p-previous)>3 ||
           cross(previous-hub,p-hub).y<=0) return false;
        start|=length(p-loop->pts.front())<.05f;
        end|=length(p-loop->pts.back())<.05f;
        previous=p;
    }
    if(!start || !end) return false;
    const Ring lots[]{
        {at(-172.4f,-1198.62f),at(-169.47f,-1226.51f),at(-162.16f,-1255.75f),at(-149.25f,-1258.43f),
         at(-130.24f,-1243.68f),at(-125.61f,-1232.14f),at(-128.30f,-1184.40f)},
        {at(-67.63f,-1230),at(-31.08f,-1229.73f),at(-20.84f,-1218.2f),at(-13.78f,-1198.35f),at(-62.51f,-1200.23f)},
        {at(-62.75f,-1198.08f),at(-14.26f,-1197.54f),at(-15.73f,-1139.07f),at(-65.92f,-1145.24f)}
    };
    for(const Ring& lot:lots)
        if(!pointInRing(shore->pts,lot[0].x,lot[0].z)) return false;
    for(const Way& w:map.ways) {
        const auto kind=w.get("pearl");
        const bool road=kind=="road",built=kind=="building" || kind=="buildingpart";
        if(&w!=shore && !road && !built) continue;
        if(w.pts.empty()) return false;
        const float margin=road ? std::max(roadHalfWidth(w),.5f*surveyedRoadWidth(w))+2.f : .30f;
        if(!std::isfinite(margin)) return false;
        Vec3 a=w.closed ? w.pts.back() : w.pts.front();
        for(Vec3 b:w.pts) {
            if(!std::isfinite(b.x+b.y+b.z)) return false;
            if(std::max(a.x,b.x)>=-173-margin && std::min(a.x,b.x)<=-13+margin &&
               std::max(a.z,b.z)>=-1259-margin && std::min(a.z,b.z)<=-1139+margin)
                for(const Ring& lot:lots) if(crosses(lot,a,b,margin)) return false;
            a=b;
        }
        if(built && w.closed) for(const Ring& lot:lots)
            if(pointInRing(w.pts,lot[0].x,lot[0].z)) return false;
    }
    return true;
}

constexpr Color chalk{.962f,.943f,.898f},limestone{.904f,.855f,.769f},cream{.948f,.914f,.836f},
    bronze{.295f,.218f,.155f},edge{.534f,.405f,.270f},cedar{.45f,.293f,.184f},
    tinted{.157f,.244f,.258f},shade{.349f,.306f,.255f},deck{.797f,.759f,.68f};
constexpr float change=425,limit=2100;

// Fine parts are additive and shared across houses. Unit-width joinery faces
// +z, anchored at the bottom centre of the recess. No opaque back plates.
struct Joinery {
    uint32_t sash,screen,rail,shutter,entry,lantern,plant,rooflight;
    explicit Joinery(Scene& s) {
        Geo g;
        auto bar=[&](float x,float y,float z,float w,float h,float d,Color c=bronze) {
            g.box({x,y,z},{w,h,d},c,Metal);
        };
        for(float x:{-.487f,.487f}) bar(x,.5f,.034f,.026f,1,.066f);
        for(float y:{.015f,.985f}) bar(0,y,.032f,.95f,.03f,.061f);
        bar(0,.5f,.044f,.019f,.945f,.083f);
        bar(0,.786f,.034f,.954f,.018f,.058f,edge);
        sash=g.finish(s);
        for(int i=-5;i<=5;++i)
            g.box({i*.088f,.5f,.125f},{.032f,.978f,.142f},i%3 ? bronze : edge,Metal,.24f);
        for(float y:{.027f,.973f}) bar(0,y,.029f,.996f,.054f,.054f);
        screen=g.finish(s);
        for(int i=-10;i<=10;++i) bar(i*.048f,.523f,0,.006f,.997f,.03f);
        for(float y:{.066f,1.012f}) bar(0,y,0,1,.044f,.057f,edge);
        for(float x:{-.487f,0.f,.487f}) bar(x,.51f,-.027f,.013f,1.032f,.052f);
        rail=g.finish(s);
        for(int i=0;i<13;++i) bar(0,(i+.5f)/13,.023f,.995f,.008f,.042f);
        for(float x:{-.49f,0.f,.49f}) bar(x,.5f,.036f,.014f,.999f,.063f);
        shutter=g.finish(s);
        for(int i=-6;i<=6;++i) bar(i*.070f,.495f,.024f,.005f,.958f,.044f);
        for(float x:{-.055f,.055f}) {
            bar(x,.45f,.122f,.017f,.37f,.052f,edge);
            for(float y:{.29f,.61f}) bar(x,y,.063f,.012f,.016f,.117f);
        }
        entry=g.finish(s);
        bar(0,0,.046f,.208f,.635f,.123f);
        for(float y:{-.289f,.289f}) bar(0,y,.12f,.229f,.062f,.095f,edge);
        panel(g,0,-.258f,.125f,.126f,.516f,{.844f,.697f,.461f},Lamp);
        lantern=g.finish(s);
        // Paired ventilation cowls on a curb behind the roof parapet.
        g.box({0,.32f,0},{2.64f,.66f,1.32f},deck,Metal);
        for(float x:{-.64f,.64f}) {
            g.box({x,.68f,0},{1.07f,.082f,1.06f},shade,Metal);
            for(int i=-4;i<=4;++i) bar(x,.741f,i*.109f,.988f,.061f,.048f,limestone);
        }
        plant=g.finish(s);
        // Narrow standing seams over the glazed stair lights. Keep glass
        // horizontal so Night does not count a rooflight as another room.
        g.box({0,.112f,0},{3.36f,.24f,2.34f},limestone,Stone);
        g.quad({-1.59f,.24f,1.08f},{1.59f,.24f,1.08f},{1.59f,.24f,-1.08f},{-1.59f,.24f,-1.08f},
               tinted,Glass);
        for(float z:{-1.08f,1.08f}) bar(0,.254f,z,3.28f,.094f,.09f);
        for(int i=-2;i<=2;++i) bar(i*.79f,.27f,0,.067f,.097f,2.16f,edge);
        rooflight=g.finish(s);
    }
};

// A plan runs counterclockwise as seen from above. Each elevation reads
// left to right from outdoors. Empty strings are continuous masonry.
struct Side {
    float x,z;
    std::string_view ground={},upper={};
};
struct House {
    Scene& scene;
    const Joinery& kit;
    bool detail;
    Geo g;

    void contact(Vec3 a,Vec3 b,float height) {
        if(detail) scene.barriers.push_back({a+up*height,b+up*height,-.08f,-.08f});
    }
    void post(Vec3 p,Vec3 axis,float w,float d,float y,float top,Color c) {
        Vec3 u=axis*(w*.5f),v=cross(axis,up)*(d*.5f);
        g.boxAxes(p+up*((top+y)*.5f),axis,up,cross(axis,up),{w*.5f,(top-y)*.5f,d*.5f},c,Stone);
        if(y>0) return;
        contact(p-u-v,p-u+v,top); contact(p-u+v,p+u+v,top);
        contact(p+u+v,p+u-v,top); contact(p+u-v,p-u-v,top);
    }
    void fitting(uint32_t id,Vec3 p,Vec3 axis,float w=1,float h=1,float range=170) {
        if(detail) put(scene,id,p,angle(axis),range,{w,h,1});
    }
    // Cut apertures from the wall itself. Four returns meet the glass at
    // the back plane. Keep full-depth loggias in both distance bands.
    void row(Vec3 a,Vec3 b,float y,float top,std::string_view bays,Color finish) {
        float span=length(b-a);
        Vec3 x=unit(b-a),out=cross(x,up);
        auto face=[&](float l,float r,float low,float high) {
            if(r-l<.001f || high-low<.001f) return;
            if(detail && low<0) {
                float plinth=std::min(.265f,high);
                g.quad(a+x*l+up*low,a+x*r+up*low,a+x*r+up*plinth,a+x*l+up*plinth,deck,Stone);
                low=plinth;
            }
            if(high-low>.001f)
                g.quad(a+x*l+up*low,a+x*r+up*low,a+x*r+up*high,a+x*l+up*high,finish,Stucco);
        };
        float pitch=span/std::max<size_t>(1,bays.size()),last=0;
        Vec3 solid=a;
        for(size_t i=0;i<bays.size();++i) {
            char type=bays[i];
            if(type=='.') continue;
            float mid=(i+.5f)*pitch,w=.58f*pitch,sill=.87f,head=.79f,recess=.34f;
            switch(type) {
                case 's': w=std::min(.92f,.49f*pitch); sill=(top-y-w)*.54f; head=top-y-w-sill; break;
                case 't': w=std::min(1.38f,.49f*pitch); sill=.61f; head=.69f; break;
                case 'f': w=.67f*pitch; sill=.32f; head=.54f; recess=.51f; break;
                case 'l': w=.81f*pitch; sill=.16f; head=.53f; recess=1.62f; break;
                case 'd': w=std::min(2.8f,.72f*pitch); sill=.15f; head=.68f; recess=.57f; break;
                case 'g': w=std::min(7.4f,.84f*pitch); sill=.10f; head=1.14f; recess=.24f; break;
            }
            float l=mid-w*.5f,r=mid+w*.5f,low=y+sill,high=top-head;
            face(last,l,y,top);
            face(l,r,y,low); face(l,r,high,top);
            last=r;
            Vec3 A=a+x*l+up*low,B=a+x*r+up*low,C=a+x*r+up*high,D=a+x*l+up*high;
            bool inset=detail || type=='l';
            Vec3 back=out*(inset ? -recess : 0);
            // Drive-over sills expose the jambs and the actual recessed
            // door or pane. Higher sills stop the car at the wall face.
            if(y<=0 && low<.25f) {
                Vec3 left=a+x*l,right=a+x*r;
                contact(solid,left,top);
                contact(left,left+back,high);
                contact(left+back,right+back,high);
                contact(right+back,right,high);
                solid=right;
            }
            if(inset) {
                Color cheek=type=='l' ? shade*1.41f : limestone*.79f;
                g.quad(A,B,B+back,A+back,deck,Stone);
                g.quad(B,C,C+back,B+back,cheek,Stone);
                g.quad(C,D,D+back,C+back,shade,Stone);
                g.quad(D,A,A+back,D+back,cheek,Stone);
            }
            float h=high-low;
            Vec3 p=(A+B)*.5f+back;
            if(type=='g' || type=='d') {
                g.quad(A+back,B+back,C+back,D+back,type=='g' ? cedar : cedar*.76f,Wood);
                fitting(type=='g' ? kit.shutter : kit.entry,p,x,w,h);
                for(float side:{-1.f,1.f})
                    fitting(kit.lantern,a+x*(mid+side*(w*.5f+.28f))+up*2.04f,x);
            } else {
                int panes=w>5 ? 3 : w>2.55f ? 2 : 1;
                for(int j=0;j<panes;++j) {
                    Vec3 left=A+back+x*(j*w/panes),right=A+back+x*((j+1)*w/panes);
                    if(detail && type!='s' && type!='f' && (i+j+int(y))%3==0) {
                        float u=((i+j)%2)*.5f;
                        g.quadUV(left,right,right+up*h,left+up*h,{.928f,.91f,.868f},Facade,
                                 u+.006f,.494f,u+.494f,.006f);
                    } else g.quad(left,right,right+up*h,left+up*h,tinted,Glass);
                    fitting(kit.sash,(left+right)*.5f,x,.996f*w/panes,h*.996f);
                }
                if(type=='f') fitting(kit.screen,p+out*.25f,x,w,h,245);
                if(type=='l' && y>0) fitting(kit.rail,(A+B)*.5f-out*.195f,x,w,1,255);
                if(detail && (type=='w' || type=='t'))
                    g.boxAxes((A+B)*.5f-up*.045f+out*.035f,x,up,out,{w*.5f+.085f,.051f,.082f},
                              limestone,Stone);
            }
        }
        face(last,span,y,top);
        if(y<=0) contact(solid,b,top);
    }

    // Mitre the whole profile, including the re-entrant corners. Each
    // successive strip starts on the previous edge, with no stacked caps.
    static Ring offset(const Ring& line,bool loop) {
        Ring dirs;
        for(size_t i=0,n=line.size();i<n;++i) {
            Vec3 a=cross(unit(line[i]-line[(i+n-1)%n]),up);
            Vec3 b=cross(unit(line[(i+1)%n]-line[i]),up);
            if(!loop && i==0) a=b;
            if(!loop && i+1==n) b=a;
            dirs.push_back((a+b)/(1+dot(a,b)));
        }
        return dirs;
    }
    void roof(const Ring& ring,float y,float parapet) {
        Ring dirs=offset(ring,true),last=ring;
        for(Vec3& p:last) p.y=y;
        auto course=[&](float d,float h,Color c,Material m) {
            Ring next;
            for(size_t i=0;i<ring.size();++i) next.push_back(ring[i]+dirs[i]*d+up*(y+h));
            for(size_t i=0;i<ring.size();++i) {
                size_t j=(i+1)%ring.size();
                g.quad(last[i],last[j],next[j],next[i],c,m);
            }
            last=std::move(next);
        };
        if(detail) {
            course(.125f,0,shade,Stone);
            course(.125f,.095f,edge,Metal);
            course(.19f,.095f,limestone,Stone);
            course(.19f,.315f,chalk,Stone);
            course(.025f,.315f,limestone,Stone);
            course(.025f,parapet-.105f,cream,Stucco);
            course(.085f,parapet-.105f,shade,Metal);
            course(.085f,parapet,chalk,Stone);
        } else course(.085f,parapet,cream,Stucco);
        course(-.30f,parapet,chalk,Stone);
        course(-.30f,.15f,limestone,Stucco);
        g.polygon(last,deck,Tile);
    }
    // A single closed shell per height step. A dash omits the common wall
    // where two ground floors communicate under a change of roof level.
    void volume(std::initializer_list<Side> plan,float base,float middle,float eave,
                float parapet,Color finish) {
        Ring ring;
        for(auto s:plan) ring.push_back(at(s.x,s.z));
        size_t i=0;
        for(auto s:plan) {
            Vec3 a=ring[i],b=ring[(i+1)%ring.size()];
            if(s.ground!="-") row(a,b,base,middle>0 ? middle : eave,s.ground,finish);
            if(middle>0) row(a,b,middle,eave,s.upper,finish);
            ++i;
        }
        roof(ring,eave,parapet);
    }

    // A flush pedestrian door in the first run of each wall. This is a
    // closed leaf alongside the open car entrance, never across the cut.
    void wicket(Vec3 p,Vec3 x) {
        Vec3 n=cross(x,up);
        for(float side:{-1.f,1.f}) {
            Vec3 pillar=p+x*(side*1.07f);
            post(pillar,x,.48f,.53f,-.08f,2.37f,limestone);
            fitting(kit.lantern,pillar+up*1.63f+n*.262f,x);
        }
        g.boxAxes(p+up*2.356f,x,up,n,{1.4f,.118f,.325f},chalk,Stone);
        g.boxAxes(p+up*2.184f,x,up,n,{.85f,.082f,.186f},bronze,Metal);
        g.boxAxes(p+up*1.045f,x,up,n,{.845f,1.075f,.109f},cedar,Wood);
        fitting(kit.entry,p+n*.109f,x,1.64f,2.1f);
        for(float side:{-1.f,1.f})
            contact(p+n*(side*.109f)-x*.83f,p+n*(side*.109f)+x*.83f,2.12f);
    }

    // Continuous wall ribbon, including the back of the wall and both cut
    // ends. The ends on each side of a drive are separate contact faces.
    void wall(const Ring& path,float height,Color stone,float walk) {
        Ring dirs=offset(path,false);
        auto pt=[&](size_t i,float side,float y) {return path[i]+dirs[i]*(.17f*side)+up*y;};
        Vec3 x=unit(path[1]-path[0]),p=path[0]+x*walk;
        wicket(p,x);
        for(size_t i=1;i<path.size();++i) {
            for(float side:{-1.f,1.f}) {
                size_t a=side>0 ? i-1 : i,b=side>0 ? i : i-1;
                Vec3 A=pt(a,side,0),B=pt(b,side,0);
                auto section=[&](Vec3 start,Vec3 end) {
                    contact(start,end,height);
                    auto band=[&](float lo,float hi,Color c,Material m) {
                        g.quad(start+up*lo,end+up*lo,end+up*hi,start+up*hi,c,m);
                    };
                    if(detail) {
                        band(-.08f,.235f,deck,Stone);
                        band(.235f,height-.155f,stone,Stucco);
                        band(height-.155f,height-.12f,edge,Metal);
                        band(height-.12f,height,chalk,Stone);
                    } else band(-.08f,height,stone,Stucco);
                };
                if(i==1) {
                    Vec3 c=p+cross(x,up)*(.17f*side);
                    section(A,c-x*(side*1.29f));
                    section(c+x*(side*1.29f),B);
                } else section(A,B);
            }
            Vec3 a=pt(i-1,1,height),b=pt(i,1,height),c=pt(i,-1,height),d=pt(i-1,-1,height);
            if(i==1) {
                Vec3 centre=p+up*height,n=cross(x,up)*.17f;
                g.quad(a,centre-x*1.29f+n,centre-x*1.29f-n,d,limestone,Stone);
                g.quad(centre+x*1.29f+n,b,c,centre+x*1.29f-n,limestone,Stone);
            } else g.quad(a,b,c,d,limestone,Stone);
            if(detail) {
                Vec3 d=path[i]-path[i-1],u=unit(d);
                int count=int(length(d)/5.25f);
                for(int k=1;k<count;++k) {
                    Vec3 pier=path[i-1]+d*(float(k)/count);
                    if(i==1 && length(pier-p)<1.65f) continue;
                    g.boxAxes(pier+up*(height*.5f),u,up,cross(u,up),{.146f,height*.5f+.042f,.195f},limestone,Stone);
                }
            }
        }
        for(size_t i:{size_t(0),path.size()-1}) {
            Vec3 a=pt(i,i ? 1 : -1,0),b=pt(i,i ? -1 : 1,0);
            g.quad(a-up*.08f,b-up*.08f,b+up*height,a+up*height,limestone,Stone);
            contact(a,b,height);
        }
    }

    // A deep stone portal with a bronze soffit. The supporting fins have
    // their own contacts at street level. Roof loggias use the same section.
    void portal(Vec3 p,Vec3 x,float w,float depth,float base,float top,bool fins=false) {
        Vec3 n=cross(x,up);
        float pier=fins ? .78f : .43f;
        auto slab=[&](float lo,float hi,float lip,Color c,Material mat) {
            float back=.05f+lip*.25f;
            g.boxAxes(p+n*((depth+lip-back)*.5f)+up*((lo+hi)*.5f),x,up,n,
                      {w*.5f+lip,(hi-lo)*.5f,(depth+lip+back)*.5f},c,mat);
        };
        slab(top-.43f,top,0,chalk,Stone);
        if(base>0 && base<5) slab(base-.32f,base+.04f,.055f,limestone,Stone);
        if(detail) {
            slab(top-.51f,top-.421f,-.09f,bronze,Metal);
            slab(top-.05f,top+.056f,.076f,limestone,Stone);
        }
        for(float side:{-1.f,1.f}) {
            Vec3 column=p+x*(side*(w-pier-.24f)*.5f)+n*(depth-.42f);
            post(column,x,pier,.62f,base,top-.401f,limestone);
            if(detail && fins)
                g.boxAxes(column+n*.342f+up*((top+base-.5f)*.5f),x,up,n,
                          {.073f,(top-base-.56f)*.5f,.045f},edge,Metal);
        }
    }

    // Open slatted shade over a terrace, not another storey.
    void pergola(float l,float r,float z0,float z1,float base,float top) {
        for(float x:{l+.27f,r-.27f}) {
            for(float z:{z0+.28f,z1-.28f})
                post(at(x,z),{1,0,0},.32f,.34f,base,top-.22f,cream);
            g.box(at(x,(z0+z1)*.5f,top-.17f),{.38f,.21f,z1-z0},limestone,Stone);
        }
        int count=detail ? int((z1-z0)/.39f) : 3;
        for(int i=0;i<count;++i) {
            float z=z0+.105f+(z1-z0-.21f)*i/(count-1);
            g.box(at((l+r)*.5f,z,top),{r-l,.15f,.16f},i==0 || i==count-1 ? chalk : edge,Metal);
        }
    }

    // Warm western completion. A splayed service end follows the bend,
    // with a lower workshop wing and a south-facing garage off the cut.
    void west() {
        volume({{-161.8f,-1231.6f,"twwlww","wllwlw"},{-163.26f,-1199.32f,"lll","lll"},
                {-146.4f,-1197.88f,"g","f.w"},{-134.91f,-1197.83f,"wtdtw","tffft"},
                {-133.32f,-1216.39f,"-","ss"},{-132.47f,-1236.4f,"st.","tw."},
                {-142.66f,-1237.42f,"s","s"},{-142.93f,-1241.78f,"ttww","wlw"},
                {-158.57f,-1242.12f,"ft","tt"},{-158.73f,-1232.59f}},-.08f,4.32f,8.38f,.86f,limestone);
        volume({{-132.47f,-1236.4f,"-"},{-133.32f,-1216.39f,"t"},{-128.53f,-1216.48f,"fsst"},
                {-128.79f,-1233.41f,"s"}},-.08f,0,4.32f,.74f,cream);
        volume({{-155.5f,-1228.8f,"f.f"},{-156.14f,-1216.2f,"ll"},{-145.84f,-1215.64f,"ttt"},
                {-145.25f,-1228.18f,"tw"}},8.53f,0,11.97f,.64f,cream);
        portal(at(-134.115f,-1207.11f),unit(at(1.59f,-18.56f)),7.4f,2.64f,-.08f,4.17f,true);
        portal(at(-154.83f,-1198.6f),unit(at(16.86f,1.44f)),15.86f,1.18f,4.32f,8.22f);
        pergola(-160.34f,-148.91f,-1207.5f,-1200.42f,8.53f,11.56f);
        pergola(-131.76f,-129.26f,-1231.62f,-1217.64f,4.47f,7.40f);
        fitting(kit.plant,at(-151,-1236,8.53f),{1,0,0});
        fitting(kit.plant,at(-146.8f,-1236,8.53f),{1,0,0});
        fitting(kit.rooflight,at(-151.3f,-1220,12.12f),{1,0,0});
        fitting(kit.rooflight,at(-137.5f,-1224,8.53f),{0,0,1});
        fitting(kit.rooflight,at(-137.5f,-1219.6f,8.53f),{0,0,1});
        wall({at(-128.65f,-1195.84f),at(-126.55f,-1231.84f),at(-130.91f,-1243.04f),
              at(-149.55f,-1257.52f),at(-161.39f,-1255.02f),at(-168.72f,-1226.33f),
              at(-171.46f,-1199.32f),at(-130.07f,-1185.93f)},1.72f,cream,10.95f);
        post(at(-128.65f,-1195.84f),{1,0,0},.82f,.86f,-.08f,2.54f,limestone);
        post(at(-130.07f,-1185.93f),{1,0,0},.82f,.86f,-.08f,2.54f,limestone);
    }

    // The square punches, tall stair cheek and framed upper room are the
    // left-hand silhouette through the gate. The long side faces the loop.
    void north() {
        volume({{-63.58f,-1227.64f,"g","tst"},{-63.41f,-1220.08f,"t","s"},
                {-59.34f,-1219.72f,"tdtw","lsst"},{-59.34f,-1202.66f,"wtt.ll","lsswlw"},
                {-35.38f,-1202.66f,"ll","ll"},{-26.97f,-1204.32f,"wlwl","llwl"},
                {-29.1f,-1220.64f,"fwt","twt"},{-41.26f,-1222.02f,"s","t"},
                {-43.47f,-1227.84f,"tw.wt","wttww"}},-.08f,4.7f,9.29f,1.10f,chalk);
        volume({{-54.82f,-1220.63f,"wtt"},{-54.82f,-1209.12f,"lssw"},
                {-41.57f,-1209.12f,"wl"},{-41.57f,-1220.63f,"twt"}},9.44f,0,14.25f,1.03f,chalk);
        // The narrow stair return stands forward of the upper terrace.
        volume({{-49.9f,-1208.45f,"s"},{-49.9f,-1203.44f,"s."},
                {-45.89f,-1203.44f},{-45.89f,-1208.45f}},9.44f,0,13.88f,.92f,cream);
        portal(at(-59.34f,-1213.32f),{0,0,1},5.50f,2.13f,-.08f,4.45f);
        portal(at(-59.34f,-1214.05f),{0,0,1},10.18f,1.34f,4.7f,9.18f);
        portal(at(-53.42f,-1202.66f),{1,0,0},10.84f,1.22f,4.68f,9.13f);
        portal(at(-54.82f,-1214.88f),{0,0,1},10.74f,2.39f,9.44f,14.10f);
        fitting(kit.plant,at(-36.3f,-1218.1f,9.44f),{1,0,0});
        fitting(kit.plant,at(-32.8f,-1218.1f,9.44f),{1,0,0});
        fitting(kit.rooflight,at(-49.7f,-1215.36f,14.40f),{0,0,1});
        fitting(kit.rooflight,at(-46.46f,-1215.36f,14.40f),{0,0,1});
        wall({at(-65.52f,-1219.3f),at(-61.89f,-1201.02f),at(-15.48f,-1199.30f),
              at(-22.08f,-1217.54f),at(-31.65f,-1229.02f),at(-66.42f,-1229.27f),
              at(-66.25f,-1227.64f)},1.49f,limestone,6.17f);
        for(Vec3 p:{at(-65.52f,-1219.3f),at(-66.25f,-1227.64f)})
            post(p,{1,0,0},.68f,.76f,-.08f,2.15f,chalk);
    }

    void court() {
        // Keep the tall wings apart. The inset paving turns around the foot
        // of the service return, leaving the central floor open to the sky.
        Ring paving{at(-40.18f,-1174.93f),at(-40.37f,-1156.89f),at(-27.69f,-1156.89f),
                    at(-27.69f,-1163.47f),at(-22.13f,-1163.47f),at(-21.41f,-1174.93f)};
        g.walls(paving,-.055f,.092f,limestone,Stone);
        for(Vec3& p:paving) p.y=.092f;
        if(detail) {
            // Concentric borders share edges with the field tiles.
            for(float d:{0.f,.105f,.43f,.50f}) {
                Ring inset{at(-37.77f+d,-1172.82f+d,.092f),at(-37.77f+d,-1158.31f-d,.092f),
                           at(-30.11f-d,-1158.31f-d,.092f),at(-30.11f-d,-1172.82f+d,.092f)};
                g.polygon(paving,{inset},d==0 || d==.43f ? limestone : shade,Stone);
                paving=std::move(inset);
            }
            g.polygon(paving,deck,Tile);
        } else g.polygon(paving,limestone,Stone);
        portal(at(-30.795f,-1174.90f),{1,0,0},4.86f,1.39f,-.08f,4.21f);
        pergola(-27.86f,-22.87f,-1173.41f,-1164.61f,-.08f,3.84f);
        post(at(-24.05f,-1169.21f),{0,0,1},6.23f,.76f,-.08f,.52f,limestone);
        if(detail) {
            for(int i=-2;i<=2;++i)
                g.box(at(-24.05f+i*.143f,-1169.21f,.545f),{.128f,.07f,6.32f},cedar,Wood);
        }
    }

    // The long sea-facing return is a single-storey wing. Its elbow,
    // the open court and the slot between the two taller bars follow
    // eastSouthMass rather than a filled bounding rectangle.
    void south() {
        volume({{-55.4f,-1196.43f,"g","wst"},{-55.4f,-1185.56f},{-57.33f,-1185.56f,"tdt","flf"},
                {-57.33f,-1175.52f},{-55.15f,-1175.52f,"w.sst","l.sst"},
                {-54.84f,-1154.88f,"lwl","lll"},{-40.36f,-1154.88f,"wllw","wllw"},
                {-40.15f,-1174.90f,"ldl","lll"},{-21.44f,-1174.90f,"-","s"},
                {-21.44f,-1178.0f,"wlwl","llwl"},{-20.95f,-1194.04f,"ttww","wttw"},
                {-35.78f,-1194.04f,"t.t","sss"},{-35.78f,-1180.57f},{-39.24f,-1180.57f,"sst","sts"},
                {-39.58f,-1196.22f,"t.fw","twwt"}},-.08f,4.59f,9.11f,.99f,chalk);
        volume({{-21.44f,-1178,"-"},{-21.44f,-1174.9f,"ftd"},{-22.16f,-1163.50f,"w"},
                {-27.72f,-1163.50f,"f"},{-27.72f,-1156.13f,"tw"},
                {-17.28f,-1156.13f,"st.ww"},{-16.39f,-1177.31f,"s"}},-.08f,0,4.59f,.83f,cream);
        volume({{-52.93f,-1188.79f,"lsst"},{-52.93f,-1171.93f,"wll"},
                {-42.12f,-1171.93f,"tswt"},{-42.12f,-1188.79f,"tft"}},9.26f,0,14.06f,1.02f,chalk);
        volume({{-33.91f,-1190.84f,"w."},{-33.91f,-1181.16f,"ll"},
                {-24.76f,-1181.16f,"fw"},{-24.76f,-1190.84f,"tt"}},9.26f,0,12.96f,.77f,cream);
        portal(at(-57.33f,-1180.54f),{0,0,1},7.58f,2.74f,-.08f,4.46f,true);
        portal(at(-47.6f,-1154.88f),{1,0,0},13.40f,1.36f,4.58f,8.94f);
        portal(at(-52.93f,-1180.49f),{0,0,1},14.80f,1.24f,9.26f,13.97f);
        pergola(-53.92f,-41.08f,-1164.41f,-1155.87f,9.26f,12.66f);
        fitting(kit.plant,at(-50.84f,-1192.74f,9.26f),{1,0,0});
        fitting(kit.plant,at(-47.58f,-1192.74f,9.26f),{1,0,0});
        fitting(kit.plant,at(-21.27f,-1159.82f,4.74f),{1,0,0});
        fitting(kit.rooflight,at(-45.76f,-1184.72f,14.21f),{1,0,0});
        fitting(kit.rooflight,at(-45.76f,-1181.09f,14.21f),{1,0,0});
        fitting(kit.rooflight,at(-29.27f,-1186,13.11f),{1,0,0});
        court();
        wall({at(-62.36f,-1186.96f),at(-64.78f,-1146.06f),at(-16.61f,-1140.06f),
              at(-15.32f,-1196.68f),at(-61.84f,-1197.40f),at(-61.91f,-1194.41f)},1.83f,cream,6.49f);
        for(Vec3 p:{at(-62.36f,-1186.96f),at(-61.91f,-1194.41f)})
            post(p,{1,0,0},.78f,.83f,-.08f,2.35f,limestone);
    }
};

inline void build(Scene& scene,const MapData& map) {
    if(!registered(map)) return;
    Joinery kit(scene);
    for(auto draw:{&House::west,&House::north,&House::south}) {
        House close{scene,kit,true,{}},far{scene,kit,false,{}};
        (close.*draw)();
        (far.*draw)();
        // The boundary walls and highest parapet set identical bounds.
        // Centre both meshes on the same local origin for the renderer.
        Vec3 lo,hi;
        Geo::bounds(close.g.m,lo,hi);
        Vec3 p=(lo+hi)*.5f;
        close.g.transform({},-p);
        far.g.transform({},-p);
        put(scene,close.g.finish(scene),p,0,change);
        scene.objects.push_back({far.g.finish(scene),p,0,white,white,change,limit});
    }
}
} // namespace pearl::landmarks::marinavillas
