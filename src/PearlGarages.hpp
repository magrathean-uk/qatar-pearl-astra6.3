#pragma once
// Private to Districts.cpp. All dimensions in metres. The local +Z side
// of a bay is the street. Nothing is placed in the parking grid.
#include "StreetSetbacks.hpp"
#include "GarageRoofs.hpp"
#include <map>

namespace pearl::districts::garages {

constexpr float floorY=-.035f, ceiling=3.24f, module=6.6f, pitch=3.35f;
constexpr Color sandStone{.817f,.735f,.611f}, cream{.96f,.913f,.813f};
constexpr Color recess{.166f,.176f,.175f}, slat{.452f,.423f,.366f}, enamel{.043f,.266f,.509f};

struct Wall {
    Vec3 a, along, out;
    float width,yaw;
    Wall(Vec3 p,Vec3 q):a(p),along(unit(q-p)),out(cross(along,up)),
        width(length(q-p)),yaw(std::atan2(along.z,along.x)) {}
    Vec3 at(float x,float y=0,float z=0) const {return a+along*x+up*y+out*z;}
};

inline void panel(Geo& g,float x,float y,float z,float w,float h,Color c,Material m) {
    g.quad({x-w/2,y,z},{x+w/2,y,z},{x+w/2,y+h,z},{x-w/2,y+h,z},c,m);
}

// Raked, folded blades catch light on the lip and show the dark underside
// from the driving seat. Leave air between the blades on the entrance floor.
inline void screen(Geo& g,float low,float high,float z,bool close) {
    float h=(high-low)/(close?7:3);
    for (int i=0;i<(close?7:3);++i) {
        float y=low+(i+.23f)*h;
        Vec3 a{-2.97f,y,z},b{2.97f,y,z},back{0,.51f*h,-.102f};
        g.quad(a,b,b+back,a+back,slat,Metal);
        if (close) g.quad(a-up*.036f,b-up*.036f,b,a,slat*.65f,Metal);
    }
    if (close) for (float x:{-1.49f,0.f,1.49f})
        g.box({x,(low+high)*.5f,z-.114f},{.044f,high-low,.052f},bronze,Metal);
}

// One model spans the complete upper stack. A solid, permanent shell at
// z=0 backs the recesses. The two lower kits have open through-vents.
enum class Part { Ground, Glazed, Double, Four };
inline Geo bay(Part kind,bool close) {
    Geo g;
    bool ground=kind==Part::Ground || kind==Part::Glazed;
    bool glass=kind==Part::Glazed;
    int tiers=ground?1:kind==Part::Double?2:4;
    if (!ground) {
        float x=module*.5f,h=pitch*tiers;
        g.quad({-x,0,0},{x,0,0},{x,0,.343f},{-x,0,.343f},sandStone,Stone);
        g.quad({-x,h,.343f},{x,h,.343f},{x,h,0},{-x,h,0},cream,Stone);
    }
    for (int i=0;i<tiers;++i) {
        float y=pitch*i,top=y+(ground?ceiling:pitch);
        float low=y+(glass?1.72f:1.03f),high=top-.405f;
        float depth=ground?.194f:.343f;
        if (!ground) panel(g,0,low-.04f,.018f,6.10f,high-low+.08f,recess,Concrete);
        panel(g,0,y,depth,6.6f,low-y,sandStone,Stone);
        panel(g,0,high,depth,6.6f,top-high,cream,Stone);
        for (float side:{-1.f,1.f})
            panel(g,side*3.15f,low,depth,.30f,high-low,sandStone,Stone);
        if (!close) {
            if (ground) screen(g,low,high,.143f,false);
            continue;
        }
        // The solid reveals return to the dark plane behind the blades.
        float back=ground?0.f:.021f;
        g.quad({-3,low,depth},{3,low,depth},{3,low,back},{-3,low,back},cream,Stone);
        g.quad({-3,high,back},{3,high,back},{3,high,depth},{-3,high,depth},sandStone*.68f,Stone);
        for (float s:{-1.f,1.f}) {
            float x=3*s,z=s>0?back:depth,t=s>0?depth:back;
            g.quad({x,low,z},{x,low,t},{x,high,t},{x,high,z},sandStone*.83f,Stone);
            g.box({s*3.175f,(top+y)/2,depth+.016f},{.25f,top-y,.095f},cream,Stone);
        }
        screen(g,low,high,ground?.148f:.215f,true);
        g.box({0,low-.047f,depth+.025f},{module,.094f,.135f},cream,Stone);
        g.box({0,top-.109f,depth+.025f},{module,.119f,.181f},cream,Stone);
        panel(g,0,top-.235f,depth+.009f,module,.068f,sandStone*.64f,Stone);
        if (ground) {
            panel(g,0,.02f,depth+.009f,6.1f,.238f,slat,Stone);
            for (float h:{.29f,.61f}) panel(g,0,h,depth+.009f,6.1f,.015f,sandStone*.55f,Stone);
        }
        if (glass) {
            // Neewat Al Hawli retains its backed glazing below the vent.
            // An inset Venetian light between bronze glazing beads.
            g.box({0,1.315f,.231f},{5.47f,.525f,.087f},bronze,Metal);
            g.quadUV({-2.64f,1.12f,.28f},{2.64f,1.12f,.28f},{2.64f,1.51f,.28f},{-2.64f,1.51f,.28f},
                     {.66f,.706f,.73f},Facade,.509f,.489f,.99f,.009f);
            for (float x:{-1.32f,0.f,1.32f}) g.box({x,1.31f,.286f},{.05f,.41f,.026f},bronze,Metal);
        }
    }
    return g;
}

// A square enamel plate is independent of the width of the canopy.
// Use geometric strokes, including the counter, so the P also reads at
// oblique angles. Sign atlas space remains untouched.
inline Geo marker() {
    Geo g;
    g.box({0,0,0},{1.12f,1.12f,.095f},cream,Metal);
    panel(g,0,-.515f,.052f,1.03f,1.03f,enamel,Paint);
    auto p=[&](float x,float y){return Vec3{x,y,.061f};};
    panel(g,-.191f,-.365f,.061f,.147f,.73f,chalk,Paint);
    Vec3 outer[]{p(-.118f,.365f),p(.101f,.365f),p(.216f,.328f),p(.277f,.231f),p(.277f,.066f),
                 p(.216f,-.031f),p(.101f,-.069f),p(-.118f,-.069f)};
    Vec3 inner[]{p(-.118f,.246f),p(.065f,.246f),p(.115f,.227f),p(.137f,.191f),p(.137f,.107f),
                 p(.115f,.07f),p(.065f,.052f),p(-.118f,.052f)};
    for (int i=0;i<7;++i) g.quad(inner[i],inner[i+1],outer[i+1],outer[i],chalk,Paint);
    return g;
}

inline Geo canopy() {
    Geo g;
    g.box({0,.019f,.338f},{1,.32f,.916f},cream,Stone);
    g.box({0,-.13f,.364f},{.983f,.163f,.913f},bronze,Metal);
    g.box({0,-.226f,.226f},{.69f,.041f,.071f},{.976f,.908f,.771f},Lamp);
    panel(g,0,-.157f,.825f,.89f,.066f,{.911f,.711f,.289f},Paint);
    return g;
}

inline Geo ceilingBay() {
    Geo g;
    g.box({0,-.083f,0},{7.95f,.18f,.29f},{.461f,.447f,.421f},Concrete);
    g.box({0,-.095f,.196f},{7.95f,.071f,.085f},bronze,Metal);
    g.box({0,-.196f,0},{2.04f,.075f,.208f},iron,Metal);
    g.box({0,-.232f,0},{1.93f,.043f,.153f},{.747f,.702f,.614f},Lamp);
    return g;
}

// Handed splay, widening by 42 cm towards the street. The inner extremity
// remains on the edge of the clear opening, outside the swept drive.
inline Geo jamb(float side) {
    Geo g;
    Vec3 a{},b{side*.42f,0,.63f},d=up*ceiling;
    if (side<0) std::swap(a,b);
    g.quad(a,b,b+d,a+d,sandStone,Stone);
    g.box({side*.57f,ceiling*.5f,.409f},{.31f,ceiling,.489f},cream,Stone);
    g.box({side*.57f,.257f,.407f},{.35f,.532f,.54f},slat,Stone);
    for (int i=0;i<3;++i) {
        float h=.61f+.285f*i;
        g.quad(a+up*h,b+up*h,b+up*(h+.118f),a+up*(h+.118f),{.884f,.656f,.222f},Paint);
        for (size_t j=g.m.v.size()-4;j<g.m.v.size();++j) g.m.v[j].p+=g.m.v[j].n*.006f;
    }
    return g;
}

struct Drive {Vec3 a,b; float half; bool first,last; int64_t id;};
struct Opening {float left,right,axis=-1,gap=0;};

// Work in wall coordinates. Intersect the driving strip, not a radial
// search round a single node. Shared endpoints and opposite approaches
// coalesce, and a corner can take half a mouth on each elevation.
inline std::vector<Opening> openings(const Wall& wall,const std::vector<Drive>& drives) {
    std::vector<Opening> spans;
    for (const Drive& lane:drives) {
        Vec3 d=lane.b-lane.a;
        float da=dot(lane.a-wall.a,wall.out),db=dot(lane.b-wall.a,wall.out);
        float span=std::abs(da-db);
        if (span<.01f || span<.52f*length(d)) continue;
        // Some surveyed service stubs end at the footway, up to 3.28 m
        // before the garage. Only extend a terminal approach from outside.
        if (std::max(da,db)<-.08f || (da>.12f && db>.12f &&
            (std::min(da,db)>3.4f || !(da<db?lane.first:lane.last)))) continue;
        float x=dot(lane.a+d*(da/(da-db))-wall.a,wall.along);
        float half=(lane.half+.29f)*length(d)/span;
        if (x<-.3f || x>wall.width+.3f) continue;
        spans.push_back({std::max(0.f,x-half),std::min(wall.width,x+half),
                         std::clamp(x,0.f,wall.width),std::min(da,db)});
    }
    std::sort(spans.begin(),spans.end(),[](Opening a,Opening b){return a.left<b.left;});
    std::vector<Opening> result;
    for (auto s:spans) {
        if (s.left<.94f) s.left=0;
        if (s.right>wall.width-.94f) s.right=wall.width;
        if (!result.empty() && s.left<result.back().right+1.18f) {
            result.back().right=std::max(result.back().right,s.right);
            result.back().gap=std::min(result.back().gap,s.gap);
        } else result.push_back(s);
    }
    return result;
}

struct Kit {
    Scene& scene;
    const MapData& map;
    using Store=std::array<uint32_t,2>(Scene&,std::array<Geo,2>);
    Store* store;
    std::map<Part,std::array<uint32_t,2>> panels;
    std::optional<uint32_t> sign,lintel,left,right,light;
    std::vector<Vec3> plates;
    roofs::Fittings roofs;
    Kit(Scene& s,const MapData& m,Store* f):scene(s),map(m),store(f) {}

