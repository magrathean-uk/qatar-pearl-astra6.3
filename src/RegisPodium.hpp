#pragma once
#include "Geo.hpp"
#include "RegisDrive.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <utility>
#include <vector>

// St Regis, Marsa Arabia. Coordinates are world metres. The road owns the
// kerb and both circular carriageways, including their exposed vertical faces.
namespace pearl::regispodium {
using Line=std::vector<Vec3>;
constexpr Vec3 up{0,1,0};
constexpr float level=regis::upper.y;
constexpr Color slate{.355f,.374f,.37f}, blush{.765f,.67f,.565f},
    shell{.865f,.795f,.68f}, ochre{.88f,.716f,.485f}, iron{.121f,.116f,.105f},
    turf{.296f,.464f,.189f}, myrtle{.236f,.369f,.153f}, bark{.389f,.281f,.197f};
inline Vec3 flat(Vec3 p,float y=0) { return {p.x,y,p.z}; }
inline float span(Vec3 a,Vec3 b) { return length(flat(b-a)); }
inline Vec3 side(Vec3 d) { return unit({-d.z,0,d.x}); }
inline void place(Scene& s,uint32_t mesh,Vec3 p={},float yaw=0,float limit=1000,
                  Vec3 scale={1,1,1},Color tint={1,1,1},float roll=0) {
    s.objects.push_back({mesh,p,yaw,scale,tint,0,limit,0,roll});
}

// Identify each run by an end in the survey rather than by the order the
// road mesher happens to visit the different arms. Cuts use actual vertices.
inline const Line& run(float x,float z) {
    const auto& edges=regis::edges();
    Vec3 p{x,0,z};
    return *std::min_element(edges.begin(),edges.end(),[&](const Line& a,const Line& b) {
        return span(p,a.front())<span(p,b.front());
    });
}
inline size_t cut(const Line& line,float x,float z) {
    Vec3 p{x,0,z};
    return size_t(std::min_element(line.begin(),line.end(),[&](Vec3 a,Vec3 b) {
        return span(p,a)<span(p,b);
    })-line.begin());
}
inline Line part(const Line& l,size_t a,size_t b) {
    Line r(l.begin()+std::min(a,b),l.begin()+std::max(a,b)+1);
    if(a>b) std::reverse(r.begin(),r.end());
    return r;
}
struct Site {
    const Line &west=run(-611,52), &lawn=run(-693,4), &east=run(-597,55),
               &median=run(-686,-6), &fork=run(-732,63), &rise=run(-692,98);
    size_t w=cut(west,-626.8f,39.2f), m=cut(median,-623.4f,31.56f),
           e=cut(east,-616.8f,27.2f), r=cut(rise,-633.7f,59.4f);
    Vec3 bend{-635.45f,level,67.86f}, rear{-646.51f,level,95.15f};
};

// One mutually exclusive tessellation for the setts and the interlaced
// rose-stone bands. Work in the local plane for small joints near the ring.
inline void face(Geo& g,const Line& poly,Color tint,Material mat) {
    if(poly.size()<3) return;
    float uv=mat==Pavers?.55f:.38f;
    uint32_t first=uint32_t(g.m.v.size());
    for(Vec3 p:poly) g.vtx(p,up,p.x*uv,p.z*uv,tint,mat);
    for(uint32_t i=2;i<poly.size();++i) {
        float area=cross(poly[i-1]-poly[0],poly[i]-poly[0]).y;
        if(std::abs(area)<1.e-8f) continue;
        if(area>0) g.tri3(first,first+i-1,first+i);
        else g.tri3(first,first+i,first+i-1);
    }
}
inline Line split(Line& poly,Vec3 axis,float limit) {
    Line below,above;
    if(poly.empty()) return below;
    Vec3 a=poly.back();
    float u=dot(a-regis::upper,axis)-limit;
    for(Vec3 b:poly) {
        float v=dot(b-regis::upper,axis)-limit;
        if((u<0)!=(v<0)) {
            Vec3 hit=a+(b-a)*(u/(u-v));
            below.push_back(hit);
            above.push_back(hit);
        }
        (v<0?below:above).push_back(b);
        a=b; u=v;
    }
    poly.swap(above);
    return below;
}
// A short return of travertine and a dark recessed joint follow each
// wall to its corner. Cut them out of the field before laying the star.
inline void sill(Geo& g,std::vector<Line>& fields,Vec3 a,Vec3 b) {
    Vec3 tangent=unit(b-a),normal=side(tangent);
    float u=dot(a-regis::upper,tangent),v=dot(a-regis::upper,normal);
    std::vector<Line> next;
    auto keep=[&](Line p){ if(p.size()>=3) next.push_back(std::move(p)); };
    for(auto& f:fields) {
        auto far=[&](Vec3 axis,float limit) {
            return std::all_of(f.begin(),f.end(),[&](Vec3 p){return dot(p-regis::upper,axis)>limit;});
        };
        if(far(normal,v+.50f) || far(-normal,-v+.12f) ||
           far(tangent,u+span(a,b)) || far(-tangent,-u)) {
            keep(std::move(f));
            continue;
        }
        keep(split(f,tangent,u));
        Line strip=split(f,tangent,u+span(a,b));
        keep(std::move(f));
        keep(split(strip,normal,v-.12f));
        face(g,split(strip,normal,v+.092f),slate*.75f,Stone);
        face(g,split(strip,normal,v+.47f),blush*.94f,Stone);
        face(g,split(strip,normal,v+.50f),slate*.87f,Stone);
        keep(std::move(strip));
    }
    fields.swap(next);
}
inline void pattern(Geo& g,const Line& ring) {
    auto indices=Geo::triangulate(ring);
    for(size_t k=0;k<indices.size();k+=3) {
        std::vector<Line> fields{{ring[indices[k]],ring[indices[k+1]],ring[indices[k+2]]}};
        constexpr Vec3 walls[]={{-605.46f,0,32.18f},{-576.90f,0,47.68f},
            {-579.84f,0,67.66f},{-581.263f,0,67.3f},{-591.83f,0,109.55f},{-636,0,89.5f}};
        for(size_t i=1;i<std::size(walls);++i) sill(g,fields,walls[i-1],walls[i]);
        // Three overlapping squares give the two rows of interlocking
        // points visible from above. Continue the cuts beneath the canopy.
        for(int j=0;j<12;++j) {
            Vec3 n=regis::radial(8.8f+30*j);
            std::vector<Line> next;
            for(auto& field:fields) {
                Line inner=split(field,n,12.86f);
                Line ribbon=split(field,n,13.72f);
                if(inner.size()>=3) next.push_back(std::move(inner));
                if(field.size()>=3) next.push_back(std::move(field));
                if(ribbon.size()<3) continue;
                // The transverse saw cuts also break up the tint of long
                // lengths of limestone without any surface overlays.
                Vec3 along=side(n);
                float first=48;
                for(Vec3 p:ribbon) first=std::min(first,dot(p-regis::upper,along));
                for(float s=2.25f*std::floor(first/2.25f);!ribbon.empty();s+=2.25f) {
                    Line tile=split(ribbon,along,s);
                    if(tile.size()>=3) face(g,tile,blush*(.986f+.032f*std::sin(s)),Stone);
                    Line joint=split(ribbon,along,s+.018f);
                    if(joint.size()>=3) face(g,joint,blush*.76f,Stone);
                }
            }
            fields.swap(next);
        }
        for(auto& f:fields) face(g,f,slate,Pavers);
    }
}

// Wall seen from the road or lower garden. A shoulder that has already
// reached the deck needs no duplicate wall behind the road's kerb.
inline void backing(Geo& g,const Line& foot,float height) {
    for(size_t i=1;i<foot.size();++i) {
        Vec3 a=foot[i-1],b=foot[i];
        if(a.y>=height && b.y>=height) continue;
        if(a.y>=height || b.y>=height) {
            Vec3 at=a+(b-a)*((height-a.y)/(b.y-a.y));
            if(a.y<height) g.tri(a,at,flat(a,height),ochre,Stucco);
            else g.tri(at,b,flat(b,height),ochre,Stucco);
        } else g.quad(a,b,flat(b,height),flat(a,height),ochre,Stucco,.32f,.32f);
    }
}
inline void apron(Scene& s,const Site& site) {
    Geo g;
    auto border=[&](Line& ring,Line edge) {
        backing(g,edge,level);
        for(Vec3 p:edge) ring.push_back(flat(p,level));
    };
    // Match the 60 and 3 flush facets of RegisDrive. The fillet closes
    // to zero at each kerb nose. Nothing runs beneath the travelled surface.
    auto arc=[&](Line& ring,float a,float b,int count) {
        Vec3 last,prev,outer;
        for(int i=0;i<=count;++i) {
            Vec3 n=regis::radial(i==count?b:a+(b-a)*(float(i)/count));
            Vec3 p=regis::upper+n*regis::outerUpper;
            float width=i==0 || i==count ? 0.f : count==3?.32f:1.15f;
            Vec3 q=p+n*(width*.78f),r=p+n*width;
            if(i) {
                bool light=i%6==1;
                face(g,{last,p,q,prev},light?blush:slate,light?Stone:Pavers);
                face(g,{prev,q,r,outer},blush*1.04f,Stone);
            }
            ring.push_back(r);
            last=p; prev=q; outer=r;
        }
    };
    Line main;
    border(main,part(site.east,site.e,0));
    arc(main,-54,179,60);
    border(main,part(site.rise,site.rise.size()-1,site.r));
    // Run into the recessed doors behind the arch, the north pavilion,
    // and the full depth of the two corner towers on the south return.
    Line wall{main.back(),site.bend,site.rear,{-588.05f,level,115.4f},
              {-575.25f,level,68.82f},{-571.65f,level,45.42f},{-602.6f,level,28.4f},
              {-606.7f,level,16.35f},{-612.52f,level,16.35f},main.front()};
    main.insert(main.end(),wall.begin()+1,wall.end()-1);
    for(Vec3& p:wall) p.y=-.22f;
    backing(g,wall,level);
    pattern(g,main);

    Line returnWalk;
    border(returnWalk,part(site.west,site.w,0));
    arc(returnWalk,-104,-94,3);
    border(returnWalk,part(site.median,site.median.size()-1,site.m));
    backing(g,{{returnWalk.back().x,-.22f,returnWalk.back().z},
               {returnWalk.front().x,-.22f,returnWalk.front().z}},level);
    pattern(g,returnWalk);
    place(s,g.finish(s));
}

// Connect unlike station spacings without interpolating across the bends
// of either boundary. A shared point at a pointed end needs only one face.
inline std::vector<float> stations(const Line& edge) {
    std::vector<float> d(edge.size());
    for(size_t i=1;i<edge.size();++i) d[i]=d[i-1]+span(edge[i-1],edge[i]);
    return d;
}
inline void bank(Geo& g,const Line& a,const Line& b) {
    auto t=stations(a),u=stations(b);
    bool pointed=span(a.back(),b.back())<.001f;
    size_t i=0,j=0;
    while(i+1<a.size() || j+1<b.size()) {
        Vec3 p=a[i],q=b[j];
        // Advance the closer segment midpoint. On the last shared tip,
        // finish the curved boundary before closing back to the ridge.
        bool first=j+1==b.size() || (i+1<a.size() &&
            ((pointed && j+2==b.size()) || (t[i]+t[i+1])*u.back()<(u[j]+u[j+1])*t.back()));
        Vec3 r=first?a[++i]:b[++j];
        float area=cross(q-p,r-p).y;
        if(std::abs(area)<.00001f) continue;
        if(area<0) std::swap(p,q);
        g.tri(p,q,r,turf,Grass);
    }
}
inline Line soil(Line edge) {
    for(Vec3& p:edge) p.y-=.085f;
    return edge;
}

// The planting sits on these same triangles, including the steep return
// to the service road. Use the highest garden surface at the walled terrace.
inline float ground(const Mesh& m,Vec3 p) {
    float y=-100;
    for(size_t i=0;i<m.i.size();i+=3) {
        const Vertex& v=m.v[m.i[i]];
        if(v.mat!=Grass) continue;
        Vec3 a=v.p,b=m.v[m.i[i+1]].p-a,c=m.v[m.i[i+2]].p-a;
        float d=cross(b,c).y;
        if(d<.000001f) continue;
        float u=cross(p-a,c).y/d,w=cross(b,p-a).y/d;
        if(u>=-.00001f && w>=-.00001f && u+w<=1.00001f)
            y=std::max(y,a.y+b.y*u+c.y*w);
    }
    return y;
}
inline void northLawn(Geo& g,const Site& site) {
    // Broad green inside the bend, sloping down to the lower circle.
    Line a=soil(site.lawn);
    size_t point=cut(a,-638.1f,41.48f);
    Line ridge{{-698.9f,.015f,9.2f},{-696.8f,1.08f,22.5f},{-691.5f,2.86f,33.1f},
               {-681.8f,4.95f,40.8f},{-671.5f,6.56f,41.7f},{-660.5f,8.13f,38.6f},
               {-651.6f,8.89f,36.85f},{-643.7f,10.14f,39.1f},a[point]};
    bank(g,part(a,0,point),ridge);
    // Split before the long outside return so the cross sections do not
    // cut back across the crook at the foot of the S.
    size_t low=cut(a,-709.2f,44.9f),high=cut(a,-670.4f,56.2f);
    bank(g,part(a,a.size()-1,low),part(ridge,0,2));
    bank(g,part(a,low,high),part(ridge,2,4));
    bank(g,part(a,high,point),part(ridge,4,ridge.size()-1));
    // The thin garden between the two service ramps meets the pavilion.
    bank(g,soil(part(site.west,site.west.size()-1,site.w)),soil(part(site.median,0,site.m)));
    Line shoulder=soil(part(site.east,site.e,site.east.size()-1));
    Line rear{{-612.52f,level,16.35f},{-626.8f,6.92f,11.1f},{-643,3.65f,1.5f},
              {-660.8f,.61f,-8.15f},{-677.8f,.01f,-16.85f}};
    bank(g,shoulder,rear);
    // Return to the wing plinth. Close the back even when the upper
    // galleries are culled before the terrain comes into view.
    for(size_t i=1;i<rear.size();++i) {
        Vec3 p=rear[i-1],q=rear[i];
        g.quad(flat(p,-.18f),flat(q,-.18f),q,p,ochre,Stucco,.29f,.29f);
    }
}
inline void lowerBanks(Geo& g,const Site& site) {
    Line a=soil(site.fork);
    size_t bend=cut(a,-705.3f,71.3f);
    Vec3 heel{-712.5f,.04f,74.8f};
    bank(g,part(a,0,bend),{{-730,.01f,64},{-721.4f,.055f,64.25f},heel});
    bank(g,part(a,bend,a.size()-1),{heel,{-711.1f,.02f,88},{-706,.01f,98}});
    // Keep the bridge walks and the little gatehouses on their own slab.
    const Line& n=run(-714,11);
    const Line& w=run(-752,35);
    bank(g,soil(part(n,0,cut(n,-739,24))),{{-717.5f,.01f,10},{-729,.05f,14},{-739,.01f,20}});
    bank(g,soil(part(w,cut(w,-746.7f,39.9f),w.size()-1)),
         {{-750,.01f,44},{-744.7f,.02f,52},{-741.6f,.015f,60.2f}});
}
inline void southGarden(Geo& g,const Site& site) {
    // The raised shrub bed and louvred service room behind the railing in
    // Q_5244. The north-west corner of the cap is visible at X -660, Z 69.
    Line a=soil(site.rise);
    size_t fork=cut(a,-697.3f,73.2f), corner=cut(a,-656.5f,62.7f);
    Line rim{{-660.55f,7.54f,69.38f},{-648.65f,9.77f,59.42f},
             {-637.81f,11.37f,64.48f},flat(site.bend,11.82f)};
    Line shoulder{{-685,.02f,98},{-686.6f,2.85f,89.1f},{-689.4f,4.22f,82.7f}};
    Line slope{shoulder.back(),{-680.4f,5.15f,81.92f},{-669.7f,6.31f,77.32f},rim.front()};
    bank(g,part(a,0,fork),shoulder);
    bank(g,part(a,fork,corner),slope);
    bank(g,part(a,corner,site.r),rim);
    Line back{rim.front(),{-656.92f,6.82f,81.44f},{-656.26f,6.37f,92.37f},
              flat(site.rear,6.24f)};
    bank(g,{shoulder.back(),slope[1],slope[2],rim.front(),back[1],back[2],back[3]},
         {shoulder.front(),{-678.34f,.02f,95.76f},{-667.55f,.01f,91.15f},
          {-663.7f,.01f,87.4f},{-661.3f,.02f,95.1f},{-646.51f,.01f,100.14f}});
    Line wall{back[3],back[2],back[1]};
    wall.insert(wall.end(),rim.begin(),rim.end());
    constexpr float bed=12.30f;
    std::reverse(wall.begin(),wall.end());
    backing(g,wall,bed);
    for(Vec3& p:wall) p.y=bed;
    g.polygon(wall,turf,Grass);
    g.sweep(wall,{{-.134f,-.185f},{.134f,-.185f},{.134f,.12f},{-.134f,.12f}},
            ochre,Stone,false,true,true);
    g.sweep(wall,{{-.08f,-.245f},{.08f,-.245f},{.08f,-.188f},{-.08f,-.188f}},
            ochre*.62f,Stone,false,true,true);
    // Drip moulding below the outer corner of the garden. Stop it short
    // of the open return, as seen above the iron crests on the climb.
    Vec3 cornerAt=flat(rim.front(),11.59f);
    Line moulding{cornerAt+unit(flat(rim[1]-rim[0]))*8.68f,cornerAt,
                  cornerAt+unit(flat(back[1]-back[0]))*.41f};
    g.sweep(moulding,{{-.05f,0},{.17f,0},{.17f,.08f},{-.05f,.08f}},ochre,Stone,false,true,true);
    // Recessed horizontal grille on the outer face returning south.
    Vec3 axis=unit(flat(back[1]-back[0]));
    Vec3 start=flat(back[0],9.36f)+axis*.85f+side(axis)*.018f;
    Vec3 end=start+axis*7.75f;
    g.quad(start,end,end+up*1.52f,start+up*1.52f,ochre*.47f,Metal);
    for(int i=0;i<=15;++i) {
        Vec3 d=up*(.098f*i+.03f)+side(axis)*.042f;
        g.beam(start+d,end+d,.074f,.047f,ochre,Metal);
    }
}

constexpr float bay=1.56f;
inline uint32_t railing(Scene& s,float grade) {
    Geo g;
    constexpr Color edge{.206f,.172f,.121f};
    // Eight narrow arches between paired square standards. The two beads
    // on each picket read separately against sunlit limestone at eye level.
    for(float x:{.032f,bay-.032f}) {
        g.box({x,.452f,0},{.049f,.972f,.056f},iron,Metal);
        g.box({x,.085f,0},{.061f,.18f,.071f},iron,Metal);
        g.box({x,.875f,0},{.059f,.046f,.068f},edge,Metal);
        g.lathe({x,.93f,0},up,{{.017f,0},{.041f,.031f},{.039f,.069f},
                               {.021f,.096f},{0,.102f}},iron,Metal,7);
    }
    for(float h:{.036f,.856f,.909f})
        g.box({bay*.5f,h,0},{bay-.045f,h==.909f?.032f:.021f,.042f},iron,Metal);
    constexpr float pitch=(bay-.064f)/8;
    for(int i=0;i<8;++i) {
        float x=.032f+i*pitch;
        if(i) {
            g.box({x,.372f,0},{.018f,.702f,.02f},iron,Metal);
            g.box({x,.109f,0},{.025f,.164f,.028f},iron,Metal);
            g.sphere({x,.641f,0},{.036f,.056f,.035f},iron,Metal,5,3);
        }
        Vec3 p,q;
        for(int k=0;k<=6;++k) {
            float a=regis::radians*(180-30*k);
            Vec3 d{std::cos(a),std::sin(a),0};
            Vec3 centre{x+pitch*.5f,.682f,0};
            Vec3 r=centre+Vec3{pitch*.5f*d.x,.155f*d.y,0};
            Vec3 lo=r-d*.0095f,hi=r+d*.0095f;
            if(k) g.quad(p,q,hi,lo,iron,Metal);
            p=lo; q=hi;
        }
        g.sphere({x+pitch*.5f,.869f,0},{.035f,.041f,.034f},iron,Metal,5,3);
    }
    // Pre-shear the repeated panel to keep the bars near plumb. Final roll
    // accounts only for the residual slope and meets the next bay exactly.
    for(auto& v:g.m.v) {
        v.p.y+=grade*v.p.x;
        v.n=unit(v.n-Vec3{grade*v.n.y,0,0});
    }
    return g.finish(s);
}
inline Vec3 along(const Line& path,const std::vector<float>& d,float t) {
    if(t<=0) return path.front();
    if(t>=d.back()) return path.back();
    size_t i=size_t(std::upper_bound(d.begin(),d.end(),t)-d.begin());
    return path[i-1]+(path[i]-path[i-1])*((t-d[i-1])/(d[i]-d[i-1]));
}
inline uint32_t pier(Scene& s) {
    Geo g;
    g.box({0,.272f,0},{.419f,1.496f,.419f},ochre,Stucco);
    g.box({0,.016f,0},{.479f,.269f,.479f},blush,Stone);
    g.box({0,.935f,0},{.453f,.062f,.453f},shell,Stone);
    g.box({0,1.045f,0},{.498f,.097f,.498f},shell,Stone);
    g.box({0,1.119f,0},{.405f,.052f,.405f},blush,Stone);
    return g.finish(s);
}
inline uint32_t delineator(Scene& s) {
    Geo g;
    g.lathe({},up,{{.125f,-.027f},{.125f,.017f},{.082f,.034f},{.051f,.081f},
                   {.032f,.088f}},iron,Tyre,12);
    g.lathe({},up,{{.037f,.062f},{.033f,.882f},{.027f,.893f},{0,.893f}},
            {.962f,.941f,.862f},Paint,10);
    return g.finish(s);
}
inline void rails(Scene& s,const Site& site) {
    std::array<uint32_t,3> panel{railing(s,-.132f),railing(s,0),railing(s,.132f)};
    auto column=pier(s),peg=delineator(s);
    auto fence=[&](const Line& source,size_t first,size_t last) {
        Line edge=part(source,first,last);
        auto d=stations(edge);
        auto point=[&](float t,float inset) {
            Vec3 n=side(along(edge,d,t+.23f)-along(edge,d,t-.23f));
            return along(edge,d,t)-n*inset;
        };
        float len=d.back();
        for(float t:{0.f,len}) {
            Vec3 u=point(t+.2f,0)-point(t-.2f,0);
            place(s,column,point(t,-.04f),std::atan2(u.z,u.x),500);
        }
        int bays=int(std::round((len-.385f)/bay));
        Vec3 a=point(.1925f,.085f);
        for(int i=1;i<=bays;++i) {
            Vec3 b=point(.1925f+(len-.385f)*i/bays,.085f),v=b-a;
            float width=span(a,b);
            int k=v.y>.066f*width?1:v.y<-.066f*width?-1:0;
            float dy=k*.132f*bay,dx=std::sqrt(dot(v,v)-dy*dy);
            float roll=std::atan2(dy,dx)-std::atan2(v.y,width);
            place(s,panel[1+k],a,std::atan2(v.z,v.x),285,{dx/bay,1,1},{1,1,1},roll);
            a=b;
        }
        // White flexible posts on the unrailed run-out of the shoulder.
        // The centre of the filmed road remains available to traffic.
        auto path=stations(source);
        for(float t=path[first]-1.15f;t>1.3f && t>path[first]-12;t-=2.63f) {
            Vec3 n=side(along(source,path,t+.15f)-along(source,path,t-.15f));
            place(s,peg,along(source,path,t)-n*.176f,0,188);
        }
    };
    const Line &a=site.lawn,&b=site.fork,&c=site.rise;
    fence(a,cut(a,-638.78f,41.36f),cut(a,-709.18f,44.88f));
    fence(b,cut(b,-723.7f,56.4f),cut(b,-706.3f,68.76f));
    fence(c,cut(c,-695.9f,71.8f),cut(c,-631.6f,60.63f));
    // The uphill side continues on the far lip of the branching lane
    // in Q_5264. Return along that kerb, never across the opening.
    const Line& gallery=site.west;
    fence(gallery,cut(gallery,-618.95f,45.73f),cut(gallery,-640.35f,27.98f));
}

// Fronds use only the feather quadrant of the existing branch atlas. The
// folded spine follows the tangent through the arch down to each hanging tip.
inline void feather(Geo& g,Vec3 root,Vec3 dir,float lift,float bend,float len,float width,Color c) {
    auto first=uint32_t(g.m.v.size());
    Vec3 mid=root;
    for(int i=0;i<=6;++i) {
        float t=i/6.f,angle=lift-bend*t*t;
        Vec3 tangent=dir*std::cos(angle)+up*std::sin(angle);
        Vec3 across=side(dir),front=cross(across,tangent);
        for(int k=-1;k<=1;++k) {
            Vec3 p=mid+across*(width*.5f*k)-front*(std::abs(k)*width*.128f);
            g.vtx(p,unit(front+across*(k*.33f)),2.25f+.244f*k,.494f-.488f*t,
                  c*(.68f+.32f*std::min(1.f,2.4f*t)),Leaves);
        }
        if(i<6) {
            float f=t+1/12.f,tilt=lift-bend*f*f;
            mid+=(dir*std::cos(tilt)+up*std::sin(tilt))*(len/6);
            for(int k=0;k<2;++k) {
                auto a=first+3*i+k;
                g.quad4(a,a+1,a+4,a+3);
            }
        }
    }
}
inline uint32_t palm(Scene& s,bool fan) {
    Geo g;
    float h=fan?8.15f:4.38f,r=fan?.17f:.245f;
    std::vector<GeoPt> trunk{{r*1.47f,-.23f},{r*1.43f,.18f},{r*1.07f,.67f}};
    for(int i=1;i<13;++i)
        trunk.push_back({r*(.955f+.066f*std::sin(i*4.1f)),.67f+(h-1.03f)*i/13});
    trunk.push_back({r*1.49f,h});
    g.lathe({},up,trunk,{.515f,.401f,.292f},Bark,10);
    Vec3 top=up*h;
    // Staggered leaf scars and the dry skirt below a Washingtonia crown.
    for(int i=0;i<36;++i) {
        Vec3 out=regis::radial(i*137.5f),base=top-up*(1.47f-i*.038f)+out*(r*.87f);
        Vec3 tip=base+out*.128f+up*.245f;
        g.tri(base-side(out)*.082f,base+side(out)*.082f,tip,bark*(.92f+.22f*std::sin(i)),Bark);
    }
    if(fan) {
        for(int i=0;i<14;++i) {
            Vec3 out=regis::radial(137.5f*i);
            feather(g,top,out,-.7f,.99f,1.25f+.37f*std::sin(i),.51f,{.83f,.51f,.27f});
        }
    }
    for(int i=0;i<36;++i) {
        float a=-.41f+i*.049f,variation=std::cos(i*5.71f);
        Vec3 out=regis::radial(137.5f*i);
        Vec3 base=top+out*.095f+up*(.013f*i-.15f);
        Color c=Color{.869f,.916f,.732f}*(.89f+.1f*variation);
        if(!fan) {
            feather(g,base,out,a+.18f,1.28f+.24f*variation,3.16f+.39f*variation,.91f,c);
            continue;
        }
        // Pleated fans, cleft at their tips. Closed green centres keep
        // the silhouette intact between the splayed individual segments.
        Vec3 axis=out*std::cos(a)+up*std::sin(a),u=side(out),v=cross(u,axis);
        Vec3 joint=base+axis*(.8f+.13f*variation);
        g.beam(base,joint,.035f,.032f,{.356f,.4f,.155f},Bark);
        auto start=g.mark();
        for(int j=0;j<10;++j) {
            auto blade=[&](float k,float d) {
                float angle=(k-5)*.251f;
                Vec3 swing=u*std::sin(angle)+axis*std::cos(angle);
                return joint+swing*d-v*(d*d*(.375f+.12f*variation));
            };
            Vec3 l=blade(j,.73f),tip=blade(j+.49f,1.035f+.11f*std::sin(4*j+i)),rgt=blade(j+1,.73f);
            Color green=Color{.286f,.437f,.149f}*(.92f+.22f*variation+.08f*std::sin(j*5.f));
            g.tri(joint,l,tip,green,Leaves);
            g.tri(joint,tip,rgt,green*.76f,Leaves);
        }
        for(size_t j=start.v;j<g.m.v.size();++j) g.m.v[j].u=.5f;
    }
    return g.finish(s);
}

inline void clipped(Geo& g,Geo::Mark start) {
    for(size_t i=start.v;i<g.m.v.size();++i) {
        g.m.v[i].u=.5f;
        g.m.v[i].v=-65536;
    }
}
// A cutout spray centred on a fork tip. Top right is ficus, bottom left
// is sidra. Use both growth habits in the terrace behind the ironwork.
inline void spray(Geo& g,Vec3 root,Vec3 rise,Vec3 arm,bool ficus,Color tint) {
    float u=ficus?2.506f:2.006f,v=ficus?.006f:.506f;
    g.quadUV(root+rise-arm,root+rise+arm,root+arm,root-arm,tint,Leaves,u,v,u+.488f,v+.488f);
}
inline void cluster(Geo& g,Vec3 base,float radius,bool bloom,int seed) {
    auto start=g.mark();
    g.sphere(base,{radius*.48f,radius*.39f,radius*.49f},myrtle*.86f,Leaves,8,4);
    clipped(g,start);
    for(int j=0;j<15;++j) {
        Vec3 n=regis::radial(137.5f*j+31*seed);
        float wave=std::sin(3.7f*seed+5.61f*j);
        Vec3 p=base+n*(radius*.31f)-up*(radius*.21f);
        Vec3 d=(n*.74f+up*(.32f+.58f*wave))*radius;
        Vec3 arm=unit(side(n)+up*(wave*.78f))*(radius*.505f);
        spray(g,p,d,arm,j%3!=0,Color{.875f,.935f,.74f}*(.92f+.074f*wave));
        if(bloom && j%2==0) {
            for(int k=0;k<3;++k) {
                Vec3 tip=p+d*.90f+arm*(k*.29f-.29f)+up*(.063f*std::sin(j+k));
                Color pink=k==0?Color{.933f,.574f,.567f}:Color{.762f,.208f,.306f};
                float r=(.036f+.009f*k)*std::min(1.f,radius*1.52f);
                Vec3 across=unit(arm),tilt=unit(up+n*(.52f*k-.39f));
                Vec3 normal=unit(cross(across,tilt));
                auto start=uint32_t(g.m.v.size());
                for(int h=0;h<6;++h) {
                    Vec3 petal=regis::radial(h*60.f+19*k);
                    Vec3 at=tip+(across*petal.x+tilt*petal.z)*r;
                    g.vtx(at,normal,.5f,.5f,pink*(.862f+.13f*petal.z),Leaves);
                    if(h>1) g.tri3(start,start+h-1,start+h);
                }
            }
        }
    }
}
inline uint32_t tree(Scene& s,bool flowering) {
    Geo g;
    Vec3 fork{.076f,flowering?1.04f:1.38f,-.101f};
    g.cone({0,-.21f,0},fork,flowering?.077f:.103f,.058f,bark,Bark,8);
    for(int i=0;i<7;++i) {
        Vec3 n=regis::radial(137.5f*i);
        Vec3 bend=fork+n*(.38f+.07f*std::sin(i))+up*(.315f+i*.132f);
        Vec3 branch=bend+n*(.71f-.064f*i)+up*(.225f+.132f*i);
        g.cone(fork-up*(.119f*(i%3)),bend,.053f,.041f,bark,Bark,6);
        g.cone(bend,branch,.043f,.018f,bark,Bark,5);
        cluster(g,branch,.781f+.077f*std::sin(i),flowering,i);
        Vec3 tip=bend+side(n)*.546f+up*.494f;
        g.cone(bend,tip,.032f,.015f,bark,Bark,5);
        cluster(g,tip,.544f,flowering,i+4);
    }
    if(flowering) {
        for(int i=0;i<4;++i) {
            Vec3 tip=regis::radial(137.5f*i)*(.71f+i*.091f)+up*(.709f+.122f*i);
            g.cone(fork*.46f,tip,.028f,.014f,bark,Bark,5);
            cluster(g,tip,.56f,true,3*i);
        }
    }
    return g.finish(s);
}
inline uint32_t shrub(Scene& s) {
    Geo g;
    for(int i=0;i<5;++i) {
        Vec3 p=regis::radial(i*137.5f)*.35f+up*(.269f+i*.096f);
        cluster(g,p,.519f,i==3,i*3);
    }
    return g.finish(s);
}
inline uint32_t urn(Scene& s,bool pale) {
    Geo g;
    if(pale) {
        g.lathe({},up,{{.324f,-.012f},{.35f,.036f},{.531f,.451f},{.553f,.851f},
                       {.48f,.851f},{.473f,.786f}},shell,Stone,8,false,16);
    } else {
        Color oil{.337f,.339f,.264f};
        g.lathe({},up,{{.393f,-.012f},{.435f,.063f},{.434f,.128f},{.51f,.179f},
                       {.569f,.55f},{.576f,.585f},{.611f,.611f},{.611f,.658f},
                       {.524f,.658f},{.506f,.59f}},oil,Metal,16);
        for(float y:{.188f,.54f}) g.torus(up*y,{0,1,0},.49f+.151f*y,.017f,oil*1.24f,Metal,16,4);
        for(int i=0;i<8;++i) {
            Vec3 n=regis::radial(i*45.f),p=n*.536f+up*.364f;
            g.torus(p,n,.073f,.014f,oil*1.29f,Metal,8,4);
            g.cone(p-n*.018f,p+n*.017f,.041f,.02f,oil*1.32f,Metal,6);
        }
    }
    g.disc(up*(pale?.798f:.614f),pale?.489f:.523f,up,{.19f,.135f,.095f},Sand,16);
    return g.finish(s);
}

struct Nursery {
    Scene& s;
    uint32_t date=palm(s,false),fan=palm(s,true),ficus=tree(s,false),
             rose=tree(s,true),brush=shrub(s),clay=urn(s,true),bronze=urn(s,false);

