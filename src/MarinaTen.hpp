#pragma once
// Private to Districts.cpp. Porto Arabia Tower 10, La Croisette, OSM way
// 324810764. Only the limestone faces seen from the G slip and the wide head
// are refitted. The marina returns, the roof slabs and the crest stay put.
#include "MarinaTowers.hpp"

namespace pearl::districts::ten {

inline bool fits(const Way& w,const Ring& ring) {
    constexpr Vec3 plot[14]{{-923.91f,0,-370.93f},{-914.06f,0,-357.65f},{-906.87f,0,-362.92f},
                            {-891.85f,0,-342.67f},{-889.40f,0,-344.48f},{-881.55f,0,-333.89f},
                            {-884.61f,0,-331.65f},{-875.95f,0,-319.98f},{-851.21f,0,-338.13f},
                            {-860.37f,0,-350.48f},{-863.62f,0,-348.09f},{-886.50f,0,-378.93f},
                            {-877.72f,0,-385.36f},{-887.06f,0,-397.96f}};
    if (w.id!=324810764 || !w.closed || ring.size()!=14 || w.pts.size()!=14 ||
        w.get("pearl")!="building" || w.get("building")!="apartments" ||
        w.get("name")!="Porto Arabia Tower 10" || w.get("building:levels")!="25" ||
        buildingMinHeight(w)!=0 || buildingHeight(w)!=110) return false;
    // cleanRing fixes the winding. Accept any first corner in either order.
    auto start=std::find_if(ring.begin(),ring.end(),[&](Vec3 p){return length(p-plot[0])<.025f;});
    if (start==ring.end()) return false;
    size_t s=size_t(start-ring.begin());
    for (int dir:{1,-1}) {
        bool same=true;
        for (int i=1;i<14 && same;++i)
            same=length(ring[(s+14+dir*i)%14]-plot[i])<.025f;
        if (same) return true;
    }
    return false;
}

// The flank faces the G slip. The wide head faces the Hilton turn.
constexpr Vec3 flank{-.8031f,0,.5958f}, headEnd{-.5912f,0,-.8065f};
inline bool street(Vec3 out) {return dot(out,flank)>.985f || dot(out,headEnd)>.985f;}

constexpr Color stone{.917f,.872f,.787f}, pale{.963f,.94f,.884f}, shade{.452f,.414f,.362f},
                deep{.205f,.196f,.188f}, glass{.286f,.377f,.405f}, frame{.236f,.236f,.228f},
                roof{.872f,.861f,.838f}, lead{.574f,.548f,.513f};
constexpr float bowWidth=8, stripWidth=6, slab=.34f, rail=1.12f;
using Four=std::array<uint32_t,4>;
using Two=std::array<uint32_t,2>;
using Save4=Four(*)(Scene&,std::array<Geo,4>);
using Save2=Two(*)(Scene&,std::array<Geo,2>);

// Local frame: x along the wall, y up, z out of the wall. CCW from outside.
struct Pen {
    Geo& g;
    Vec3 o{}, X{1,0,0}, Z{0,0,1};
    Vec3 p(float x,float y,float z) const {return o+X*x+Z*z+Vec3{0,y,0};}
    float yaw() const {return std::atan2(X.z,X.x);}
    void front(float l,float r,float b,float t,float z,Color c,Material m=Stone) const {
        if (r-l<1e-3f || t-b<1e-3f) return;
        g.quad(p(l,b,z),p(r,b,z),p(r,t,z),p(l,t,z),c,m);
    }
    // A vertical return at x between back and z, facing +x if plus.
    void side(float x,float b,float t,float back,float z,Color c,bool plus) const {
        if (plus) g.quad(p(x,b,z),p(x,b,back),p(x,t,back),p(x,t,z),c,Stone);
        else g.quad(p(x,b,back),p(x,b,z),p(x,t,z),p(x,t,back),c,Stone);
    }
    void flat(float l,float r,float y,float back,float z,Color c,bool upward) const {
        if (upward) g.quad(p(l,y,z),p(r,y,z),p(r,y,back),p(l,y,back),c,Stone);
        else g.quad(p(l,y,back),p(r,y,back),p(r,y,z),p(l,y,z),c,Stone);
    }
    // Dark recess with a darker head where the soffit shades the glass.
    void recess(float l,float r,float b,float t,float z,float depth,Color back,Material m,bool reveals) const {
        float k=z-depth;
        auto v=g.mark().v;
        front(l,r,b,t,k,back,m);
        g.m.v[v+2].c=g.m.v[v+3].c=back*.64f;
        if (!reveals) return;
        side(l,b,t,k,z,stone*.72f,true);
        side(r,b,t,k,z,stone*.72f,false);
        flat(l,r,b,k,z,stone*.94f,true);
        flat(l,r,t,k,z,stone*.5f,false);
    }
    // Round head over [l,r] springing at s. The wall is filled up to cap.
    void arch(float l,float r,float s,float cap,float z,float depth,int n,Color back,bool reveals) const {
        float x=(l+r)*.5f, k=z-depth;
        auto arc=Geo::archCurve(.5f*(r-l),.5f*(r-l),ArchShape::Round,n);
        for (int i=0;i<n;++i) {
            float ax=x+arc[i].x, ay=s+arc[i].y, bx=x+arc[i+1].x, by=s+arc[i+1].y;
            // The crown of the arch may touch the cap: keep only the real triangle.
            bool aTop=cap-ay<1e-4f, bTop=cap-by<1e-4f;
            if (!aTop && !bTop) g.quad(p(ax,ay,z),p(bx,by,z),p(bx,cap,z),p(ax,cap,z),stone,Stone);
            else if (!bTop) g.tri(p(ax,ay,z),p(bx,by,z),p(bx,cap,z),stone,Stone);
            else if (!aTop) g.tri(p(ax,ay,z),p(bx,by,z),p(ax,cap,z),stone,Stone);
            g.tri(p(x,s,k),p(bx,by,k),p(ax,ay,k),back*.64f,Glass);
            if (reveals) g.quad(p(ax,ay,z),p(ax,ay,k),p(bx,by,k),p(bx,by,z),stone*.52f,Stone);
        }
    }
};

// Four floors of the broad bowed balconies. The slab lip is a parabola
// 2.1 m out at the centre, just inside the plot, and 0.85 m at the cheeks. Doors stand 0.3 m
// behind the wall line. lod 0 to 3 match the Marina 46/215/938 m bands.
inline Geo bows(int rows,float pitch,int lod) {
    Geo g;
    Pen d{g};
    const int n=lod==0?10:lod==1?6:lod==2?4:2, posts=lod==0?16:lod==1?8:0;
    constexpr float hw=bowWidth*.5f, cheek=.85f, belly=1.25f, door=3.55f;
    auto lip=[&](float x){float u=x/hw; return cheek+belly*(1-u*u);};
    for (int i=0;i<rows;++i) {
        float y=i*pitch;
        d.front(-hw,-door,y,y+pitch,0,stone);
        d.front(door,hw,y,y+pitch,0,stone);
        d.front(-door,door,y+2.75f,y+pitch,0,stone*.86f);
        d.recess(-door,door,y+slab,y+2.75f,0,.3f,glass,Glass,lod<2);
        if (lod==0) for (float x:{-1.18f,1.18f}) d.front(x-.05f,x+.05f,y+slab,y+2.75f,-.27f,frame,Metal);
        float h=lod==3?rail:slab;
        for (int k=0;k<n;++k) {
            float x0=-hw+2*hw*k/n, x1=-hw+2*hw*(k+1)/n, z0=lip(x0), z1=lip(x1);
            g.quad(d.p(x0,y,z0),d.p(x1,y,z1),d.p(x1,y+h,z1),d.p(x0,y+h,z0),lod==3?pale*.92f:pale,Stone);
            auto v=g.mark().v;
            g.quad(d.p(x0,y,0),d.p(x1,y,0),d.p(x1,y,z1),d.p(x0,y,z0),shade,Stone);
            g.m.v[v].c=g.m.v[v+1].c=deep;
            if (lod==3) continue;
            float r0=z0-.06f, r1=z1-.06f;
            auto band=[&](float b,float t,float a0,float a1,Color c){
                g.quad(d.p(x0,b,a0),d.p(x1,b,a1),d.p(x1,t,a1),d.p(x0,t,a0),c,Stone);
            };
            if (lod==2) {band(y+slab,y+rail,r0,r1,pale*.9f); continue;}
            band(y+slab,y+.47f,r0,r1,pale);
            band(y+.47f,y+.98f,r0-.14f,r1-.14f,shade);
            band(y+.98f,y+rail,r0+.02f,r1+.02f,pale);
            if (lod==0) g.quad(d.p(x0,y+rail,r0+.02f),d.p(x1,y+rail,r1+.02f),d.p(x1,y+rail,r1-.16f),
                   d.p(x0,y+rail,r0-.16f),pale,Stone);
        }
        for (int k=0;k<posts;++k) {
            float x=-hw+(k+.5f)*2*hw/posts, w=lod?.16f:.11f;
            d.front(x-w*.5f,x+w*.5f,y+.47f,y+.98f,lip(x)-.08f,pale*.97f);
        }
        if (lod<3) {
            d.side(-hw,y,y+rail,0,cheek,pale*.8f,false);
            d.side(hw,y,y+rail,0,cheek,pale*.8f,true);
        }
    }
    return g;
}

// Four floors of the central strip: one pair of square lights per floor.
inline Geo strip(int rows,float pitch,int lod) {
    Geo g;
    Pen d{g};
    constexpr float hw=stripWidth*.5f, sill=1.05f, head=2.55f;
    for (int i=0;i<rows;++i) {
        float y=i*pitch;
        if (lod==3) {
            d.front(-hw,hw,y,y+pitch,0,stone);
            for (float c:{-1.4f,1.4f}) d.front(c-.75f,c+.75f,y+sill,y+head,.02f,glass*.7f,Glass);
            continue;
        }
        d.front(-hw,hw,y,y+sill,0,stone);
        d.front(-hw,hw,y+head,y+pitch,0,stone);
        d.front(-hw,-2.15f,y+sill,y+head,0,stone);
        d.front(-.65f,.65f,y+sill,y+head,0,stone);
        d.front(2.15f,hw,y+sill,y+head,0,stone);
        for (float c:{-1.4f,1.4f}) {
            d.recess(c-.75f,c+.75f,y+sill,y+head,0,.38f,glass*.78f,Glass,lod<2);
            if (lod<2) {
                d.front(c-.85f,c+.85f,y+sill-.1f,y+sill,.07f,pale);
                d.flat(c-.85f,c+.85f,y+sill,0,.07f,pale,true);
            }
        }
    }
    return g;
}

// The uppermost tribune: tall round-headed openings in a projecting frame.
// Three slender openings over each balcony stack, two over the strip.
inline Geo tribune(int count,float width,float height,bool near) {
    Geo g;
    Pen d{g};
    float hw=width*.5f, z=count==3?.5f:.2f, base=1.1f, frieze=2.6f;
    float pier=count==3?.55f:1.f, w=(width-(count+1)*pier)/count;
    float top=height-frieze, spring=top-w*.5f;
    int n=near?8:3;
    d.front(-hw-.12f,hw+.12f,-.12f,.34f,z+.26f,pale);
    d.flat(-hw-.12f,hw+.12f,-.12f,0,z+.26f,shade,false);
    d.flat(-hw-.12f,hw+.12f,.34f,z,z+.26f,pale,true);
    d.front(-hw,hw,0,base,z,stone);
    d.front(-hw,hw,top,height,z,stone);
    d.front(-hw-.08f,hw+.08f,top,top+.28f,z+.14f,pale);
    if (near) d.flat(-hw-.08f,hw+.08f,top,z,z+.14f,shade,false);
    float x=-hw;
    for (int i=0;i<count;++i) {
        d.front(x,x+pier,base,top,z,stone);
        float l=x+pier, r=l+w;
        d.recess(l,r,base,spring,z,.9f,deep,Glass,near);
        d.arch(l,r,spring,top,z,.9f,n,deep,near);
        if (near && count==3) d.front(l+w*.5f-.04f,l+w*.5f+.04f,base,spring,z-.82f,frame,Metal);
        x=r;
    }
    d.front(x,hw,base,top,z,stone);
    d.side(-hw,0,height,0,z,stone*.84f,false);
    d.side(hw,0,height,0,z,stone*.84f,true);
    d.flat(-hw,hw,0,0,z,shade,false);
    return g;
}

// Sloping lead roof over the lower stacks with three raking struts.
inline Geo pent(bool near) {
    Geo g;
    Pen d{g};
    constexpr float hw=bowWidth*.5f+.4f, out=2.1f, eave=.35f, ridge=2.f, sof=.12f;
    g.quad(d.p(-hw,eave,out),d.p(hw,eave,out),d.p(hw,ridge,0),d.p(-hw,ridge,0),lead,Concrete);
    d.front(-hw,hw,sof,eave,out,pale);
    d.flat(-hw,hw,sof,0,out,shade,false);
    g.quad(d.p(-hw,sof,0),d.p(-hw,sof,out),d.p(-hw,eave,out),d.p(-hw,ridge,0),stone*.8f,Stone);
    g.quad(d.p(hw,sof,out),d.p(hw,sof,0),d.p(hw,ridge,0),d.p(hw,eave,out),stone*.8f,Stone);
    for (float x:{-3.3f,0.f,3.3f}) {
        if (near) g.beam(d.p(x,-1.95f,.06f),d.p(x,sof,1.92f),.2f,.2f,stone*.83f,Stone);
        else d.front(x-.1f,x+.1f,-1.2f,sof,1.1f,stone*.7f);
    }
    return g;
}

struct Kit {
    Scene& scene;
    Geo& trim;
    float ground,pitch,top;
    Four bow,lights;
    Two crown,pair;
    uint32_t lean;
    float level(int i) const {return ground+i*pitch;}
    float eave() const {return top-.6f;}
    Kit(Scene& sc,Geo& detail,float g0,float step,float roofline,Save4 save,Save2 keep)
        :scene(sc),trim(detail),ground(g0),pitch(step),top(roofline) {
        bow=save(sc,{bows(4,pitch,0),bows(4,pitch,1),bows(4,pitch,2),bows(4,pitch,3)});
        lights=save(sc,{strip(4,pitch,0),strip(4,pitch,1),strip(4,pitch,2),strip(4,pitch,3)});
        float h=eave()-level(21);
        crown=keep(sc,{tribune(3,bowWidth,h,true),tribune(3,bowWidth,h,false)});
        pair=keep(sc,{tribune(2,stripWidth,h,true),tribune(2,stripWidth,h,false)});
        lean=pent(true).finish(sc);
    }
    void place4(const Four& m,const Pen& d,float x,int row,Vec3 scale) const {
        constexpr float cuts[]{0,46,215,938,16000};
        for (int i=0;i<4;++i)
            scene.objects.push_back({m[i],d.p(x,level(row),0),d.yaw(),scale,{1,1,1},cuts[i],cuts[i+1]});
    }
    // Two meshes on the four Marina bands, so the tower keeps its usual ranges.
    void place2(const Two& m,const Pen& d,float x,float y,Vec3 scale) const {
        constexpr float cuts[]{0,46,215,938,16000};
        for (int i=0;i<4;++i)
            scene.objects.push_back({m[i/2],d.p(x,y,0),d.yaw(),scale,{1,1,1},cuts[i],cuts[i+1]});
    }
    template<class Segment> void build(Geo& shell,const Ring& ring,const Ring& shaft,size_t j) const;
};

struct Part {float x,w; bool bow;};

// Balcony stacks hold the corners of the head and the far end of each
// flank run. The paired lights run up the middle of the two wide faces.
inline std::vector<Part> layout(float length,bool head) {
    if (head) return {{5.4f,9.2f,true},{length*.5f,stripWidth,false},{length-5.4f,9.2f,true}};
    if (length>=20) return {{length*.36f,stripWidth,false},{length-5.6f,9.2f,true}};
    if (length>=10) return {{length*.5f,std::min(9.2f,length-2.4f),true}};
    return {};
}

template<class Segment>
void Kit::build(Geo& shell,const Ring& ring,const Ring& shaft,size_t j) const {
    size_t n=shaft.size();
    Segment wall(shaft[j],shaft[(j+1)%n]), foot(ring[j],ring[(j+1)%n]);
    Segment before(shaft[(j+n-1)%n],shaft[j]), after(shaft[(j+1)%n],shaft[(j+2)%n]);
    Pen d{shell,wall.a,wall.along,wall.out};
    const float L=wall.length, y0=level(3), cap=eave();
    const bool head=dot(wall.out,headEnd)>.985f && L>30;
    const bool wing=dot(wall.out,flank)>.985f && foot.length>15.5f && foot.length<17.5f;
    auto parts=layout(L,head);
    float wingTop=level(7);
    // Plain limestone between the stacks, and where they stop.
    float cursor=0;
    for (const Part& q:parts) {
        float l=q.x-q.w*.5f, r=q.x+q.w*.5f;
        d.front(cursor,l,wing?wingTop:y0,cap,0,stone);
        int low=wing?8:4;
        if (q.bow) {
            d.front(l,r,wing?wingTop:y0,level(low),0,stone);
            d.front(l,r,level(16),level(17),0,stone);
            for (int row=low;row<16;row+=4) place4(bow,d,q.x,row,{q.w/bowWidth,1,1});
            place4(bow,d,q.x,17,{q.w/bowWidth,1,.72f});
            scene.objects.push_back({lean,d.p(q.x,level(16),0),d.yaw(),{q.w/bowWidth,1,1},{1,1,1},0,16000});
            place2(crown,d,q.x,level(21),{q.w/bowWidth,1,1});
        } else {
            d.front(l,r,wing?wingTop:y0,level(4),0,stone);
            d.front(l,r,level(20),level(21),0,stone);
            for (int row=4;row<20;row+=4) place4(lights,d,q.x,row,{q.w/stripWidth,1,1});
            place2(pair,d,q.x,level(21),{q.w/stripWidth,1,1});
        }
        cursor=r;
    }
    d.front(cursor,L,wing?wingTop:y0,cap,0,stone);
    // Courses at the podium, under the pent roofs and below the frieze.
    auto course=[&](float y,float h,float depth,Color c){
        shell.box(d.p(L*.5f,y+h*.5f,depth*.5f),{L,h,depth},c,Stone,d.yaw());
    };
    course(y0-.25f,.5f,.72f,pale);
    course(level(16)-.3f,.3f,.42f,stone);
    course(level(21)-.42f,.42f,.5f,stone);
    // Deep overhang above the tribune. Convex corners hip outwards; a
    // re-entrant corner pulls the lip back so the two eaves cannot cross.
    auto convex=[](const Segment& a,const Segment& b){return dot(b.along,a.out)<0;};
    constexpr float lip=2.1f, ring2=.87f;   // the plot line is 2.13 m out
    float e0=convex(before,wall)?-lip:lip, e1=convex(wall,after)?L+lip:L-lip;
    float b0=convex(before,wall)?ring2:-ring2, b1=convex(wall,after)?L-ring2:L+ring2;
    float low=cap, high=top-.25f, crest=top+1.05f;
    shell.quad(d.p(e0,high,lip),d.p(e1,high,lip),d.p(b1,crest,-ring2),d.p(b0,crest,-ring2),roof,Stone);
    shell.quad(d.p(e0,low,lip),d.p(e1,low,lip),d.p(e1,high,lip),d.p(e0,high,lip),pale,Stone);
    auto v=shell.mark().v;
    shell.quad(d.p(0,low,0),d.p(L,low,0),d.p(e1,low,lip),d.p(e0,low,lip),shade,Stone);
    shell.m.v[v].c=shell.m.v[v+1].c=deep;
    for (int k=1,m=int(L/3.1f);k<m;++k)
        trim.box(d.p(L*k/m,low-.36f,.62f),{.34f,.72f,1.24f},stone*.9f,Stone,d.yaw());
    if (!wing) return;

    // Lower projecting wing just inside the plot line: three rows of loggias
    // in two groups of three, the top row round-headed, under a cornice.
    // The plot corners are not quite square: keep the ends 3 cm inside.
    Pen f{shell,foot.at(.03f,0,-.55f),foot.along,foot.out};
    const float F=foot.length-.06f, back=-1.58f, w=1.5f, pier=.45f;
    std::vector<float> cols;
    for (float c:{F*.28f,F*.72f}) for (int k=-1;k<=1;++k) cols.push_back(c+k*(w+pier));
    auto sill=[&](int row){return level(row)+.85f;};
    auto headY=[&](int row){return row==6?level(6)+2.3f+w*.5f:level(row)+2.75f;};
    f.front(0,F,y0,sill(4),0,stone);
    for (int row:{4,5,6}) {
        float b=sill(row), t=headY(row), spring=row==6?level(6)+2.3f:t;
        float x=0;
        for (float c:cols) {
            f.front(x,c-w*.5f,b,t,0,stone);
            f.recess(c-w*.5f,c+w*.5f,b,spring,0,1.05f,shade*.62f,Stone,true);
            if (row==6) f.arch(c-w*.5f,c+w*.5f,spring,t,0,1.05f,6,shade*.62f,true);
            f.front(c-w*.5f-.08f,c+w*.5f+.08f,b-.12f,b+.02f,.08f,pale);
            x=c+w*.5f;
        }
        f.front(x,F,b,t,0,stone);
        f.front(0,F,t,row<6?sill(row+1):wingTop,0,stone);
    }
    f.side(0,y0,wingTop,back,0,stone*.84f,false);
    f.side(F,y0,wingTop,back,0,stone*.84f,true);
    f.front(0,F,wingTop-.5f,wingTop,.53f,pale);
    f.flat(0,F,wingTop-.5f,0,.53f,shade,false);
    shell.quad(f.p(0,wingTop,.53f),f.p(F,wingTop,.53f),f.p(F,wingTop+1.3f,back),
               f.p(0,wingTop+1.3f,back),lead,Concrete);
}

} // namespace pearl::districts::ten
