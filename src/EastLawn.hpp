#pragma once
// Drive 23. The two Pearl Boulevard median gardens flanking the eastern
// roundabout. Private to Terrain and its survey checks. See docs/EastLawn.md.
#include "EastBeds.hpp"
#include "Geo.hpp"
#include "MotionRoad.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <iterator>
#include <string>
#include <utility>

namespace pearl::eastlawn {
constexpr Vec3 up{0,1,0};
constexpr float top=.170f;  // kerb .124, walk back .1465, land between walks -.105

// The first three controls carry the Drive 23 stations. The others bound
// the cut. Fingerprint the ordered centimetre coordinates from pearl.map,
// so a changed interior bend or a reversed carriageway also invalidates it.
struct Control { int64_t id; int lanes; uint32_t shape; };
constexpr Control controls[]{
    {151530856,2,0x8b158277}, {1028088163,2,0x0b1bbb6a}, {151530016,2,0xf1fd2b74},
    {151530020,3,0xd39ee39d}, {151530018,2,0x3d949643}, {1028088160,1,0xe810a57b},
    {151530026,3,0x3cb8a544}
};
// Way 1293795419 carries Drive 23 from the end of 151530016 (s2688.36) to
// the fountain junction. It guards only the tail beyond the 2651 bay, so a
// changed or missing junction leg leaves the original surveyed garden intact.
constexpr Control tailControl{1293795419,2,0x5df34dca};
constexpr float nose=2744.f;  // round end of the splitter, 2 m short of the junction node at 2746.06
struct Axis {
    std::array<const Way*,std::size(controls)> ways{};
    const Way* tail=nullptr;
    float tailStart=0;
    bool load(const MapData& map) {
        ways.fill(nullptr);
        for (auto& w:map.ways) {
            if (w.id==151530026 && w.get("pearl")=="area") continue; // separate island polygon
            for (size_t i=0;i<ways.size();++i) if (auto c=controls[i]; w.id==c.id) {
                bool ring=c.id==151530026, slip=c.id==1028088160;
                if (ways[i] || w.get("pearl")!="road" || w.closed!=ring || isRoundabout(w)!=ring ||
                    w.get("highway")!=(slip?"secondary_link":"secondary") || !isDrivable(w) ||
                    w.get("oneway")!="yes" || w.get("lanes")!=std::to_string(c.lanes) ||
                    w.get("pearl:lanes")!=w.get("lanes") || w.get("pearl:lane_width")!="3.4" ||
                    w.get("pearl:width")!=(slip?"3.4":c.lanes==2?"6.8":"10.2") ||
                    (!slip && w.get("surface")!="asphalt") || !w.get("sidewalk").empty() ||
                    !w.get("width").empty() || !w.get("layer").empty() || isBridge(w) || isTunnel(w)) return false;
                uint32_t h=2166136261u;
                for (Vec3 p:w.pts) {
                    if (p.y!=0 || !(std::abs(p.x)<2000 && std::abs(p.z)<500)) return false;
                    for (float u:{p.x,p.z}) h=(h^uint32_t(std::lround(u*100)))*16777619u;
                }
                if (h!=c.shape) return false;
                ways[i]=&w;
            }
        }
        return std::find(ways.begin(),ways.end(),nullptr)==ways.end();
    }
    // After load(). Same tag and ordered centimetre guard, and the tail must
    // start on the exact end node of 151530016. at() is unchanged until then.
    bool extend(const MapData& map) {
        tail=nullptr;
        const Way* found=nullptr;
        for (auto& w:map.ways) if (w.id==tailControl.id) {
            if (found || w.get("pearl")!="road" || w.closed || isRoundabout(w) || w.get("highway")!="secondary" ||
                !isDrivable(w) || w.get("oneway")!="yes" || w.get("lanes")!="2" || w.get("pearl:lanes")!="2" ||
                w.get("pearl:lane_width")!="3.4" || w.get("pearl:width")!="6.8" || w.get("surface")!="asphalt" ||
                w.get("turn:lanes")!="left|through;right" || !w.get("sidewalk").empty() || !w.get("width").empty() ||
                !w.get("layer").empty() || isBridge(w) || isTunnel(w) || w.pts.size()<2) return false;
            uint32_t h=2166136261u;
            for (Vec3 p:w.pts) {
                if (p.y!=0 || !(std::abs(p.x)<2000 && std::abs(p.z)<500)) return false;
                for (float u:{p.x,p.z}) h=(h^uint32_t(std::lround(u*100)))*16777619u;
            }
            if (h!=tailControl.shape) return false;
            found=&w;
        }
        if (!found || !ways[2]) return false;
        const auto& p=ways[2]->pts;
        if (found->pts.front().x!=p.back().x || found->pts.front().z!=p.back().z) return false;
        float len=0;
        for (size_t k=1;k<p.size();++k) len+=length(p[k]-p[k-1]);
        tailStart=2259.4f+len;
        tail=found;
        return true;
    }
    Vec3 at(float s) const {
        if (tail && s>=tailStart) {
            s-=tailStart;
            const auto& p=tail->pts;
            for (size_t k=1;k<p.size();++k) {
                Vec3 line=p[k]-p[k-1];
                float len=length(line);
                if (s<=len) return p[k-1]+line*(s/len);
                s-=len;
            }
            return p.back();
        }
        int i=s>=2259.4f?2:s>=2162.6f?1:0;
        s-=i==0?1644.28f:i==1?2162.6f:2259.4f;
        const auto& p=ways[i]->pts;
        for (size_t k=1;k<p.size();++k) {
            Vec3 line=p[k]-p[k-1];
            float len=length(line);
            if (s<=len) return p[k-1]+line*(s/len);
            s-=len;
        }
        return p.back();
    }
};

// Orders across each section, starting on the driver's side. A lamp spur
// joins the aggregate to the near kerb. A through path replaces all three
// bands. These are cuts in one surface, never a second layer over the grass.
using Finish=std::array<Material,3>;
constexpr Finish lawn{Grass,Grass,Grass}, gravel{Grass,Sand,Grass},
                 spur{Pavers,Pavers,Grass}, paved{Pavers,Pavers,Pavers};
struct Row {
    float s;
    std::array<Vec3,4> edge;
    Finish fromPrevious;
};
using Leg=std::vector<Row>;

struct Surface {
    Leg west,east;
    std::string why;  // set when the gardens or their eastern tail stand down

