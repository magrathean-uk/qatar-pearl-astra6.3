#pragma once
// The St Regis drive is one surface, including the two circles and the
// downhill arms. Rendering, wheel contact and furniture use its same cuts.
#include "MarsaGrade.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace pearl::regis {
inline constexpr int64_t court=1043268022, back=1043268023, entry=1043268024, circle=1043268025,
    fork=770048373, north=770048375, drive=1115136740, east=1115136741,
    west=1320827335, south=1320827346, link=1526267542;
inline constexpr Vec3 lower{-725.30f,1.20f,39.60f}, upper{-607.50f,12.45f,68.40f};
inline constexpr float innerLower=6.4f, innerUpper=7.5f, outerLower=15.6f, outerUpper=16.5f;
inline constexpr float kerb=.36f, lift=.14f, radians=.01745329252f;
inline bool graded(int64_t id) {
    switch (id) {
    case court: case back: case entry: case circle: case fork: case north:
    case drive: case east: case west: case south: case link: return true;
    default: return false;
    }
}
inline Vec3 radial(float degrees) {
    float a=std::remainder(degrees,360.f)*radians;
    return {std::cos(a),0,std::sin(a)};
}
inline Vec3 courtNode(int i) {
    // Keep the three mapped attachment indices, in the same winding.
    float angle=i<11 ? -150.f-270.f*i/11 : -60.f-30.f*(i-11);
    Vec3 p=upper+radial(angle)*12.f;
    return {p.x,0,p.z};
}

inline bool matches(const MapData& map) {
    // Raw survey imports and smaller synthetic maps may have only a
    // subset of the ways. Do not replace their ordinary road generator.
    int roads=0;
    bool pairedIn=false, pairedOut=false, fitted=false;
    for (const Way& w:map.ways) {
        if (graded(w.id)) ++roads;
        if (w.id==court && w.closed && w.pts.size()==14)
            fitted=length(w.pts.front()-courtNode(0))<.001f;
        if (w.pts.size()!=2) continue;
        if (w.id==marsa_span::inbound) pairedIn=std::abs(marsa_span::station(w.pts.back())-marsa_span::end)<.5f;
        if (w.id==marsa_span::outbound) pairedOut=std::abs(marsa_span::station(w.pts.front())-marsa_span::end)<.5f;
    }
    return roads==11 && fitted && pairedIn && pairedOut;
}