    void row(const Wall& wall,Part part,float y,float h,int count,float depth=1) {
        auto [it,added]=panels.try_emplace(part);
        if (added) it->second=store(scene,{bay(part,true),bay(part,false)});
        float step=wall.width/count;
        for (int k=0;k<count;++k) {
            Vec3 p=wall.at((k+.5f)*step,y),scale{step/module,h,depth};
            float t=.967f+.009f*(k%4);
            scene.objects.push_back({it->second[0],p,wall.yaw,scale,{t,t,t},0,61});
            scene.objects.push_back({it->second[1],p,wall.yaw,scale,{t,t,t},61,690});
        }
    }

    void entrance(const Wall& w,Opening cut) {
        if (!sign) {
            sign=marker().finish(scene);
            lintel=canopy().finish(scene);
            left=jamb(-1).finish(scene);
            right=jamb(1).finish(scene);
        }
        float mid=(cut.left+cut.right)*.5f;
        scene.objects.push_back({*lintel,w.at(mid,ceiling),w.yaw,{cut.right-cut.left,1,1},{1,1,1},0,412});
        // 251387783 ends on a survey vertex. Two returns share one sign.
        auto centre=w.at(cut.axis<0?mid:cut.axis);
        if (std::none_of(plates.begin(),plates.end(),[&](Vec3 p){return length(p-centre)<.4f;})) {
            plates.push_back(centre);
            scene.objects.push_back({*sign,centre+up*(ceiling+.411f)+w.out*.862f,w.yaw,{1,1,1},{1,1,1},0,276});
        }
        if (cut.left>=.9f) scene.objects.push_back({*left,w.at(cut.left),w.yaw,{1,1,1},{1,1,1},0,192});
        if (w.width-cut.right>=.9f) scene.objects.push_back({*right,w.at(cut.right),w.yaw,{1,1,1},{1,1,1},0,192});
    }