    template<class World> explicit Surface(const World& world) {
        Axis axis;
        if (!axis.load(world.map)) { why="eastlawn: control roads changed"; return; }
        // Walk the actual footprint in the left normal (negative signed d).
        // Its first far hit follows the slip, then the three-lane westbound
        // kerb, and picks up both rounded junction returns beside the circle.
        auto row=[&](Leg& leg,float s,Finish finish,float bend=0.f) {
            Vec3 p=axis.at(s)+up*top, n=unit(cross(up,axis.at(s+3)-axis.at(s-3)));
            auto asphalt=[&](float d) {
                Vec3 q=p+n*d;
                return world.roads.onCarriageway(q.x,q.z);
            };
            auto limit=[&](float step) {
                float d=5.6f;
                while (d>2 && d<21 && !asphalt(d+step)) d+=step;
                for (int i=0;i<10;++i) {
                    step*=.5f;
                    if (!asphalt(d+step)) d+=step;
                }
                return d;
            };
            // Distant asphalt spans chords over 14 m. Ease the outside
            // of the long east bend another 10 cm away from those chords.
            // A RoadMark reaches 3.95 m at 2723 on the approach to the junction:
            // hold the splitter turf another 0.22 m off the near kerb from 2716.5.
            float a=limit(-.5f)+.50f+.22f*std::clamp((s-2716.5f)/4,0.f,1.f), b=limit(.5f)-.54f-.10f*std::clamp((s-2375)/20,0.f,1.f);
            if (asphalt(5.6f) || a<3.75f || b>20 || b-a<2) return false;
            // Round the splitter nose over its last half width (Q_9194, 9208).
            if (float r=(b-a)*.5f, u=s-(nose-r); u>0) {
                float h=std::max(.3f,std::sqrt(std::max(0.f,r*r-u*u))), c=(a+b)*.5f;
                a=c-h;
                b=c+h;
            }
            float mid=(a+b)*.5f+bend;
            // The cap only narrows the bands inside the nose, where b-a < 1.47.
            float half=std::min(.49f+.035f*std::sin(s*.57f)+.018f*std::sin(s*1.93f),(b-a)*.3f);
            if (mid-half<=a || mid+half>=b) return false;
            Row r{s,{p+n*a,p+n*(mid-half),p+n*(mid+half),p+n*b},finish};
            auto obstructed=[&](Vec3 q) {
                int width=0;
                float path=world.paths.nearest(q,5,&width);
                return path<width*.01f+.25f || world.buildings.inside(q.x,q.z) ||
                       world.roads.onCarriageway(q.x,q.z);
            };
            int checks=int(std::ceil((b-a)*2));
            for (int k=0;k<=checks;++k) {
                float t=float(k)/checks;
                Vec3 q=r.edge[0]*(1-t)+r.edge[3]*t;
                if (obstructed(q)) return false;
                if (!leg.empty()) {
                    auto& prev=leg.back().edge;
                    if (obstructed((prev[0]*(1-t)+prev[3]*t+q)*.5f)) return false;
                }
            }
            leg.push_back(r);
            return true;
        };
        auto span=[&](Leg& leg,float end,Finish mat,float bow=0.f,float spacing=2.5f,float phase=1,float from=0) {
            float start=leg.back().s;
            int count=int(std::ceil((end-start)/spacing));
            for (int i=1;i<=count;++i) {
                float t=float(i)/count;
                // from>0 resumes a bend part way through its half wave.
                float f=from>0?std::sin(3.14159265f*(from+t*(phase-from))):std::sin(3.14159265f*t*phase);
                // Bend out before the first date, hold around the middle
                // one, turn back past the third to the next light standard.
                if (!row(leg,start+(end-start)*t,mat,bow*f*(1.38f-.38f*f*f))) return false;
            }
            return true;
        };
        struct Bay { float lamp,bow; };
        auto bays=[&](Leg& leg,std::initializer_list<Bay> measures) {
            for (auto [s,offset]:measures)
                if (!span(leg,s-.76f,gravel,offset) || !span(leg,s+.76f,spur)) return false;
            return true;
        };
        // Q_8714..8730: iron starts on the pink splitter, before the first
        // white stones. Q_8856..8904 and Q_8988..9012: plain mown noses.
        if (!row(west,1777,paved) || !span(west,1822.76f,paved) ||
            !bays(west,{{1868.2f,-1.76f},{1914,1.64f},{1960,-1.68f},{2006.2f,1.75f},
                        {2051.1f,1.59f},{2096.7f,-1.84f},{2140.2f,1.62f}}) ||
            !span(west,2176.8f,lawn) || !span(west,2178.6f,paved) || !span(west,2188.7f,lawn,0,1) ||
            !row(east,2273.3f,lawn) || !span(east,2283.3f,lawn,0,.8f) || !span(east,2285.1f,paved) ||
            !span(east,2318.9f,lawn) || !span(east,2321.1f,paved) ||
            !bays(east,{{2365,-1.83f},{2409,-1.69f},{2452,1.78f},{2496,-1.86f},
                        {2539,1.79f},{2583.5f,-1.94f},{2626.6f,1.82f}}) ||
            !span(east,2651,gravel,-1.95f,2.5f,.54f)) { // first survey ended mid-bay
            west.clear();
            east.clear();
            why="eastlawn: a garden section is blocked";
            return;
        }
        // Q_9150..9208: the stone finishes the 2651 bay to the paired standard
        // at 2671.5, weaves once more to the pair at 2715, then plain mown turf
        // runs over the splitter to a nose short of the fountain junction.
        // Rows are appended to a copy so a blocked tail drops only the tail.
        if (!axis.extend(world.map)) { why="eastlawn: way 1293795419 changed, garden ends at s 2651"; return; }
        Leg tail=east;
        // Paved pads cover the measured spread of both paired standards.
        bool ok=span(tail,2669.74f,gravel,-1.95f,2.5f,1,.54f) && span(tail,2673.26f,spur) &&
                span(tail,2713.74f,gravel,1.8f) && span(tail,2716.26f,spur) &&
                span(tail,nose-2.6f,lawn) && span(tail,nose,lawn,0,.45f);
        if (ok) east=std::move(tail);
        else why="eastlawn: garden beyond s 2651 is blocked";
    }