namespace detail {
inline float distance(Vec3 a,Vec3 b) { return std::hypot(a.x-b.x,a.z-b.z); }
inline Vec3 mix(Vec3 a,Vec3 b,float t) { return t==1 ? b : a+(b-a)*t; }
inline Vec3 rightOf(Vec3 d) { return unit(Vec3{-d.z,0,d.x}); }
inline float smooth(float t) { return t*t*(3-2*t); }
inline float landing(Vec3 p) {
    // Station along the driven chord of the lower circle. The transversal
    // at the two abutments is flat, then the whole apron tilts together.
    float s=.838f*(p.x-lower.x)+.546f*(p.z-lower.z);
    struct Knot { float s,y,slope; };
    constexpr Knot knots[]={{-24.6f,0,0},{-16.71f,.32f,.058f},{-10.88f,.645f,.046f},
        {-4.05f,.88f,.043f},{2.73f,1.24f,.052f},{10.03f,1.609f,.064f},
        {17.40f,2.257f,.108f},{25.f,3.126f,.115f}};
    if (s<=knots[0].s) return 0;
    for (size_t i=1;i<std::size(knots);++i) if (s<=knots[i].s) {
        Knot a=knots[i-1], b=knots[i];
        float d=b.s-a.s,t=(s-a.s)/d,u=1-t;
        return a.y+(b.y-a.y)*smooth(t)+d*t*u*(u*a.slope-t*b.slope);
    }
    return 3.126f+(s-25.f)*.115f;
}
struct Section { Vec3 l,r; };
inline Section cut(Vec3 p,Vec3 direction,float half=2.9f) {
    Vec3 d=rightOf(direction)*half;
    return {p-d,p+d};
}
// Exact level sections shared with the ordinary road strips. The last
// 770048373 section faces away from the fork, the other four towards it.
struct Tie {
    int64_t id;
    Vec3 p,axis;
    float half=2.9f;
    Vec3 outward() const { return id==fork ? axis : -axis; }
};
inline Tie tie(int64_t id,Vec3 a,Vec3 b,float d) {
    Vec3 t=unit(b-a);
    return {id,a+t*d,t};
}
inline const Tie ties[]={
    tie(south,{-736.44f,0,65.7f},{-730.5f,0,48.95f},4.f),
    tie(north,{-710.52f,0,11.99f},{-721.11f,0,29.5f},1.5f),
    // Mitre with the next street's tangent exactly at the mapped cut.
    {fork,{-695.37f,0,97.89f},unit(unit(Vec3{1.17f,0,6.19f})+unit(Vec3{-3.87f,0,8.96f})),3.16f},
    tie(east,{-694.35f,0,-15.45f},{-604.43f,0,38.86f},12.f),
    tie(west,{-702.04f,0,-4.70f},{-641.13f,0,31.74f},12.f)
};
enum Finish { Landing, Cream, Course, Slate, Limestone, Service };
struct Panel { Vec3 a,b,c,d; Finish finish; };
struct Rim { Vec3 a,b; bool flush; };
using Line=std::vector<Vec3>;

struct Deck {
    std::vector<Panel> panels;
    std::vector<Rim> rim;
    std::vector<Line> tops;
    // Eight-metre bins. Sampling does not allocate or search the whole map.
    static constexpr int nx=22,nz=16;
    std::array<std::vector<unsigned>,nx*nz> bins;
    static int ix(float x) { return int(std::floor((x+760)*.125f)); }
    static int iz(float z) { return int(std::floor((z+24)*.125f)); }
    void panel(Vec3 a,Vec3 b,Vec3 c,Vec3 d,Finish f) {
        unsigned id=unsigned(panels.size());
        panels.push_back({a,b,c,d,f});
        int x0=ix(std::min({a.x,b.x,c.x,d.x})), x1=ix(std::max({a.x,b.x,c.x,d.x}));
        int z0=iz(std::min({a.z,b.z,c.z,d.z})), z1=iz(std::max({a.z,b.z,c.z,d.z}));
        for (int z=z0;z<=z1;++z) for (int x=x0;x<=x1;++x) bins.at(z*nx+x).push_back(id);
    }
    bool sample(Vec3 p,float& y) const {
        int x=ix(p.x),z=iz(p.z);
        if (x<0 || x>=nx || z<0 || z>=nz) return false;
        auto hit=[&](Vec3 a,Vec3 b,Vec3 c) {
            Vec3 u=b-a,v=c-a,q=p-a;
            float den=cross(u,v).y;
            if (std::abs(den)<1.e-7f) return false;
            float s=cross(q,v).y/den,t=cross(u,q).y/den;
            if (std::min({s,t,1-s-t})<-.00008f) return false;
            y=a.y+u.y*s+v.y*t;
            return true;
        };
        for (unsigned id:bins[z*nx+x]) {
            const auto& q=panels[id];
            if (hit(q.a,q.b,q.c) || hit(q.a,q.c,q.d)) return true;
        }
        return false;
    }
    // Consecutive cross-sections use the same vertex order. Exposed edges
    // run with the pavement to their left. A mouth never acquires a kerb.
    void sew(const Line& a,const Line& b,Finish finish,bool left=true,bool right=true) {
        for (size_t i=1;i<a.size();++i) panel(a[i-1],a[i],b[i],b[i-1],finish);
        if (left) rim.push_back({b.front(),a.front(),false});
        if (right) rim.push_back({a.back(),b.back(),false});
    }
    static Line line(Section s,int n,bool apron=false) {
        Line a;
        for (int i=0;i<=n;++i) {
            Vec3 p=i==n ? s.r : mix(s.l,s.r,float(i)/n);
            if (apron) p.y=landing(p);
            a.push_back(p);
        }
        return a;
    }
    // A mouth is a chord, shared point for point with the connecting road.
    // Split the inner paving at the limestone course around each island.
    struct Arc { float a,b; int steps; bool open; };
    Line sector(bool high,Arc arc) {
        Vec3 centre=high ? upper : lower;
        float r=high ? outerUpper : outerLower, inner=high ? innerUpper : innerLower;
        Vec3 a=centre+radial(arc.a)*r,b=centre+radial(arc.b)*r;
        Line port,prev;
        for (int i=0;i<=arc.steps;++i) {
            float t=float(i)/arc.steps;
            Vec3 n=radial(i==arc.steps ? arc.b : arc.a+(arc.b-arc.a)*t);
            Vec3 out=arc.open ? mix(a,b,t) : centre+n*r;
            Vec3 in=centre+n*inner, band=centre+n*(inner+.56f);
            Line row{out,mix(out,band,.5f),band,in};
            if (!high) for (auto& p:row) p.y=landing(p);
            port.push_back(row.front());
            if (i) {
                for (int j=0;j<3;++j) {
                    Finish f=high ? Slate : Cream;
                    if (j==2 || (high && !arc.open && i%6==1)) f=high ? Limestone : Course;
                    panel(prev[j],prev[j+1],row[j+1],row[j],f);
                }
                if (!arc.open) rim.push_back({row.front(),prev.front(),high});
                rim.push_back({prev.back(),row.back(),false});
            }
            prev=std::move(row);
        }
        return port;
    }
    void approach(Line mouth) {
        std::reverse(mouth.begin(),mouth.end());
        Line prev;
        for (int i=0;i<=14;++i) {
            float t=float(i)/14;
            Line row;
            for (size_t j=0;j<mouth.size();++j) {
                float d=marsa_span::edge*(2.f*j/(mouth.size()-1)-1.f);
                Vec3 start=marsa_span::point(marsa_span::end,d);
                Vec3 p=mix(start,mouth[j],t);
                // Splay to the return lane immediately off the bridge.
                p.z-=1.2f*t*(1-t);
                p.y=landing(p);
                row.push_back(p);
            }
            if (i) sew(prev,row,i==1 ? Landing : i==2 ? Course : Cream);
            prev=std::move(row);
        }
    }
    // Cubic sections interpolate the measured road, not the camera eye.
    // Separate handles on each edge keep the tangents through the S bend.
    static Vec3 curve(Vec3 a,Vec3 b,Vec3 c,Vec3 d,float t) {
        float h=distance(b,c),u=1-t;
        Vec3 v=(c-a)*(h/(distance(a,b)+h)), w=(d-b)*(h/(distance(c,d)+h));
        if (b.y==c.y) v.y=w.y=0;
        else {
            if ((b.y-a.y)*(c.y-b.y)<=0) v.y=0;
            if ((d.y-c.y)*(c.y-b.y)<=0) w.y=0;
        }
        return mix(b,c,smooth(t))+(v*u-w*t)*(t*u);
    }
    Line climb(const Line& low,const Line& high,Line& common) {
        // Q5224..Q5284. The surveyed wheel line swings outside the mapped
        // centreline by up to 7.7 m. Both travel lanes must stay surfaced.
        const Section sections[]={
            {low.front(),low.back()},
            {{-709.10f,2.257f,46.65f},{-718.30f,2.257f,60.75f}},
            {{-704.85f,3.069f,52.42f},{-712.18f,3.069f,64.61f}},
            {{-699.70f,3.898f,56.60f},{-705.35f,3.898f,68.74f}},
            {{-693.68f,4.717f,58.79f},{-697.15f,4.717f,71.15f}},
            {{-687.83f,5.536f,59.87f},{-688.90f,5.536f,72.66f}},
            {{-682.01f,6.323f,59.74f},{-680.24f,6.323f,72.55f}},
            {{-675.95f,7.151f,59.18f},{-671.00f,7.151f,71.14f}},
            {{-670.11f,8.051f,56.42f},{-662.68f,8.051f,66.85f}},
            {{-663.50f,8.930f,52.43f},{-655.57f,8.930f,61.54f}},
            {{-655.79f,9.851f,46.19f},{-650.06f,9.851f,57.36f}},
            {{-645.36f,10.592f,41.87f},{-646.05f,10.592f,53.76f}},
            {{-637.25f,11.018f,41.99f},{-641.99f,11.018f,54.55f}},
            {{-632.57f,11.359f,44.47f},{-638.88f,11.359f,55.76f}},
            {{-627.95f,11.926f,48.80f},{-633.27f,11.926f,59.21f}},
            {{-623.88f,12.30f,52.83f},{-629.61f,12.30f,61.48f}},
            {{-621.22f,12.45f,55.58f},{-626.34f,12.45f,63.98f}},
            {high.back(),high.front()}
        };
        Line prev=low,branch;
        constexpr size_t last=std::size(sections)-1, merge=12;
        for (size_t i=0;i<last;++i) {
            auto a=sections[i ? i-1 : i],b=sections[i],c=sections[i+1],d=sections[std::min(last,i+2)];
            float len=std::max(distance(b.l,c.l),distance(b.r,c.r));
            int n=int(std::ceil(len/1.65f));
            if (i==3) branch.push_back(b.r);
            // The approaches touch for the last 22 metres. Share a
            // winding joint under the paving rather than two sliver walls.
            if (i==merge) common.push_back(b.l);
            for (int j=1;j<=n;++j) {
                auto put=[&](float t,bool band) {
                    Section s{curve(a.l,b.l,c.l,d.l,t),curve(a.r,b.r,c.r,d.r,t)};
                    if (t==1) s=c;
                    Line row=line(s,int(low.size()-1));
                    if (i==last-1 && t==1) row.assign(high.rbegin(),high.rend());
                    if (i==0) for (auto& p:row) {
                        // Continue the slight crossfall of the approach chord.
                        p.y=landing(p)+(p.y-landing(p))*smooth(t);
                    }
                    if (i==3) branch.push_back(row.back());
                    if (i>=merge) common.push_back(row.front());
                    sew(prev,row,band ? Course : i==last-1 && j>=n-1 ? Slate : Cream,i<merge,i!=3);
                    prev=std::move(row);
                };
                bool course=j==n && i+1<last && i!=3 && i+1!=merge;
                if (course) put(1-.24f/len,false);
                put(float(j)/n,course);
            }
        }
        std::reverse(common.begin(),common.end());
        std::reverse(branch.begin(),branch.end());
        return branch;
    }
    // Taper a sloping mouth into a level road. Preserve the exact edge
    // samples on the first row, including the side exit on the climbing bend.
    void arm(const Line& port,const std::vector<Section>& cuts,const Line& common={}) {
        Line prev=port;
        for (size_t k=0;k<cuts.size();++k) {
            Section end=cuts[k];
            Line next=line(end,int(port.size()-1)), start=prev;
            int n=int(std::ceil(std::max(distance(start.front(),end.l),distance(start.back(),end.r))/1.7f));
            bool shared=k==0 && !common.empty();
            if (shared) n=int(common.size())-1;
            for (int i=1;i<=n;++i) {
                float t=shared ? distance(common[0],common[i])/distance(common[0],common[n]) : float(i)/n;
                Line row;
                for (size_t j=0;j<port.size();++j) {
                    Vec3 p=mix(start[j],next[j],t);
                    // Gentle changes of gradient at both ends, constant
                    // incline through long stretches between the landings.
                    float v=t;
                    if (k==0) v-=.65f*t*(1-t)*(1-t);
                    if (k+1==cuts.size()) v+=.85f*t*t*(1-t);
                    p.y=start[j].y+(next[j].y-start[j].y)*v;
                    if (shared) {
                        p=mix(common[i],mix(start.back(),next.back(),t),float(j)/(port.size()-1));
                        p.y=common[i].y;
                    }
                    row.push_back(i==n ? next[j] : p);
                }
                sew(prev,row,shared ? (i<4 ? Slate : Cream) : k==0 && i<3 ? Cream : Service,!shared);
                prev=std::move(row);
            }
        }
    }
    // Join consecutive wall runs before offsetting. A shared mitre leaves
    // neither a gap in the retaining face nor a lip across an open turn.
    std::vector<Line> toes;
    Line fascia;
    void joinRims() {
        while (!rim.empty()) {
            Rim e=rim.back(); rim.pop_back();
            if (e.flush) { fascia.push_back(e.a); fascia.push_back(e.b); continue; }
            Line line{e.a,e.b};
            for (;;) {
                auto it=std::find_if(rim.begin(),rim.end(),[&](const Rim& r){
                    return !r.flush && (distance(line.back(),r.a)<.001f || distance(line.front(),r.b)<.001f);
                });
                if (it==rim.end()) break;
                if (distance(line.back(),it->a)<.001f) line.push_back(it->b);
                else line.insert(line.begin(),it->a);
                rim.erase(it);
            }
            bool closed=distance(line.front(),line.back())<.001f;
            Line top;
            for (size_t i=0;i<line.size();++i) {
                size_t j=i ? i-1 : closed ? line.size()-2 : i;
                size_t k=i+1<line.size() ? i+1 : closed ? 1 : i;
                Vec3 a=rightOf(line[i]-line[j]),b=rightOf(line[k]-line[i]);
                Vec3 out=(a+b)/std::max(1+dot(a,b),.2f);
                // The last span cross-section cuts both walk returns.
                if ((i==0 || i+1==line.size()) && std::abs(marsa_span::station(line[i])-marsa_span::end)<.001f)
                    out=marsa_span::across*std::copysign(1.f,marsa_span::lateral(line[i]));
                top.push_back(line[i]+out*kerb+Vec3{0,lift,0});
            }
            tops.push_back(std::move(top));
            toes.push_back(std::move(line));
        }
    }
    Deck() {
        Line arrival=sector(false,{-206,-106,14,true});
        sector(false,{-106,-76,6,false});
        Line toNorth=sector(false,{-76,-39,6,true});
        sector(false,{-39,6,9,false});
        Line ramp=sector(false,{6,87,12,true});
        sector(false,{87,102,3,false});
        Line toSouth=sector(false,{102,132,6,true});
        sector(false,{132,154,5,false});
        Line drop=sector(true,{-181,-138,12,true});
        Line toWest=sector(true,{-138,-104,6,true});
        sector(true,{-104,-94,3,false});
        Line toEast=sector(true,{-94,-54,6,true});
        sector(true,{-54,179,60,false});
        approach(arrival);
        Line common;
        Line branch=climb(ramp,drop,common);
        auto toe=[](int i) {
            const auto& t=ties[i];
            return cut(t.p,t.outward(),t.half);
        };
        arm(toSouth,{toe(0)});
        arm(toNorth,{toe(1)});
        arm(branch,{cut({-701.32f,4.14f,73.29f},{-.24f,0,1},3.5f),
                    cut({-702.30f,3.02f,79.13f},{0,0,1},3.3f),
                    cut({-701.30f,1.93f,85.83f},{.42f,0,1},3.3f),
                    cut({-696.54f,.64f,91.70f},{.46f,0,1},3.3f),toe(2)});
        arm(toEast,{cut({-604.43f,11.12f,38.86f},{-.55f,0,-1},3.65f),
                    cut({-615.8f,9.68f,31.99f},-ties[3].axis,3.25f),
                    cut(ties[3].p+ties[3].axis*14+Vec3{0,1.08f,0},-ties[3].axis),toe(3)});
        arm(toWest,{{common.back(),{-631.41f,common.back().y,35.85f}},
                    cut({-641.13f,9.32f,31.74f},{-1,0,-.76f},3.3f),
                    cut(ties[4].p+ties[4].axis*13+Vec3{0,1.18f,0},-ties[4].axis),toe(4)},common);
        joinRims();
    }
};
inline const Deck& deck() { static const Deck value; return value; }
} // namespace detail

