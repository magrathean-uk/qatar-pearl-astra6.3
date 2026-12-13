#pragma once
// Private to Districts.cpp. The plot line is the outer face of the upper
// gallery. At street level the wall turns into the court and back out again.
#include "MarinaTowers.hpp"
#include "MotionRoad.hpp"
#include <array>
#include <optional>

namespace pearl::districts::driveways {

constexpr float vault=4.52f;
constexpr Color basalt{.356f,.314f,.286f}, brass{.759f,.576f,.325f}, light{1,.846f,.604f};

// Double doors at the lobby, fixed display windows on either side.
// The two shared meshes use the same transom, stone sill and reveals.
inline Geo lobby(bool door,Lod lod) {
    Elevation e(Bay::Lobby,1,lod);
    auto& g=e.g;
    e.relief(0,.12f,5.59f,3.66f,.075f,bronze,Metal);
    for (float s:{-1.f,1.f}) {
        if (door) {
            e.glass(.56f*s,.19f,1.075f,2.68f,2,.097f);
            e.glass(1.91f*s,.19f,1.487f,2.68f,3,.097f);
            e.relief(1.132f*s,.182f,.084f,2.72f,.158f,bronze,Metal);
            if (e.near) {
                g.box({s*.125f,1.479f,.19f},{.041f,.925f,.051f},brass,Metal);
                for (float h:{1.09f,1.86f}) g.box({s*.125f,h,.143f},{.045f,.049f,.114f},bronze,Metal);
                g.box({s*2.819f,2.421f,.301f},{.15f,.736f,.10f},bronze,Metal);
                g.box({s*2.819f,2.421f,.362f},{.102f,.576f,.062f},light,Lamp);
            } else e.face(s*2.819f,2.133f,.102f,.576f,.393f,light,Lamp);
        } else e.glass(1.345f*s,.52f,2.56f,2.35f,3,.097f);
        e.glass(1.345f*s,2.968f,2.64f,.676f,2,.097f);
        e.relief(2.816f*s,.19f,.236f,3.659f,.268f,ivory,Stone);
        e.relief(2.619f*s,.19f,.054f,3.473f,.121f,brass,Metal);
    }
    if (!door) e.relief(0,.19f,5.31f,.297f,.209f,basalt,Stone);
    e.relief(0,2.87f,5.36f,.105f,.131f,bronze,Metal);
    e.relief(0,3.736f,5.96f,.201f,.317f,limestone,Stone);
    e.relief(0,3.94f,5.71f,.073f,.261f,brass,Metal);
    e.relief(0,-.12f,5.904f,.315f,.415f,limestone,Stone);
    e.relief(0,.016f,5.92f,.096f,.425f,basalt,Stone);
    return std::move(g);
}

// Coffered soffit cassette. The actual slab and the lintel around its
// outside edge are continuous even past the last detail distance.
inline Geo coffer() {
    Geo g;
    g.box({0,-.041f,0},{3.38f,.10f,1.88f},limestone,Stone);
    g.box({0,-.094f,0},{3.21f,.047f,1.71f},basalt,Wood);
    g.box({0,-.117f,0},{3.10f,.04f,1.60f},ivory,Stucco);
    for (float x:{-.976f,.976f}) {
        g.tube({x,-.131f,0},{x,-.186f,0},.232f,bronze,Metal,10);
        g.tube({x,-.181f,0},{x,-.204f,0},.169f,light,Lamp,10);
    }
    return g;
}

// Street side of a narrow through drive. Both faces and the intrados are
// visible. The column bases sit behind the kerb, not on the carriageway.
inline Geo colonnade() {
    Geo g;
    g.box({0,-.052f,0},{6,.404f,.64f},limestone,Stone);
    g.archway({0,-.25f,0},6,vault+.26f,5.13f,3.52f,.474f,ivory,Stone,0,ArchShape::Round,11,1.036f);
    for (float s:{-1.f,1.f}) {
        g.box({s*2.753f,.154f,0},{.494f,.757f,.598f},basalt,Stone);
        g.box({s*2.738f,.547f,0},{.524f,.114f,.62f},limestone,Stone);
        g.box({s*2.738f,3.205f,0},{.524f,.17f,.622f},limestone,Stone);
    }
    return g;
}

template<class Wall>
struct Kit {
    struct Cut { int64_t id; Vec3 a,b; float left,right; };
    std::vector<Cut> cuts;
    Scene& scene;
    using Pair=std::array<uint32_t,2>;
    using Store=Pair(Scene&,std::array<Geo,2>);
    Store* store;
    std::optional<Pair> doors,windows;
    std::optional<uint32_t> lights,arches;
    static bool same(Vec3 a,Vec3 b) {return length(a-b)<.02f;}