    void ground(Geo& shell,const Wall& face,const std::vector<Drive>& drives,bool glazed,int count=0,float depth=1) {
        auto cuts=openings(face,drives);
        auto solid=[&](float a,float b) {
            if (b-a<.01f) return;
            Wall w(face.at(a),face.at(b));
            float sill=glazed?1.72f:1.03f;
            auto strip=[&](float lo,float hi,Color c) {
                shell.quad(w.at(0,lo),w.at(w.width,lo),w.at(w.width,hi),w.at(0,hi),c,Concrete);
            };
            strip(floorY,.54f,{.346f,.339f,.323f});
            strip(.54f,.647f,{.835f,.61f,.256f});
            strip(.647f,sill,{.568f,.542f,.49f});
            strip(ceiling-.405f,ceiling,{.493f,.456f,.407f});
            if (w.width<2.81f && !count) strip(sill,ceiling-.405f,sandStone);
            else row(w,glazed?Part::Glazed:Part::Ground,0,1,
                     cuts.empty() && count?count:setbacks::bayCount(w.width),depth);
        };
        float from=0;
        for (auto cut:cuts) {
            solid(from,cut.left);
            entrance(face,cut);
            if (cut.gap>.12f) {
                // Span just the unsurfaced distance, up to the surveyed
                // termination of the asphalt. No raised threshold inside.
                Vec3 l=face.at(cut.left,floorY),r=face.at(cut.right,floorY);
                Vec3 toe=face.out*cut.gap+up*(-.002f-floorY);
                shell.quad(l+toe,r+toe,r,l,slat,Asphalt);
            }
            from=cut.right;
        }
        solid(from,face.width);
    }