    void groundPlant(const Geo& garden,uint32_t id,float x,float z,float scale,float wide=1) {
        Vec3 p{x,0,z};
        p.y=ground(garden.m,p);
        if(p.y<0 || regis::contains(p,.65f)) return;
        float angle=std::sin(x*1.9f+z*.74f)*3.1f;
        Color tint{.963f+.036f*std::sin(z),.956f+.04f*std::sin(x),.947f+.05f*std::cos(x+z)};
        place(s,id,p,angle,id==brush?234:525,{wide*scale,scale,wide*scale},tint);
    }
    void plantings(Geo& north,Geo& low,Geo& south) {
        // X,Z, height scale, spread. The grass slope is left open through
        // the middle, with the taller crowns behind the smaller trees.
        struct Stock {float x,z,h,w;};
        for(Stock q:std::initializer_list<Stock>{
            {-702.2f,39.6f,.91f,.91f},{-696.7f,51.6f,1.17f,.85f},
            {-690.4f,53.6f,.91f,1.06f},{-683.6f,54,1.22f,.83f},
            {-674,51.4f,1.02f,1.02f},{-666,46.3f,.86f,1.09f},
            {-658.6f,42.1f,.68f,1.02f}}) groundPlant(north,fan,q.x,q.z,q.h,q.w);
        for(Stock q:std::initializer_list<Stock>{
            {-706.5f,31.1f,.91f,1},{-700.8f,47.5f,.92f,1.03f},
            {-694,53.8f,.64f,1.07f},{-686.7f,55.3f,.79f,.98f},
            {-678.8f,54.1f,.68f,1.13f},{-670.8f,50.2f,.72f,.97f},
            {-662.8f,44.9f,.6f,1},{-697,23.3f,.72f,1.28f}})
            groundPlant(north,date,q.x,q.z,q.h,q.w);
        for(Stock q:std::initializer_list<Stock>{
            {-725.6f,60.8f,1.11f,.86f},{-720.5f,62.8f,1.23f,.9f},{-713.2f,68.8f,.83f,1.04f}})
            groundPlant(low,fan,q.x,q.z,q.h,q.w);
        for(Stock q:std::initializer_list<Stock>{
            {-693.1f,77.8f,1.12f,.91f},{-687.2f,79.3f,1.06f,.88f},{-677.7f,78.1f,.82f,1}})
            groundPlant(south,fan,q.x,q.z,q.h,q.w);
        for(Stock q:std::initializer_list<Stock>{
            {-689.1f,76.5f,.72f,1.04f},{-682.8f,77.2f,.71f,1},
            {-673.6f,75.3f,.62f,.97f},{-669.5f,73.9f,.75f,1},{-652.8f,81.5f,.83f,1}})
            groundPlant(south,date,q.x,q.z,q.h,q.w);
        for(Stock q:std::initializer_list<Stock>{
            {-695,75.6f,1.27f,.88f},{-690.4f,75.8f,.89f,1},{-685.2f,75.7f,.94f,1.21f},
            {-680.8f,76.69f,1.06f,.96f},{-675.1f,75.7f,1.18f,.85f},
            {-671.6f,74.68f,.97f,1.17f},{-665.3f,71.96f,.88f,1.07f},
            {-659.49f,72.6f,.84f,.94f},{-649.5f,62.91f,1.23f,.83f},{-641.9f,65,.77f,1.06f},
            {-638.8f,72.2f,1.26f,1.08f},{-647.1f,80.2f,1.02f,1.19f}})
            groundPlant(south,ficus,q.x,q.z,q.h,q.w);
        for(Stock q:std::initializer_list<Stock>{
            {-657.8f,69.5f,.83f,.8f},{-654.7f,67.7f,.72f,1},{-644.4f,64.4f,.81f,.94f},
            {-650.2f,74.9f,1.15f,1.02f},{-651.7f,88.6f,.99f,1.21f}})
            groundPlant(south,rose,q.x,q.z,q.h,q.w);
        for(Stock q:std::initializer_list<Stock>{
            {-706,41.44f,1.14f,1},{-702.3f,48.2f,.77f,1.11f},{-694.44f,54.9f,.8f,.91f},
            {-686.4f,49.5f,1.1f,.94f},{-675.5f,54.17f,.924f,.9f},
            {-671.05f,47.16f,.94f,.99f},{-658.2f,36.44f,.75f,1.07f}})
            groundPlant(north,ficus,q.x,q.z,q.h,q.w);
        groundPlant(low,ficus,-717.4f,67.1f,1.04f);
        groundPlant(low,date,-710.1f,73.6f,.79f);
    }
    void border(Geo& garden,const Line& path,float inset,float height,bool blossom) {
        // Offset the mitres before resampling. Moving two samples on
        // opposite sides of the sharp terrace corner can reverse a bay.
        Line roots,centre;
        for(size_t i=0;i<path.size();++i) {
            Vec3 a=i?side(path[i]-path[i-1]):Vec3{};
            Vec3 b=i+1<path.size()?side(path[i+1]-path[i]):Vec3{};
            centre.push_back(path[i]+(a+b)*(inset/(1+dot(a,b))));
        }
        auto d=stations(centre);
        int steps=int(std::ceil(d.back()/1.16f));
        for(int i=0;i<=steps;++i) {
            float t=d.back()*i/steps;
            Vec3 n=side(along(centre,d,t+.34f)-along(centre,d,t-.34f));
            Vec3 p=along(centre,d,t);
            p.y=ground(garden.m,p);
            if(p.y<0 || regis::contains(p,.58f)) continue;
            roots.push_back(p);
            if(blossom && i%4!=1) {
                Vec3 q=p+n*(.83f+.17f*std::sin(i*3.8f));
                groundPlant(garden,brush,q.x,q.z,1.07f+.36f*std::cos(i*5.2f),1.19f);
            }
        }
        if(roots.size()<2) return;
        auto m=garden.mark();
        garden.sweep(roots,{{-.41f,-.27f},{.41f,-.27f},{.397f,height-.13f},
                             {.285f,height},{-.26f,height},{-.397f,height-.132f}},
                     myrtle,Leaves,false,true,true);
        clipped(garden,m);
    }
    void galleryBed(Geo& g) {
        // This low bed belongs to the flat tongue between the two branches.
        // The outer face returns into the north gallery, clear of its portal.
        Vec3 p{-622.53f,level+.342f,38.27f},u{.8f,0,.6f},v=side(u);
        Line rim;
        for(GeoPt q:std::initializer_list<GeoPt>{{-2.36f,-.81f},{2.36f,-.81f},
                {2.66f,-.51f},{2.66f,.51f},{2.36f,.81f},{-2.36f,.81f},{-2.66f,.51f},{-2.66f,-.51f}})
            rim.push_back(p+u*q.x+v*q.y);
        g.prism(rim,{},level-.028f,.37f,shell,Stone,false);
        g.sweep(rim,{{-.089f,-.095f},{.098f,-.095f},{.098f,.063f},{-.089f,.063f}},
                blush,Stone,true,true);
        g.polygon(rim,myrtle,Grass);
        for(int i=-2;i<=2;++i) {
            Vec3 root=p+u*float(i);
            place(s,brush,root,i*1.56f,245,{.79f,.72f,.71f});
            if(i%2) place(s,ficus,root,i*2.16f,350,{.48f,.796f+.093f*i,.51f});
        }
    }
    void pots() {
        struct Pot {float x,z,scale; uint32_t type; bool pale;};
        // Reserve the three parked rows along the gallery walls and the
        // unobstructed passage through the four porte-cochere piers.
        for(Pot p:std::initializer_list<Pot>{
            {-583.4f,45.7f,.8f,rose,true},{-597.1f,39.5f,.67f,ficus,true},
            {-581.3f,50,.48f,date,false},{-581.8f,65.75f,.61f,date,false},
            {-583.5f,70.7f,.87f,rose,false},{-585.6f,76.1f,.93f,ficus,true},
            {-588.6f,87.85f,1.03f,ficus,true},{-592.7f,106.25f,.64f,date,false},
            {-603.6f,101,.89f,rose,true},{-605.15f,86.92f,1.03f,rose,false},
            {-619.27f,82.89f,1.06f,rose,false},{-627,74.63f,.84f,ficus,false},
            {-612.2f,41,.94f,rose,true}}) {
            Vec3 centre{p.x,level,p.z};
            place(s,p.pale?clay:bronze,centre,p.x,250);
            float w=p.type==date?p.scale:.68f*p.scale;
            place(s,p.type,centre+up*(p.pale?.79f:.607f),p.z,330,{w,p.scale,w});
        }
    }
};

inline void build(Scene& scene,const MapData& map) {
    if(!regis::matches(map)) return;
    auto hotel=std::find_if(map.ways.begin(),map.ways.end(),[](const Way& w) {
        if(w.id!=876258916 || !w.closed || w.get("pearl")!="building" || w.pts.size()!=33)
            return false;
        // Same six surveyed anchors as the hotel, without importing its kit.
        auto at=[&](size_t i,float x,float z){return length(w.pts[i]-Vec3{x,0,z})<.75f;};
        return at(2,-647.89f,120.88f) && at(3,-602.26f,139.40f) &&
               at(21,-546.92f,47.31f) && at(27,-685.14f,-18.19f) &&
               at(29,-641.13f,31.74f) && at(31,-657.61f,81.15f);
    });
    if(hotel==map.ways.end()) return;
    Site site;
    apron(scene,site);
    rails(scene,site);
    Geo north,low,south;
    northLawn(north,site);
    lowerBanks(low,site);
    southGarden(south,site);
    Nursery plants{scene};
    plants.plantings(north,low,south);
    plants.border(north,part(site.lawn,cut(site.lawn,-656,46),cut(site.lawn,-708,47)),1.06f,.42f,false);
    plants.border(low,part(site.fork,cut(site.fork,-724,56),cut(site.fork,-708,67)),1.14f,.37f,true);
    plants.border(south,part(site.rise,cut(site.rise,-694,72),cut(site.rise,-658,64)),1.13f,.52f,true);
    plants.border(south,{{-660.55f,0,69.38f},{-648.65f,0,59.42f},{-637.81f,0,64.48f}},.74f,.59f,true);
    plants.galleryBed(north);
    plants.pots();
    for(Geo* g:{&north,&low,&south}) place(scene,g->finish(scene));
}
} // namespace pearl::regispodium