    // Normal frontage remains on its original bay grid. Only a bay next
    // to a new jamb can change width. No threshold continues past the jamb.
    template<class Place>
    bool ground(Geo& g,int64_t id,const Wall& wall,Color tint,float high,Place place) const {
        float end=std::min(1.4f,wall.length*.138f),run=wall.length-2*end;
        int count=std::max(1,int(std::round(run/6.2f)));
        float step=run/count;
        auto solid=[&](float l,float r) {
            if (r-l<.001f) return;
            if (r-l<4.48f) {
                g.walls({wall.at(l),wall.at(r)},-.25f,high,tint,Stone,false);
                return;
            }
            float a=l+(l==0?end:.76f),b=r-(r==wall.length?end:.76f);
            Vec3 p=wall.at(a),q=wall.at(b),d=wall.out*1.76f;
            g.walls({wall.at(l),p,p-d},-.25f,high,tint,Stone,false);
            g.walls({p-d,q-d},-.25f,high,marina::shadow,Stone,false);
            g.walls({q-d,q,wall.at(r)},-.25f,high,tint,Stone,false);
            g.quad(p,q,q-d,p-d,limestone,Stone);
            for (int i=1;i<=count;++i) {
                float edge=end+i*step;
                if (edge-a<3 || b-edge<3) continue;
                place(wall.at((a+edge)*.5f,0,-1.11f),edge-a);
                a=edge;
            }
            place(wall.at((a+b)*.5f,0,-1.11f),b-a);
        };
        float from=0;
        for (auto& c:cuts) if (id==c.id && same(c.a,wall.a) && same(c.b,wall.at(wall.length))) {
            // The return leg of 27 brushes the existing arcade opposite.
            // Step seven bays back without rescaling any of the ten arches.
            if (id==548166265) {
                Vec3 a=wall.at(end),b=wall.at(wall.length-end);
                Vec3 p=wall.at(c.left),q=wall.at(c.right),d=wall.out*1.76f,e=wall.out*2.99f;
                g.walls({wall.a,a,a-d},-.25f,high,tint,Stone,false);
                g.walls({a-d,p-d,p-e,q-e,q-d,b-d},-.25f,high,marina::shadow,Stone,false);
                g.walls({b-d,b,wall.at(wall.length)},-.25f,high,tint,Stone,false);
                g.quad(a,p,p-d,a-d,limestone,Stone);
                g.quad(q,b,b-d,q-d,limestone,Stone);
                g.quad(p-d,q-d,q-e,p-e,limestone,Stone);
                roofSlab(g,{p,q,q-e,p-e},high-.50f,limestone,Stone,true);
                for (int i=0;i<count;++i) {
                    float x=end+(i+.5f)*step;
                    // The flanking plinths just touch the outside of the kerb.
                    bool flank=i==1 || i==count-1;
                    float inset=(x>c.left && x<c.right)?2.51f:(flank?1.23f:1.11f);
                    place(wall.at(x,0,-inset),step);
                }
                return true;
            }
            solid(from,c.left);
            from=c.right;
        }
        if (!from) return false;
        solid(from,wall.length);
        return true;
    }