    std::vector<Drive> nearby(const Ring& ring) const {
        std::vector<Drive> result;
        Vec3 lo=ring[0],hi=lo;
        for (auto p:ring) {
            lo.x=std::min(lo.x,p.x); lo.z=std::min(lo.z,p.z);
            hi.x=std::max(hi.x,p.x); hi.z=std::max(hi.z,p.z);
        }
        for (const auto& r:map.ways) {
            if (r.get("pearl")!="road" || r.get("highway")!="service" ||
                r.get("area")=="yes" || r.get("tunnel")=="yes" || r.get("bridge")=="yes") continue;
            for (size_t j=1;j<r.pts.size();++j) {
                Vec3 a=r.pts[j-1],b=r.pts[j];
                if (std::max(a.x,b.x)<lo.x-4 || std::min(a.x,b.x)>hi.x+4 ||
                    std::max(a.z,b.z)<lo.z-4 || std::min(a.z,b.z)>hi.z+4) continue;
                result.push_back({a,b,surveyedRoadWidth(r)*.5f,j==1,j+1==r.pts.size(),r.id});
            }
        }
        return result;
    }

    // Align crossbeams with the parking grid. Keep the entire cassette
    // inside the footprint even at the notches of a concave plan.
    void lighting(const Ring& ring) {
        Wall axis(ring[0],ring[1]);
        for (size_t j=1;j<ring.size();++j) {
            Wall w(ring[j],ring[(j+1)%ring.size()]);
            if (w.width>axis.width) axis=w;
        }
        float lo=0,hi=0,back=0,front=0;
        for (auto v:ring) {
            float x=dot(v-axis.a,axis.along),z=dot(v-axis.a,axis.out);
            lo=std::min(lo,x); hi=std::max(hi,x);
            back=std::min(back,z); front=std::max(front,z);
        }
        for (float x=lo+5;x<hi;x+=10) for (float z=back+4.4f;z<front;z+=8.f) {
            Vec3 p=axis.at(x,0,z);
            if (!pointInRing(ring,p.x,p.z) || !roofs::misses(ring,p,4.03f)) continue;
            if (!light) light=ceilingBay().finish(scene);
            scene.objects.push_back({*light,p+up*ceiling,axis.yaw+pi/2,{1,1,1},{1,1,1},0,87});
        }
    }