    // The probe uses the same four boundaries as the mesh. Both near
    // edges run east, with less than 20 m of lateral reach at the nose.
    bool sample(float x,float z,Ground& kind,float& y) const {
        if (x<275 || x>1190 || z<-230 || z>25) return false;
        const Leg& leg=x<725?west:east;
        auto it=std::lower_bound(leg.begin(),leg.end(),x-20,[](const Row& r,float u){return r.edge[0].x<u;});
        if (it!=leg.begin()) --it;
        Vec3 p{x,top,z};
        for (;it!=leg.end() && it->edge[0].x<x+20;++it) {
            if (it==leg.begin()) continue;
            auto& a=(it-1)->edge;
            auto& b=it->edge;
            auto inside=[&](Vec3 u,Vec3 v){return cross(v-u,p-u).y>=-.00001f;};
            if (!inside(a[3],a[0]) || !inside(b[0],b[3])) continue;
            for (int j=0;j<3;++j) if (inside(a[j],b[j]) && inside(b[j+1],a[j+1])) {
                kind=it->fromPrevious[j]==Grass?Ground::Grass:Ground::Paved;
                y=top;
                return true;
            }
        }
        return false;
    }
};

// Keep UVs anchored in world space, including where a new chunk starts.
// The Grass shader adds the mower grain and individual tufts. The Sand
// albedo has loose grit, unlike the coursed Stone texture of the kerb.
inline void floor(Scene& scene,const Leg& leg) {
    for (size_t first=0;first+1<leg.size();) {
        size_t last=first+1;
        while (last+1<leg.size() && leg[last+1].s-leg[first].s<=80) ++last;
        Geo g;
        auto pair=[&](size_t i,int band,Material mat) {
            const auto& r=leg[i];
            float s=r.s;
            uint32_t base=uint32_t(g.m.v.size());
            if (band<3) {
                for (int j:{band,band+1}) {
                    Vec3 p=r.edge[j];
                    float tint=1+.045f*std::sin(s*.71f+p.z*.36f)+.038f*std::sin(s*.17f-p.z*.54f);
                    Color colour=mat==Grass?Color{.50f,.695f,.25f}:mat==Sand?Color{.916f,.857f,.748f}:Color{.772f,.662f,.582f};
                    if (mat==Grass && (j==0 || j==3)) colour=colour+Color{.033f,-.021f,.006f};
                    float scale=mat==Grass?.64f:mat==Sand?.48f:.5f;
                    g.vtx(p,up,p.x*scale,p.z*scale,colour*tint,mat);
                }
            } else {
                // Short returns to the existing pavement. Extend below land
                // so the coarser road band cannot reveal daylight under it.
                bool front=band==3;
                Vec3 p=r.edge[front?0:3], n=unit(r.edge[0]-r.edge[3])*(front?1.f:-1.f);
                for (float h:{front?-.13f:top,front?top:-.13f})
                    g.vtx({p.x,h,p.z},n,s,h,{.42f,.36f,.25f},Concrete);
            }
            return base;
        };
        for (int j=0;j<5;++j) {
            Material prev=Count;
            uint32_t a=0;
            for (size_t i=first+1;i<=last;++i) {
                Material m=j<3?leg[i].fromPrevious[j]:Concrete;
                if (m!=prev) a=pair(i-1,j,m);
                uint32_t b=pair(i,j,m);
                g.quad4(a,b,b+1,a+1);
                a=b;
                prev=m;
            }
        }
        for (bool start:{true,false}) if (start?first==0:last+1==leg.size()) {
            const auto& e=leg[start?first:last].edge;
            for (int j=0;j<3;++j) {
                Vec3 a=e[start?j:j+1], b=e[start?j+1:j], down{0,-.30f,0};
                g.quad(a,b,b+down,a+down,{.48f,.416f,.303f},Concrete);
            }
        }
        scene.objects.push_back({g.finish(scene),{},0,{1,1,1},{1,1,1},0,9000});
        first=last;
    }
}

constexpr Color green{.062f,.245f,.164f}, brass{.774f,.568f,.242f};
constexpr float pitch=2.42f, change=76, reach=640;

// Square standards with a broad shoe, stepped cap and ball.
// Shared by adjacent bays. The two models have the same bounds centre.
inline Mesh standard(bool far) {
    Geo g;
    auto block=[&](float w,float lo,float hi,Color c) {
        g.box({0,(lo+hi)*.5f,0},{w,hi-lo,w},c,Metal);
    };
    if (far) {
        block(.248f,-.012f,1.41f,green);
        g.lathe({},up,{{.208f,1.365f},{.208f,1.434f},{.075f,1.49f},{0,1.598f}},green,Metal,4);
        return std::move(g.m);
    }
    block(.405f,-.012f,.05f,green);
    block(.315f,.045f,.105f,green);
    block(.232f,.096f,1.329f,green);
    block(.29f,1.321f,1.373f,green);
    block(.365f,1.368f,1.397f,brass);
    block(.415f,1.392f,1.434f,green);
    g.lathe({},up,{{.183f,1.43f},{.078f,1.478f},{.046f,1.488f},{.063f,1.535f},
                   {.048f,1.579f},{0,1.598f}},green,Metal,8);
    return std::move(g.m);
}

// One open bay along local -z. Eight pickets with collars, pointed cast
// finials and paired waist and foot rails, as visible in Q_8717 and 8856.
inline Mesh panel(bool far) {
    Geo g;
    constexpr float half=pitch*.5f-.083f;
    if (!far) {
        for (float h:{.102f,.208f,.652f,.772f})
            g.box({0,h,0},{.068f,.036f,2*half},green,Metal);
        // Pierced saltires fitted between the pairs of horizontal rails.
        for (float h:{.155f,.712f}) for (int i=-4;i<=4;++i) {
            for (float sign:{-1.f,1.f}) {
                Vec3 a{sign*.008f,h-.047f,.25f*i-.052f*sign};
                Vec3 b{sign*.008f,h+.047f,.25f*i+.052f*sign};
                Vec3 lip{0,0,.012f};
                g.quad(a-lip,a+lip,b+lip,b-lip,green,Metal);
            }
        }
    } else {
        for (float h:{.155f,.712f})
            g.quad({.014f,h-.044f,-half},{.014f,h-.044f,half},
                   {.014f,h+.044f,half},{.014f,h+.044f,-half},green,Metal);
    }
    for (int i=0;i<8;++i) {
        float z=(i-3.5f)*.25f;
        if (far) {
            // Crossed ribbons preserve the open silhouette down the road.
            for (Vec3 d:{Vec3{.025f,0,0},Vec3{0,0,.025f}}) {
                Vec3 a{0,.056f,z}, b{0,1.407f,z};
                g.quad(a-d,a+d,b+d,b-d,green,Metal);
            }
        } else {
            g.box({0,.643f,z},{.036f,1.174f,.036f},green,Metal);
            g.lathe({0,0,z},up,{{.016f,1.159f},{.047f,1.183f},{.036f,1.212f},
                                 {.016f,1.218f},{.016f,1.251f}},green,Metal,5);
            // Open spear, with daylight through the rhombus above the neck.
            Vec3 rim[]{{0,1.238f,z},{0,1.294f,z+.048f},{0,1.407f,z},{0,1.294f,z-.048f}};
            Vec3 hole[]{{0,1.268f,z},{0,1.298f,z+.027f},{0,1.361f,z},{0,1.298f,z-.027f}};
            for (int j=0;j<4;++j) g.quad(rim[j],rim[(j+1)%4],hole[(j+1)%4],hole[j],brass,Metal);
        }
    }
    return std::move(g.m);
}

inline void railing(Scene& scene,const Leg& west) {
    auto post=scene.add(standard(false)), distantPost=scene.add(standard(true));
    auto bay=scene.add(panel(false)), distantBay=scene.add(panel(true));
    auto place=[&](uint32_t detail,uint32_t distant,Vec3 p,float yaw,Vec3 scale) {
        scene.objects.push_back({detail,p,yaw,scale,{1,1,1},0,change});
        scene.objects.push_back({distant,p,yaw,scale,{1,1,1},change,reach});
    };
    auto run=[&](float start,float end) {
        std::vector<Vec3> line;
        std::vector<float> dist;
        auto add=[&](Vec3 p) {
            dist.push_back(line.empty()?0.f:dist.back()+length(p-line.back()));
            line.push_back(p);
        };
        Vec3 prev{};
        for (size_t i=0;i<west.size();++i) {
            auto& row=west[i];
            Vec3 p=row.edge[3]+unit(row.edge[0]-row.edge[3])*.31f;
            if (i && row.s>start && west[i-1].s<end) {
                auto at=[&](float s){return prev+(p-prev)*((s-west[i-1].s)/(row.s-west[i-1].s));};
                if (line.empty()) add(at(start));
                add(row.s<end?p:at(end));
            }
            prev=p;
        }
        int count=int(std::round(dist.back()/pitch));
        Vec3 a=line.front();
        size_t k=1;
        for (int j=1;j<=count;++j) {
            float s=dist.back()*(float(j)/count);
            while (k+1<dist.size() && dist[k]<s) ++k;
            Vec3 b=line[k-1]+(line[k]-line[k-1])*((s-dist[k-1])/(dist[k]-dist[k-1]));
            Vec3 d=b-a;
            float yaw=std::atan2(d.x,-d.z);
            place(post,distantPost,a,yaw,{1,1,1});
            if (j==count) place(post,distantPost,b,yaw,{1,1,1});
            place(bay,distantBay,(a+b)*.5f,yaw,{1,1,length(d)/pitch});
            a=b;
        }
    };
    run(1777.45f,2176.35f);
    run(2179.05f,2186.6f); // three final bays beyond the last cross path
}

inline void build(Scene& scene,const Surface& surface) {
    if (surface.west.empty()) return;
    floor(scene,surface.west);
    floor(scene,surface.east);
    railing(scene,surface.west);
    eastbeds::build(scene,surface);
}
} // namespace pearl::eastlawn