    void cut(Geo& g,int64_t id,const Wall& w,float a,float b,float h=vault) {
        Ring lip{w.at(a),w.at(b)};
        cuts.push_back({id,w.a,w.at(w.length),a,b});
        g.walls(lip,h,h+.135f,limestone,Stone,false);
        g.walls(lip,h+.135f,h+.201f,bronze,Metal,false);
        g.walls(lip,h+.201f,5.27f,ivory,Stone,false);
    }

    void gallery(Geo& g,const Ring& r,Color tint) {
        g.walls(r,-.25f,.398f,basalt,Stone,false);
        g.walls(r,.398f,.483f,limestone,Stone,false);
        g.walls(r,.483f,vault-.27f,tint,Stone,false);
        g.walls(r,vault-.27f,vault,ivory,Stone,false);
        for (size_t j=1;j<r.size();++j) {
            Wall wall(r[j-1],r[j]);
            if (wall.length<5.2f) continue;
            int n=std::max(1,int(std::round((wall.length-1)/6.15f)));
            float pitch=(wall.length-1)/n;
            for (int i=0;i<n;++i) {
                bool door=i==n/2;
                auto& bay=door?doors:windows;
                if (!bay) bay=store(scene,{lobby(door,Lod::Near),lobby(door,Lod::Far)});
                Vec3 p=wall.at(.5f+(i+.5f)*pitch);
                scene.objects.push_back({(*bay)[0],p,wall.yaw,{pitch/6,1,1},{1,1,1},0,215});
                scene.objects.push_back({(*bay)[1],p,wall.yaw,{pitch/6,1,1},{1,1,1},215,16000});
            }
        }
    }

    void row(Vec3 a,Vec3 b,int count,bool arcade=false,float depth=1,float h=vault) {
        auto& model=arcade?arches:lights;
        if (!model) model=(arcade?colonnade():coffer()).finish(scene);
        Wall wall(a,b);
        float pitch=wall.length/count;
        for (int j=0;j<count;++j)
            scene.objects.push_back({*model,wall.at((j+.5f)*pitch,arcade?0:h),wall.yaw,
                                     {pitch/(arcade?6:3.65f),1,depth},{1,1,1},0,arcade?16000.f:683.f});
    }

    // Private lobby step. Follow the two end reveals back to the threshold.
    // A single stone surface with a flush dark inlay, clear of the road kerb.
    static void landing(Geo& g,Vec3 a,Vec3 b,Vec3 l,Vec3 r) {
        constexpr float h=.153f;
        g.walls({a,l,r,b},-.19f,h,basalt,Stone,false);
        l+=up*h;
        r+=up*h;
        a+=up*h;
        b+=up*h;
        Vec3 dl=unit(a-l),dr=unit(b-r);
        g.quad(a,l+dl*.24f,r+dr*.24f,b,limestone*.96f,Stone);
        g.quad(l+dl*.24f,l+dl*.15f,r+dr*.15f,r+dr*.24f,basalt,Stone);
        g.quad(l+dl*.15f,l,r,r+dr*.15f,ivory,Stone);
    }

    // The narrow drives have 3.50 m survey envelopes but only 2.90 m
    // of asphalt. Bed the stonework against Roads' 24 cm kerb. The wider
    // envelope still sets the lobby plane and clearance for the columns.
    static float kerb(const Way& w) {return roadHalfWidth(w)+.245f;}

    void streetArcade(Geo& g,Vec3 l,Vec3 r,int count,float depth,const Way& drive,size_t leg) {
        row(l,r,count,true,depth);
        Vec3 a=drive.pts[leg],n=unit(cross(up,drive.pts[leg+1]-a));
        if (dot(n,l-a)<0) n=-n;
        auto lip=[&](Vec3 p){return p+n*(kerb(drive)-dot(n,p-a));};
        g.prism({l,r,lip(r),lip(l)},{},-.15f,.28f,limestone,Stone);
    }