    // The aisle on Neewat Al Hawli grazes the full west face before it
    // passes beneath the southern wing. Retain the registered light bays
    // and turned returns from StreetSetbacks. The last two bays flare to
    // meet the passage, leaving room for the parked noses just inside.
    void neewat(Geo& shell,const Ring& ring,const setbacks::Plan& plan,const std::vector<Drive>& drives) {
        const auto& side=plan.spans.front();
        auto start=std::find_if(ring.begin(),ring.end(),[&](Vec3 p){return length(p-side.wall)<.01f;});
        auto at=[&](size_t i){return ring[(size_t(start-ring.begin())+i)%ring.size()];};
        Vec3 head=at(0),elbow=side.target.a,tip=at(4),inner=at(5);
        Vec3 shoulder=head+(elbow-head)*(float(side.first-2)/side.first);
        for (auto lane:drives) {
            if (lane.id==155286887 && length(lane.b-lane.a)>100) {
                Vec3 normal=unit(cross(up,lane.b-lane.a));
                if (dot(normal,at(5)-head)<0) normal=-normal;
                auto offset=[&](Vec3 p,float distance){return p+normal*(distance-dot(p-lane.a,normal));};
                head=offset(head,lane.half+.12f);
                shoulder=offset(shoulder,lane.half-.435f);
                elbow=offset(elbow,lane.half-.435f);
            }
            if (lane.id==1053404363) {
                // The next drive touches the other side of the projecting
                // wing. Splay the short return clear of both travel lanes.
                Vec3 west=unit(at(3)-tip);
                Vec3 normal=unit(cross(up,lane.b-lane.a));
                if (dot(normal,west)<0) normal=-normal;
                if (dot(west,normal)<.8f) continue;
                for (auto p:{&tip,&inner})
                    *p+=west*(std::max(0.f,lane.half+.37f-dot(*p-lane.a,normal))/dot(west,normal));
            }
        }
        // Use a flush grille at the pinch. A projecting sill would meet
        // the lane on one side or the parked hatchback on the other.
        ground(shell,{head,shoulder},{},true,side.first-2,.078f);
        ground(shell,{shoulder,elbow},{},true,2,.078f);
        ground(shell,{elbow,side.target.b},{},true,side.count,.078f);
        for (auto& s:plan.spans) if (&s!=&side) {
            auto b=length(s.target.b-at(4))<.01f?tip:s.target.b;
            ground(shell,{s.target.a,b},{},true,s.count,s.target.depth);
        }
        for (auto& face:plan.returns) if (length(face.b-side.target.a)>.01f)
            shell.walls({face.a,face.b},floorY,ceiling,sandStone,Stone,false);
        for (auto& lint:plan.lintels) if (length(lint.b-at(1))>.01f) {
            Wall w(lint.a,lint.b);
            entrance(w,{0,w.width});
        }
        ground(shell,{at(2),at(3)},{},true);
        ground(shell,{tip,inner},{},true,1,.45f);
        for (size_t i=5;i<ring.size();++i)
            ground(shell,{i==5?inner:at(i),i+1==ring.size()?head:at(i+1)},drives,true);
    }

    bool build(const Way& parcel,const Ring& ring) {
        if (parcel.get("pearl")!="building" || parcel.get("amenity")!="parking" ||
            parcel.get("parking")!="multi-storey" || buildingMinHeight(parcel)!=0 || buildingHeight(parcel)<7) return false;
        float height=buildingHeight(parcel);
        bool tall=tagFloat(parcel,"building:levels",3)==5;
        auto drives=nearby(ring);
        plates.clear();
        Geo shell;
        roofSlab(shell,ring,floorY,{.372f,.363f,.343f},Concrete);
        shell.walls(ring,-.25f,floorY,slat,Concrete);
        roofSlab(shell,ring,ceiling,{.522f,.509f,.479f},Concrete,true);
        shell.walls(ring,ceiling,height,sandStone,Stone);
        lighting(ring);
        roofs.build(scene,shell,map,parcel,ring);

        auto plan=setbacks::Plan(parcel.id,ring);
        bool wing=parcel.id==155286893 && !plan.spans.empty();
        if (wing) neewat(shell,ring,plan,drives);
        Ring foot=ring;
        // The northern aisle lies partly outside this outline. Keep the
        // screen on its outer kerb. Neither end of the aisle has a post.
        for (auto& lane:drives) if (parcel.id==1053408772 && lane.id==1054586899) {
            auto normal=unit(cross(up,lane.b-lane.a));
            if (normal.z>0) normal=-normal;
            for (auto& p:foot) {
                float d=dot(p-lane.a,normal);
                if (d>0 && d<lane.half) p+=normal*(lane.half+.20f-d);
            }
        }
        for (size_t j=0;j<ring.size();++j) {
            size_t next=(j+1)%ring.size();
            Vec3 a=ring[j],b=ring[next];
            Wall e(a,b);
            if (e.width<.01f) continue;
            row(e,tall?Part::Four:Part::Double,ceiling,(height-ceiling)/((tall?4:2)*pitch),
                std::max(1,int(std::round(e.width/7.4f))));
            if (!wing) ground(shell,{foot[j],foot[next]},drives,false);
            if (length(foot[j]-a)>.01f && length(foot[next]-b)>.01f) {
                shell.quad(a+up*ceiling,b+up*ceiling,foot[next]+up*ceiling,foot[j]+up*ceiling,sandStone,Stone);
                shell.quad(foot[j]+up*floorY,foot[next]+up*floorY,b+up*floorY,a+up*floorY,slat,Pavers);
                shell.walls({foot[j],foot[next]},-.25f,floorY,slat,Concrete,false);
            }
        }
        scene.objects.push_back({shell.finish(scene),{},{},{1,1,1},{1,1,1},0,16000});
        return true;
    }
};

} // namespace pearl::districts::garages
