#pragma once
// One physical span, with two independent routing chains. See docs/MarsaSpan.md.
#include "MarsaGrade.hpp"
#include "RoadFaces.hpp"
#include <algorithm>
#include <array>

namespace pearl::marsa_span {
inline constexpr float start=-1.8f, nose=-1.f, tail=172.f, landing=178.6f, lip=9.84f, outside=10.04f;
inline constexpr Vec3 up{0,1,0};
inline constexpr Color cream{.83f,.78f,.67f}, grey{.64f,.63f,.60f}, walk{.78f,.75f,.70f};
inline constexpr Color brick{.69f,.415f,.335f}, drain{.405f,.387f,.37f}, shade{.49f,.47f,.435f};
inline constexpr Color asphalt{.325f,.327f,.334f};
inline constexpr float supports[]={17.8f,47.8f,77.8f,101.7f,132.f,162.1f,184.1f};

// Section bands use the road builder's indexed strip sink. Split normals
// at hard edges and share vertices along the grade, including chunk joins.
using Row=std::vector<Vertex>;
using Rows=std::vector<Row>;
inline std::vector<char> pairs(size_t n) {
    std::vector<char> link(n-1);
    for (size_t i=0;i+1<n;i+=2) link[i]=1;
    return link;
}
struct Section {
    float s, side;
    Vec3 c, out, normal;
    Row row;
    Section(float at,float sign) : s(at),side(sign),c(point(s,0)),out(across*side),
        normal(unit(up-axis*((height(s+.05f)-height(s-.05f))*10))) {}
    Vertex v(float d,float h,Vec3 n,Color tint,Material mat) const {
        Vec3 p=c+out*d+up*h;
        if (mat==Asphalt) return {p,n,p.x*.25f,p.z*.25f,tint,mat};
        if (std::abs(dot(n,axis))>.99f) return {p,n,d*side,h,tint,mat}; // transverse end
        float uv=mat==Pavers ? .5f : 1.f;
        return {p,n,s*uv,(d*side+h*.5f)*uv,tint,mat};
    }
    void band(float a,float h,float b,float k,Vec3 n,Color tint,Material mat=Stone) {
        row.push_back(v(a,h,n,tint,mat));
        row.push_back(v(b,k,n,tint,mat));
    }
};

// Keep the inlaid dark cross courses flush. Both their edges are deck
// samples, so no decal can float above the brick or disappear on a crest.
inline constexpr float joints[]={14.5f,30.5f,46.f,62.f,77.8f,90.f,102.f,117.2f,132.1f,147.2f,162.1f,177.2f};
inline bool jointAt(float a,float b) {
    return std::any_of(std::begin(joints),std::end(joints),[=](float j){return a<j && j<b;});
}
inline std::vector<float> stations(bool far) {
    std::vector<float> knots{start,nose,tail,landing,end};
    for (auto q:profile) if (q.s>0 && q.s<end) knots.push_back(q.s);
    if (!far) for (float s:joints) { knots.push_back(s-.21f); knots.push_back(s+.21f); }
    std::sort(knots.begin(),knots.end());
    std::vector<float> result{start};
    for (size_t k=1;k<knots.size();++k) {
        float a=knots[k-1], b=knots[k];
        int n=(b<=39 || a>=139.45f) ? 1 : int(std::ceil((b-a)/(far ? 3.8f : 2.f)));
        for (int i=1;i<n;++i) result.push_back(a+(b-a)*i/n);
        result.push_back(b);
    }
    return result;
}

// Slotted covers let into the central stone, as in Q_5079 and Q_5115.
// Cut the top course at the same stations as the dark cross courses.
template<class Sink>
void drainCovers(Sink& sink,const std::vector<float>& ss) {
    for (size_t i=1;i<ss.size();++i) {
        float a=ss[i-1], b=ss[i];
        if (a<nose || b>tail) continue;
        Rows rows;
        for (float s:{a,b}) {
            Section q(s,1);
            if (jointAt(a,b)) {
                for (int k=-5;k<=5;k++) {
                    float d=.04f*k;
                    q.band(d-.02f,walkY,d+.02f,walkY,q.normal,shade*(k%2 ? .82f : .25f),Metal);
                }
            } else q.band(-.22f,walkY,.22f,walkY,q.normal,cream*1.05f);
            rows.push_back(std::move(q.row));
        }
        strip(sink,rows,pairs(rows.front().size()));
    }
}

template<class Sink>
void surface(Sink& sink,bool far,roads_detail::RoadFaces faces={}) {
    auto ss=stations(far);
    if (!far) drainCovers(sink,ss);
    for (float side:{-1.f,1.f}) {
        Rows shell, lane, island;
        // The two haunches meet at the underside centre seam. The low
        // stone lip and recessed fascia are behind the iron fence.
        for (float s:ss) {
            Section q(s,side);
            Vec3 n=q.normal, r=q.out;
            if (far) {
                q.band(edge,0,edge,walkY,-r,grey);
                q.band(edge,walkY,edge+.24f,walkY,n,grey);
            } else {
                q.band(edge,0,edge,.105f,-r,grey*.87f);
                q.band(edge,.105f,edge+.035f,walkY,unit(n-r),grey*1.13f);
                q.band(edge+.035f,walkY,edge+.24f,walkY,n,grey*1.06f);
            }
            q.band(edge+.24f,walkY,lip,walkY,n,walk,Pavers);
            q.band(lip,walkY,lip,.33f,-r,grey);
            q.band(lip,.33f,outside,.33f,n,cream);
            if (far) q.band(outside,.33f,outside,-.94f,r,cream,Concrete);
            else {
                q.band(outside,.33f,outside,-.14f,r,cream);
                q.band(outside,-.14f,outside-.09f,-.23f,unit(r-n),shade);
                q.band(outside-.09f,-.23f,outside-.09f,-.86f,r,cream*.88f,Concrete);
                q.band(outside-.09f,-.86f,outside,-.94f,unit(r+n),grey);
            }
            q.band(outside,-.94f,0,-.94f,-n,shade,Concrete);
            shell.push_back(std::move(q.row));

            if (s>=nose && s<=tail) {
                Section m(s,side);
                m.band(divider,0,divider,.112f,r,grey);
                m.band(divider,.112f,divider-.028f,walkY,unit(r+n),cream);
                m.band(divider-.028f,walkY,far ? 0 : .22f,walkY,n,cream*1.05f);
                island.push_back(std::move(m.row));
            }
        }
        strip(sink,shell,pairs(shell.front().size()),false,{faces,8});
        strip(sink,island,pairs(6));
        if (!far) for (size_t i=1;i<shell.size();++i) {
            const auto& a=shell[i-1]; const auto& b=shell[i];
            // At the crest a car driving out across the walk can pitch
            // down past the coping as its front axle leaves the road graph.
            faces.add(a[16].p,b[16].p,a[17].p.y,b[17].p.y);
        }
        // Eastbound red clay is brighter than the weathered return.
        // The running bond follows the span, with two softly worn tracks.
        auto row=[&](float s,float from,bool joint) {
            Section q(s,side);
            Vec3 n=q.normal;
            if (from>=landing) q.band(0,0,edge,0,n,asphalt,Asphalt);
            else {
                Color red=brick*(side>0 ? 1.f : .84f);
                if (joint) red=drain*.86f;
                if (from>=nose && from<tail) q.band(0,0,.72f,0,n,drain*1.17f,Stone);
                else q.band(0,0,.72f,0,n,red,Pavers);
                q.band(4.53f,0,edge,0,n,drain,Stone);
                if (far) q.band(.72f,0,4.53f,0,n,red,Pavers);
                else {
                    for (float d:{.72f,2.26f,3.06f,3.86f,4.53f}) {
                        float wear=(d==2.26f || d==3.86f) ? .92f : 1.f;
                        q.row.push_back(q.v(d,0,n,red*wear,Pavers));
                    }
                }
            }
            return std::move(q.row);
        };
        auto flush=[&] {
            if (lane.empty()) return;
            auto link=pairs(lane.front().size());
            if (link.size()>4) std::fill(link.begin()+4,link.end(),1); // continuous wheel tracks
            strip(sink,lane,link);
            lane.clear();
        };
        bool last=false;
        for (size_t i=1;i<ss.size();++i) {
            float a=ss[i-1], b=ss[i];
            bool joint=!far && jointAt(a,b);
            if (joint!=last || a==nose || a==tail || a==landing) flush();
            if (lane.empty()) lane.push_back(row(a,a,joint));
            lane.push_back(row(b,a,joint));
            last=joint;
        }
        flush();
    }
    // Close both ends of the central kerb and the exposed slab ends.
    for (float s:{nose,tail,start,end}) {
        bool median=s==nose || s==tail;
        float d=median ? divider : outside, low=median ? 0 : -.94f;
        Vec3 n=(s==nose || s==start) ? -axis : axis;
        Rows rows;
        for (float sign:{-1.f,1.f}) {
            Section q(s,sign);
            q.band(d,low,d,median ? .112f : 0,n,cream);
            if (median) q.band(d,.112f,d-.028f,walkY,n,cream);
            rows.push_back(std::move(q.row));
        }
        strip(sink,rows,pairs(rows.front().size()));
        if (!median) for (float sign:{-1.f,1.f}) {
            Section a(s,sign), b(s,sign);
            a.band(lip,walkY,lip,.33f,n,grey);
            b.band(outside,walkY,outside,.33f,n,grey);
            strip(sink,Rows{a.row,b.row},pairs(2));
        }
    }
}

// The height of each rectangular pier includes its broad capital. Taper
// the foot down to a darker waterline and carry it below the water plane.
template<class Sink>
void piers(Sink& sink) {
    for (float s:supports) for (float side:{-1.f,1.f}) {
        Vec3 p=point(s,side*7.92f);
        Rows rows;
        for (auto [y,w,t]:std::initializer_list<std::array<float,3>>{
                 {-2.4f,1.42f,.57f},{-1.26f,1.42f,.69f},{-1.15f,1.3f,.80f},
                 {p.y-1.1f,1.3f,.92f},{p.y-.87f,1.62f,1.f},{p.y-.66f,1.62f,1.f}}) {
            Row row;
            for (Vec3 n:{axis,across,-axis,-across}) for (float d:{-1.f,1.f}) {
                Vec3 a=p+(n+cross(n,up)*d)*w;
                a.y=y;
                row.push_back({a,n,w*d,y,cream*t,Concrete});
            }
            rows.push_back(std::move(row));
        }
        strip(sink,rows,pairs(8));
    }
}

// Keep the routing chains, junctions and their numbers. Capture the exact
// arm cross-sections before handing the remaining west rows back to Roads.
struct Span {
    struct Mouth { Vec3 inner,outer,out; };
    struct Arm { int chain=-1; Mouth west,east; } in,back;
    void note(const Way& w,int ci) {
        if ((w.id==inbound || w.id==outbound) && w.pts.size()==2 &&
            std::abs(station(w.pts[w.id==inbound ? 0 : 1]))<.5f &&
            std::abs(station(w.pts[w.id==inbound ? 1 : 0])-end)<.5f)
            (w.id==inbound ? in : back).chain=ci;
    }
    bool paired() const { return in.chain>=0 && back.chain>=0 && in.chain!=back.chain; }
    bool covers(Vec3 p,float margin=0) const {
        if (!paired() || p.x < -936-margin || p.x > -744+margin) return false;
        float s=station(p);
        return s>=start && s<=end && std::abs(lateral(p))<=outside+margin;
    }
    static bool carriageway(Vec3 p) {
        float s=station(p), d=std::abs(lateral(p));
        return d<edge && (s<nose || s>tail || d>divider) && std::abs(height(s)-p.y)<2;
    }
    template<class TV>
    void trim(int ci,std::vector<TV>& rows) {
        if (!paired() || (ci!=in.chain && ci!=back.chain) || rows.empty()) return;
        Arm& arm=ci==in.chain ? in : back;
        bool reverse=station(rows.front().p)>station(rows.back().p);
        if (reverse) std::reverse(rows.begin(),rows.end());
        auto mouth=[&](const TV& v) {
            Vec3 n=v.r*((ci==in.chain)==reverse ? -1.f : 1.f);
            return Mouth{v.p-n*v.hw,v.p+n*v.hw,n};
        };
        if (station(rows.back().p)>end) arm.east=mouth(rows.back());
        while (!rows.empty() && station(rows.back().p)>-4) rows.pop_back();
        if (rows.size()>1) {
            // frameAt tags the row just before a way boundary with the
            // following road. The last retained row is on the level street.
            rows.back().road=rows[rows.size()-2].road;
            rows.back().hw=rows[rows.size()-2].hw;
            arm.west=mouth(rows.back());
        }
        if (reverse) std::reverse(rows.begin(),rows.end());
    }
    template<class Sink>
    void apron(Sink& sink,bool east) const {
        float s=east ? end : start;
        Mouth a=east ? in.east : in.west, b=east ? back.east : back.west;
        if (!dot(a.out,a.out) || !dot(b.out,b.out)) return;
        Vec3 middle=(a.inner+b.inner)*.5f, front=east ? -axis : axis;
        Vec3 tip=middle+front*(east ? .58f : 1.3f);
        for (float side:{-1.f,1.f}) {
            Mouth target=side>0 ? a : b;
            Rows rows;
            for (bool arm:{false,true}) {
                Vec3 n=arm ? target.out : across*side;
                Vec3 c=arm ? tip : point(s,0), e=arm ? target.outer : point(s,side*edge);
                Vec3 i=arm ? target.inner : point(s,side*1.4f);
                Vec3 k=e+n*(arm ? .015f : .035f)+up*(arm ? .12f : walkY);
                Vec3 r=e+n*.24f+up*(arm ? .124f : walkY);
                Vec3 p=arm ? e+n*2.24f+up*.154f : point(s,side*outside,walkY);
                Row row;
                auto add=[&](Vec3 v,Vec3 normal,Color colour,Material mat) {
                    row.push_back({v,normal,station(v)*.5f,(lateral(v)+v.y*.5f)*.5f,colour,mat});
                };
                for (Vec3 v:{c,i,e}) row.push_back({v,up,v.x*.25f,v.z*.25f,asphalt,Asphalt});
                add(e,-n,grey*.87f,Stone); add(k,-n,grey,Stone);
                add(k,up,grey,Stone); add(r,up,grey,Stone);
                Color paving=arm ? Color{.8f,.62f,.52f} : walk;
                add(r,up,paving,Pavers); add(p,up,paving,Pavers);
                add(p,n,grey,Concrete); add({p.x,-.25f,p.z},n,shade,Concrete);
                rows.push_back(std::move(row));
            }
            strip(sink,rows,{1,1,0,1,0,1,0,1,0,1});
            // Return the two inner kerbs around the end of the existing
            // paved island. Leave a clear, level throat to the divider.
            rows.clear();
            for (bool arm:{false,true}) {
                Vec3 n=arm ? target.out : front, e=arm ? target.inner : tip;
                Vec3 k=e-n*.015f+up*.12f, r=e-n*.24f+up*.124f;
                Vec3 p=arm ? e-n*2.24f+up*.154f : middle+up*.14f;
                rows.push_back({{e,n,0,0,grey,Stone},{k,n,0,.12f,grey,Stone},
                                {k,up,0,0,grey,Stone},{r,up,.24f,0,grey,Stone},
                                {r,up,0,0,walk,Pavers},{p,up,.4f,.2f,walk,Pavers}});
            }
            strip(sink,rows,pairs(6));
        }
    }
    template<class Sink>
    void build(Sink& detail,Sink& far,roads_detail::RoadFaces faces) const {
        if (!paired()) return;
        surface(detail,false,faces);
        surface(far,true);
        for (Sink* sk:{&detail,&far}) {
            apron(*sk,false);
            apron(*sk,true);
            piers(*sk);
        }
    }
};
} // namespace pearl::marsa_span