    // Sweep the outer line of the asphalt plus the walk. The two ends
    // are on the *adjacent* plot edges, which are not quite perpendicular.
    bool through(Geo& g,int64_t id,const Wall& first,const Wall& last,const Way& road,Color tint) {
        Vec3 a=road.pts[road.pts.size()-2],b=road.pts.back();
        Vec3 normal=unit(cross(up,b-a));
        if (dot(normal,last.along)<0) normal=-normal;
        // A rerouted approach must not turn a nearly parallel line into
        // a huge opening. Fit both mouths before cutting either one.
        if (dot(normal,first.along)>-.9f || dot(normal,last.along)<.9f) return false;
        auto at=[&](const Wall& w,float offset) {
            return (offset-dot(w.a-a,normal))/dot(w.along,normal);
        };
        float half=surveyedRoadWidth(road)*.5f;
        float inner=half+2.08f,outer=-inner;
        bool tunnel=id==489871443;
        float l=at(first,inner),r=at(last,inner);
        float u=tunnel?at(first,outer):first.length,v=tunnel?at(last,outer):0;
        if (l<0 || u>first.length || l>=u || v<0 || r>last.length || v>=r) return false;
        cut(g,id,first,l,u);
        cut(g,id,last,v,r);
        Vec3 p=first.at(l),q=last.at(r),s=first.at(u),t=last.at(v);
        gallery(g,{p,q},tint);
        float ledge=kerb(road);
        landing(g,p,q,first.at(at(first,ledge)),last.at(at(last,ledge)));
        if (tunnel) {
            gallery(g,{t,s},tint);
            landing(g,t,s,last.at(at(last,-ledge)),first.at(at(first,-ledge)));
        }
        roofSlab(g,{p,s,t,q},vault,ivory*.87f,Stucco,true);
        auto along=[&](float d) {
            Vec3 from=first.at(at(first,d)),to=last.at(at(last,d));
            row(from+unit(to-from)*.5f,to-unit(to-from)*.5f,10);
        };
        along(1.37f);
        if (tunnel) along(-1.37f);
        return true;
    }

    // The arrival loops bend into a single elevation. Keep the shop island
    // between mouths where it is deep enough. Turn both splayed walls and
    // the ceiling around it, including the underside of the inner return.
    void loop(Geo& g,int64_t id,const Wall& front,const Way& road,Color tint) {
        float reach=0;
        for (Vec3 p:road.pts) reach=std::max(reach,dot(front.a-p,front.out));
        if (reach<=0) return;
        float deep=reach+surveyedRoadWidth(road)*.5f+1.99f;
        auto p=[&](float x,float d=0){return front.at(x,0,-d);};
        Ring rear,island;
        if (id==548166264) {
            rear={p(2.48f),p(3.69f,7.60f),p(10.86f,14.38f),p(17.96f,deep-.77f),
                  p(44.93f,deep),p(51.78f,14.82f),p(55.52f,8.63f),p(55.52f)};
            island={p(46.43f),p(46.43f,3.15f),p(41.19f,6.48f),p(18.12f,5.85f),p(13.31f,3.24f),p(13.31f)};
            row(p(5.83f,1.02f),p(8.41f,7.02f),2);
            row(p(11.57f,9.71f),p(17.34f,12.02f),2);
            row(p(18.10f,12.18f),p(44.78f,12.79f),7);
            row(p(47.18f,11.63f),p(51.18f,6.89f),2);
            row(p(51.42f,5.98f),p(51.42f,.65f),2);
        } else if (id==548166250) {
            rear={p(17.21f),p(17.83f,6.49f),p(24.13f,deep-.57f),p(34.71f,deep),
                  p(39.78f,6.02f),p(40.51f)};
            island={p(32.97f),p(32.97f,2.75f),p(24.64f,2.75f),p(24.64f)};
            row(p(20.31f,.72f),p(21.61f,5.81f),2);
            row(p(23.32f,6.88f),p(34.45f,7.49f),3);
            row(p(35.67f,5.77f),p(37.62f,.71f),2);
        } else {
            rear={p(10.43f),p(15.26f,6.87f),p(21.27f,deep),p(36.79f,deep-1.46f),
                  p(41.69f,6.38f),p(45.25f)};
            // The pinch leaves room only for an open arch, not a shop.
            row(p(23.03f,.68f),p(32.32f,.68f),2,true);
            row(p(14.71f,1.02f),p(21.67f,6.08f),2);
            row(p(22.58f,6.28f),p(35.73f,4.96f),4);
            row(p(36.39f,4.31f),p(41.07f,1.03f),2);
        }
        auto x=[&](Vec3 a){return dot(a-front.a,front.along);};
        if (island.empty()) cut(g,id,front,x(rear.front()),x(rear.back()));
        else {
            cut(g,id,front,x(rear.front()),x(island.back()));
            cut(g,id,front,x(island.front()),x(rear.back()));
            gallery(g,island,tint);
        }
        gallery(g,rear,tint);
        rear.insert(rear.end(),island.begin(),island.end());
        roofSlab(g,rear,vault,ivory*.87f,Stucco,true);
    }