inline bool sample(Vec3 p,float& y) {
    if (p.x< -753 || p.x> -590 || p.z< -16 || p.z>101) return false;
    if (detail::deck().sample(p,y)) return true;
    // The first road-graph chord can straddle a toe. Give it the same
    // flat run-out as the adjoining street, including at the skew mitre.
    for (const auto& tie:detail::ties) {
        Vec3 d=p-tie.p;
        float s=dot(d,tie.outward());
        if (s>=-.0001f && s<=2 && std::abs(cross(d,tie.axis).y)<=tie.half) {
            y=0;
            return true;
        }
    }
    return false;
}
inline float height(Vec3 p) { float y=0; sample(p,y); return y; }
inline bool contains(Vec3 p,float margin=0) {
    float y;
    if (sample(p,y)) return true;
    if (margin<=0 || p.x< -753-margin || p.x> -590+margin || p.z< -16-margin || p.z>101+margin) return false;
    auto near=[&](Vec3 a,Vec3 b,float r) {
        Vec3 d=b-a; d.y=0;
        float t=std::clamp(dot(p-a,d)/std::max(dot(d,d),1.e-8f),0.f,1.f);
        Vec3 delta=p-(a+d*t);
        return delta.x*delta.x+delta.z*delta.z<=r*r;
    };
    const auto& m=detail::deck();
    for (size_t i=0;i<m.toes.size();++i) {
        const auto& toe=m.toes[i];
        const auto& top=m.tops[i];
        for (size_t j=1;j<toe.size();++j) {
            if (near(toe[j-1],toe[j],margin)) return true;
            // The tip of a convex mitre projects beyond the nominal width.
            if (margin>=kerb && near(top[j-1],top[j],margin-kerb+.001f)) return true;
        }
    }
    for (size_t i=1;i<m.fascia.size();i+=2) if (near(m.fascia[i-1],m.fascia[i],margin)) return true;
    return false;
}
inline const std::vector<std::vector<Vec3>>& edges() { return detail::deck().tops; }
inline float wayLevel(const Way& w,float s) {
    if (w.id==court) return upper.y;
    for (size_t i=1;i<w.pts.size()+size_t(w.closed);++i) {
        Vec3 a=w.pts[i-1],b=w.pts[i%w.pts.size()];
        float len=detail::distance(a,b);
        if (s<=len || i+1==w.pts.size()+size_t(w.closed))
            return height(detail::mix(a,b,std::clamp(s/std::max(len,.0001f),0.f,1.f)));
        s-=len;
    }
    return 0;
}
} // namespace pearl::regis