    // Tower 1 is three survey pieces. Follow only their external edges.
    // The diagonal between the two halves of the porte-cochere is not
    // a partition. Its ends meet the unaltered rear wing and short pier.
    template<class Library>
    void firstTower(Library& lib,const MapData& map,const Way& drive) {
        constexpr int64_t id=14065630;
        const Ring p{{-996.98f,0,469.86f},{-990.29f,0,479.01f},{-981.44f,0,473.02f},
                     {-964.92f,0,461.86f},{-971.03f,0,452.34f},{-964.05f,0,447.63f},
                     {-981.44f,0,422.45f},{-987.76f,0,413.30f},{-1031.16f,0,441.62f}};
        // The two drives can be loaded independently in a survey subset.
        int begin=drive.id==1053930055?0:4;
        for (int i=begin;i<begin+4;++i) {
            bool found=false;
            for (const auto& w:map.ways) if (w.id==id && w.get("pearl")=="building") {
                auto ring=Geo::cleanRing(w.pts);
                for (size_t j=0;j<ring.size();++j)
                    if (same(ring[j],p[i]) && same(ring[(j+1)%ring.size()],p[i+1])) found=true;
            }
            if (!found) return;
        }
        auto edge=[&](int i){return Wall(p[i],p[i+1]);};
        if (drive.id==1053930055) {
            Vec3 a=drive.pts[2],n=unit(cross(up,drive.pts[3]-a));
            if (dot(n,p[0]-a)<0) n=-n;
            auto lip=[&](const Wall& e){return (kerb(drive)-dot(n,e.a-a))/dot(n,e.along);};
            if (dot(n,edge(0).along)>-.9f || dot(n,edge(3).along)<.9f) return;
            float l=lip(edge(0)),r=lip(edge(3));
            if (l<0 || l>edge(0).length || r<0 || r>edge(3).length) return;
            Geo& g=lib.block(p[2]);
            for (int i=0;i<4;++i) cut(g,id,edge(i),0,edge(i).length);
            roofSlab(g,{p[0],p[1],p[2],p[3],p[4]},vault,ivory*.87f,Stucco,true);
            gallery(g,{p[0],p[4]},marina::roseSand);
            landing(g,p[0],p[4],edge(0).at(l),edge(3).at(r));
            Wall side(p[1],p[3]);
            streetArcade(g,side.at(3.22f,0,-.41f),side.at(side.length-2.34f,0,-.41f),4,1,drive,2);
            row(side.at(.72f,0,-5.19f),side.at(side.length-.72f,0,-5.19f),8);
        } else {
            Geo& g=lib.block(p[6]);
            if (!through(g,id,edge(4),edge(7),drive,marina::roseSand)) return;
            for (int i:{5,6}) cut(g,id,edge(i),0,edge(i).length);
            Wall side(p[5],p[7]);
            streetArcade(g,side.at(3.31f,0,-.213f),side.at(side.length-1.62f,0,-.213f),6,.63f,drive,0);
        }
    }

    // Garage 155286893 already supplies the glazed grille and the vehicle
    // entrance behind Tower 31. Finish the shallow overhang at its ceiling.
    void shoulder(Geo& g,const Wall& first,const Wall& side,const Wall& last,const Way& road) {
        Vec3 a=road.pts[1],normal=unit(cross(up,road.pts[2]-a));
        if (dot(first.along,normal)>-.9f || dot(last.along,normal)<.9f) return;
        float d=surveyedRoadWidth(road)*.5f+.42f;
        auto crossing=[&](const Wall& e){return (d-dot(e.a-a,normal))/dot(e.along,normal);};
        float l=crossing(first),r=crossing(last);
        if (l<0 || l>=first.length || r<=0 || r>last.length) return;
        constexpr float h=3.17f;
        cut(g,1053404362,first,l,first.length,h);
        cut(g,1053404362,side,0,side.length,h);
        cut(g,1053404362,last,0,r,h);
        roofSlab(g,{first.at(l),side.a,last.a,last.at(r)},h,limestone,Stone,true);
        row(side.at(.75f,0,-.64f),side.at(side.length-.75f,0,-.64f),9,false,.51f,h);
    }

    template<class Library>
    Kit(Library& lib,const MapData& map,Store* save):scene(lib.scene),store(save) {
        struct Survey {int64_t building,road; Vec3 a,b; size_t nodes;};
        static constexpr Survey sites[]{
            {548166264,1115777806,{-349.12f,0,493.48f},{-310.61f,0,547.19f},26},
            {548166265,1115777806,{-346.76f,0,560.68f},{-371.15f,0,503.38f},26},
            {548166266,1115152789,{-485.07f,0,554.32f},{-465.51f,0,612.37f},6},
            {548166250,1119540867,{-48.43f,0,14.27f},{-103.23f,0,15.39f},8},
            {496237255,489870256,{-1097.63f,0,-17.51f},{-1091.92f,0,-59.16f},3},
            {489871443,1053965972,{-1072.39f,0,-95.90f},{-1057.90f,0,-125.06f},2},
            {1053404362,155286887,{-708.82f,0,655.74f},{-702.80f,0,696.20f},4}
        };
        for (const Way& w:map.ways) {
            if ((w.id==1053930055 || w.id==1053930056) && w.get("pearl")=="road" &&
                w.pts.size()==(w.id==1053930055?6u:2u)) firstTower(lib,map,w);
            for (auto& s:sites) if (s.building==w.id && w.get("pearl")=="building" && w.pts.size()==4) {
                auto r=Geo::cleanRing(w.pts);
                if (r.size()!=4) continue;
                auto start=std::find_if(r.begin(),r.end(),[&](Vec3 a){return same(a,s.a);});
                if (start==r.end()) continue;
                std::rotate(r.begin(),start,r.end());
                if (!same(r[1],s.b)) continue;
                auto way=std::find_if(map.ways.begin(),map.ways.end(),[&](const Way& q){
                    return q.id==s.road && q.get("pearl")=="road" && q.pts.size()==s.nodes;
                });
                if (way==map.ways.end()) continue;
                Wall first(r[3],r[0]),side(r[0],r[1]),last(r[1],r[2]);
                Geo& g=lib.block(side.at(side.length*.5f));
                auto tint=marina::find(w.id)->tint;
                if (w.id==548166265) {
                    float step=(side.length-2.8f)/10;
                    float a=1.4f+2*step,b=1.4f+9*step;
                    cuts.push_back({w.id,r[0],r[1],a,b});
                } else if (w.id==1053404362) shoulder(g,first,side,last,*way);
                else if (w.id==496237255 || w.id==489871443) {
                    if (!through(g,w.id,first,last,*way,tint)) continue;
                    if (w.id==496237255) {
                        cut(g,w.id,side,0,side.length);
                        row(side.at(1.63f,0,-.35f),side.at(23.41f,0,-.35f),4,true,.90f);
                    }
                } else loop(g,w.id,side,*way,tint);
            }
        }
    }
};

} // namespace pearl::districts::driveways
