#pragma once
// Private to Districts.cpp. The end with the twin lancets faces Tower 10.
// The shorter, shaded return faces the slip.
#include "MarinaTowers.hpp"

namespace pearl::districts::eleven {

inline bool fits(const Way& w,const Ring& ring) {
    constexpr Vec3 plot[]{{-789.52f,0,-436.37f},{-775.81f,0,-391.82f},
                          {-735.04f,0,-404.22f},{-748.74f,0,-448.77f}};
    if (w.id!=548166245 || !w.closed || w.pts.size()!=4 || ring.size()!=4 ||
        w.get("pearl")!="building" || w.get("building")!="apartments" ||
        w.get("name")!="Porto Arabia Tower 11" || w.get("building:levels")!="25" ||
        buildingMinHeight(w)!=0 || buildingHeight(w)!=110) return false;
    // cleanRing fixes winding. The OSM start can be any of the four corners.
    for (int i=0;i<4;++i) if (length(ring[i]-plot[0])<.025f) {
        for (int j=1;j<4;++j)
            if (!(length(ring[(i+j)%4]-plot[j])<.025f)) return false;
        return true;
    }
    return false;
}
inline bool surveyed(Vec3 out) {return out.x<-.94f || out.z<-.94f;}

constexpr Color orange{.931f,.611f,.462f}, salmon{.974f,.692f,.542f}, clay{.734f,.424f,.317f},
                sand{.987f,.794f,.651f}, cream{.996f,.912f,.805f}, umbra{.327f,.197f,.163f},
                ink{.089f,.131f,.157f}, sea{.225f,.548f,.675f}, steel{.351f,.384f,.396f};
using Models=std::array<uint32_t,4>;
using SaveThree=std::array<uint32_t,3>(*)(Scene&,std::array<Geo,3>);
using SaveTwo=std::array<uint32_t,2>(*)(Scene&,std::array<Geo,2>);
constexpr float ranges[]{0,46,215,938,16000};
enum class Opening { Pair, Triplet, Gallery };

// Horizontal masonry between openings and the glazing behind it. The adjacent
// full-height piers supply the jambs. Vary the two leaves and darken the head
// inside each opening, keeping the same rooms through the distance changes.
struct Flats : Elevation {
    float pitch;
    Flats(int n,float step,int band):Elevation(Bay::Porto,n,band==0?Lod::Near:band==1?Lod::Middle:Lod::Far),
                                     pitch(step) {}

    void windows(int pattern,bool triplet=false) {
        constexpr float sill=1.04f, head=2.81f;
        constexpr Color rooms[]{ink,{.139f,.261f,.333f},{.382f,.756f,.814f},{.108f,.19f,.264f},
                                {.146f,.439f,.531f},{.101f,.163f,.187f},sea};
        face(0,0,2,sill,1,orange,Stone);
        for (int i=0;i<rows;++i) {
            float y=i*pitch;
            Color c=rooms[(i*(pattern?5:3)+rows*2+pattern*3)%7];
            face(0,y+head,2,pitch-head+(i+1<rows?sill:0),1,orange,Stone);
            // At range the glass continues behind the lintel and sill
            // instead of leaving a gap at grazing angles.
            float margin=far?.83f:0.f;
            if (triplet) c=c*.68f+sea*.54f;
            if (!far && triplet) {
                // Q_8097. Bright central sash between dark narrow lights.
                // The two masonry divisions meet the glass at x = ±.578.
                for (float s:{-1.f,1.f})
                    marina::graded(*this,s*.789f,y+sill,.422f,head-sill,.55f,ink,c*.48f,.61f,Glass);
                marina::graded(*this,0,y+sill,1.156f,head-sill,.55f,c,c*.86f,.8f,Glass);
            } else if (!far && (pattern+rows+i)%3==0) {
                // A pale drawn leaf beside an open one.
                Color sheer=c*.63f+Color{.141f,.242f,.211f};
                marina::graded(*this,-.5f,y+sill,1,head-sill,.55f,sheer,sheer*.88f,.81f,Glass);
                marina::graded(*this,.5f,y+sill,1,head-sill,.55f,c,c*.78f,.73f,Glass);
            } else marina::graded(*this,0,y+sill-margin,2,head-sill+2*margin,.55f,c,c*.78f,.73f,Glass);
            if (far) continue;
            g.quad({-1,y+head,.55f},{1,y+head,.55f},{1,y+head,1},{-1,y+head,1},umbra,Stone);
            g.quad({-1,y+sill,1},{1,y+sill,1},{1,y+sill,.55f},{-1,y+sill,.55f},salmon,Stone);
            if (triplet) continue;
            face(0,y+sill,.09f,head-sill,.618f,steel,Metal);
            if (near) {
                face(0,y+sill+.261f,2,.059f,.607f,steel,Metal);
                face(0,y+sill-.091f,2,.091f,1.042f,salmon,Stone);
            }
        }
    }

    void decks(bool solid) {
        for (int i=0;i<rows;++i) {
            float y=i*pitch;
            Color c=marina::room(rows%4,i,0).light*.51f;
            int leaves=near?3:far?1:2;
            for (int j=0;j<leaves;++j) {
                float w=2.f/leaves;
                Color pane=c*(j==1?.81f:1.f);
                marina::graded(*this,-1+(j+.5f)*w,y,w,pitch,0,pane,pane*.81f,.48f,Glass);
            }
            if (solid) face(0,y,2,1.28f,2.06f,orange,Stone);
            else {
                face(0,y,2,.481f,2,sand,Stone);
                face(0,y+.97f,2,.268f,1.91f,cream,Stone);
            }
            if (far) continue;
            // Haunched soffit turns from deep shade to reflected daylight.
            auto first=g.mark().v;
            g.quad({-1,y-.22f,0},{1,y-.22f,0},{1,y,2},{-1,y,2},clay,Stone);
            g.m.v[first].c=g.m.v[first+1].c=umbra;
            g.quad({-1,y+.481f,2},{1,y+.481f,2},{1,y+.481f,0},{-1,y+.481f,0},salmon,Stone);
            if (solid) continue;
            face(0,y+.481f,2,.49f,1.836f,ink,Glass);
            face(0,y+.087f,2,.179f,2.027f,cream,Stone);
            face(0,y+1.19f,2,.075f,1.958f,bronze,Metal);
            face(0,y+pitch-.328f,2,.294f,.043f,umbra,Stone);
            if (near) {
                for (float x:{-.333f,.333f}) {
                    face(x,y+.48f,.051f,pitch-.73f,.062f,steel,Metal);
                    face(x,y+.48f,.041f,.51f,1.86f,bronze,Metal);
                }
                g.quad({-1,y+.97f,1.71f},{1,y+.97f,1.71f},{1,y+.97f,1.91f},{-1,y+.97f,1.91f},clay,Stone);
            }
        }
    }
};

// A one-metre opening. The pointed lights have narrow springers below
// their curved heads. Scale depth independently of the rise and span.
inline Geo head(ArchShape shape,int segments) {
    Geo g;
    auto curve=Geo::archCurve(.5f,shape==ArchShape::Pointed?.813f:.76f,shape,segments);
    for (size_t k=1;k<curve.size();++k) {
        Vec3 a{curve[k-1].x,curve[k-1].y,0},b{curve[k].x,curve[k].y,0},d{0,0,1};
        auto i=g.mark().v;
        g.quad(a,b,{b.x,1,0},{a.x,1,0},orange,Stone);
        g.m.v[i].c=g.m.v[i+1].c=salmon;
        i=g.mark().v;
        g.quad(a,a-d,b-d,b,clay,Stone);
        g.m.v[i+1].c=g.m.v[i+2].c=umbra;
    }
    return g;
}

// Four returns to a back panel, in a unit opening. The back itself varies
// between blue glazing, gallery shade and a shutter.
inline void recess(Geo& g,float low,float high,float z=0,float depth=1) {
    Vec3 a{-.5f,low,z},b{.5f,low,z},h=up*(high-low),d{0,0,depth};
    g.quad(a,a-d,a+h-d,a+h,umbra,Stone);
    g.quad(b-d,b,b+h,b+h-d,clay,Stone);
    g.quad(a,b,b-d,a-d,salmon,Stone);
    g.quad(a+h-d,b+h-d,b+h,a+h,umbra,Stone);
}

// The small opening either side of the slip gallery is recessed into
// the pier. The two narrow strips flanking it are continuous masonry.
inline Geo pier(int n,float pitch,bool far) {
    Geo g;
    auto fill=[&](float low,float high,float z,Color c,Material mat=Stone) {
        g.quad({-.5f,low,z},{.5f,low,z},{.5f,high,z},{-.5f,high,z},c,mat);
    };
    fill(0,1.52f,1,orange);
    for (int i=0;i<n;++i) {
        float low=i*pitch+1.52f,high=low+.764f;
        if (!far) recess(g,low,high,1,.45f);
        fill(far?i*pitch:low,far?(i+1)*pitch:high,far?.727f:.55f,ink,Glass);
        fill(high,(i+1)*pitch+(i+1<n?1.52f:0),1,orange);
    }
    if (far) {
        // The back lights now meet floor to floor. Close both sides of
        // the resulting slot so an oblique view cannot see the far wall.
        Vec3 a{-.5f,0,1},b{.5f,0,1},d{0,0,.273f},h=up*(n*pitch);
        g.quad(a,a-d,a+h-d,a+h,umbra,Stone);
        g.quad(b-d,b,b+h,b+h-d,clay,Stone);
    }
    return g;
}

inline Geo slats(int count,float width) {
    Geo g;
    for (int i=0;i<count;++i) {
        float y=(i+.5f)/count,h=width/count;
        g.quad({-.5f,y,0},{.5f,y,0},{.5f,y+h,0},{-.5f,y+h,0},clay,Metal);
    }
    return g;
}

struct Kit {
    Scene& scene;
    Geo trim;
    float base,pitch;
    Models lights[3][2],galleries[3],triplets[2];
    Models round,point,vents[2];
    uint32_t beam,cornice,lining,grille,shutter,pergola;
    Kit(Scene& s,float y,float step,SaveThree three,SaveTwo two):scene(s),base(y),pitch(step) {
        // Use the district's continuous four ranges and common culling
        // bounds. A part unchanged at a transition reuses the same mesh.
        auto repeat=[&](Geo detail,Geo distant) {
            auto ids=two(s,{std::move(detail),std::move(distant)});
            return Models{ids[0],ids[0],ids[1],ids[1]};
        };
        auto levels=[&](auto make) {
            auto ids=three(s,{make(0),make(1),make(2)});
            return Models{ids[0],ids[1],ids[2],ids[2]};
        };
        for (int n:{5,6,7}) {
            auto make=[&](int band,Opening kind,int pattern=0) {
                Flats f(n,pitch,band);
                if (kind==Opening::Gallery) f.decks(n==6);
                else f.windows(pattern,kind==Opening::Triplet);
                return std::move(f.g);
            };
            for (int i:{0,1})
                lights[n-5][i]=levels([&](int band){return make(band,Opening::Pair,i);});
            galleries[n-5]=levels([&](int band){return make(band,Opening::Gallery);});
            if (n>=6) triplets[n-6]=repeat(make(1,Opening::Triplet),make(2,Opening::Triplet));
        }
        round=repeat(head(ArchShape::Round,8),head(ArchShape::Round,4));
        point=repeat(head(ArchShape::Pointed,12),head(ArchShape::Pointed,6));
        Geo solid;
        solid.box({},{1,1,1},{1,1,1},Stone);
        beam=solid.finish(s);
        // Open back against the building. Reuse the same five faces
        // for the projecting floor edges and the penthouse coping.
        Vec3 a{-.5f,0,0},b{.5f,0,0},d{0,0,1};
        constexpr Color white{1,1,1},shade{.64f,.64f,.64f};
        solid.quad(a,b,b+up,a+up,white,Stone);
        solid.quad(a-d,b-d,b,a,shade,Stone);
        solid.quad(a+up,b+up,b+up-d,a+up-d,white,Stone);
        solid.quad(a-d,a,a+up,a+up-d,shade,Stone);
        solid.quad(b,b-d,b+up-d,b+up,shade,Stone);
        cornice=solid.finish(s);
        recess(solid,0,1);
        lining=solid.finish(s);
        grille=slats(16,.32f).finish(s);
        shutter=slats(6,.132f).finish(s);
        vents[0]=repeat(pier(5,pitch,false),pier(5,pitch,true));
        vents[1]=repeat(pier(7,pitch,false),pier(7,pitch,true));
        for (int j=0;j<16;++j) {
            float x=(j-7.5f)*.46f;
            Vec3 a{x-.071f,0,-.955f},b{x+.071f,0,-.955f},h=up*.214f,d{0,0,1.91f};
            solid.quad(a,b,b+d,a+d,clay,Stone);
            solid.quad(a+d,b+d,b+d+h,a+d+h,salmon,Stone);
            solid.quad(a,a+d,a+d+h,a+h,salmon,Stone);
            solid.quad(b+d,b,b+h,b+d+h,orange,Stone);
        }
        pergola=solid.finish(s);
    }
    template<class Segment> void build(Geo& g,const Segment& foot,const Segment& wall,const Segment& cap);
};

// x increases towards the right when looking squarely at the wall. z=0 is
// the corresponding surveyed edge or the existing 2.13 m shaft setback.
template<class Segment>
struct Wall {
    Kit& kit;
    Geo& g;
    const Segment& edge;
    float half,scale;
    Wall(Kit& k,Geo& geo,const Segment& e,float span)
        : kit(k),g(geo),edge(e),half(span*.5f),scale(e.length/span) {}
    Vec3 at(float x,float y,float z) const {return edge.at(edge.length*.5f+x*scale,y,z);}
    float level(int i) const {return kit.base+kit.pitch*i;}
    void face(float l,float r,float low,float high,float z,Color c=orange,Material m=Stone) const {
        auto first=g.mark().v;
        g.quad(at(l,low,z),at(r,low,z),at(r,high,z),at(l,high,z),c,m);
        if (m==Glass) {
            g.m.v[first+2].c=c*.64f;
            g.m.v[first+3].c=c*.72f;
        }
    }
    void side(float x,float low,float high,float from,float to,Color c=clay) const {
        g.quad(at(x,low,from),at(x,low,to),at(x,high,to),at(x,high,from),c,Stone);
    }
    void ledge(float l,float r,float low,float high,float z,float back,Color c=salmon) const {
        if (&g!=&kit.trim) {
            piece(kit.cornice,(l+r)*.5f,low,z,{r-l,high-low,z-back},c);
            return;
        }
        face(l,r,low,high,z,c);
        g.quad(at(l,low,back),at(r,low,back),at(r,low,z),at(l,low,z),c*.64f,Stone);
        g.quad(at(l,high,z),at(r,high,z),at(r,high,back),at(l,high,back),c,Stone);
        side(l,low,high,back,z);
        side(r,low,high,z,back);
    }
    void piece(uint32_t mesh,float x,float y,float z,Vec3 size,Color c,float limit=16000) const {
        size.x*=scale;
        Vec3 p=at(x,y,z);
        if (limit==215) {
            kit.scene.objects.push_back({mesh,p,edge.yaw,size,c,0,46});
            kit.scene.objects.push_back({mesh,p,edge.yaw,size,c,46,215});
        } else kit.scene.objects.push_back({mesh,p,edge.yaw,size,c,0,limit});
    }
    void bands(const Models& ids,Vec3 p,Vec3 size) const {
        for (int i=0;i<4;++i)
            kit.scene.objects.push_back({ids[i],p,edge.yaw,size,{1,1,1},ranges[i],ranges[i+1]});
    }
    void beam(float x,float y,float z,float width,float height,float depth,Color c,float limit=16000) const {
        piece(kit.beam,x,y,z,{width,height,depth},c,limit);
    }
    void arch(float x,float span,float top,float height,float z,float depth,bool pointed=false) const {
        bands(pointed?kit.point:kit.round,at(x,top-height,z),{span*scale,height,depth});
    }
    void aperture(float x,float w,float bottom,float top,float z,float depth,Color colour,Material mat=Glass) const {
        float l=x-w*.5f,r=x+w*.5f;
        face(l,r,bottom,top,z-depth,colour,mat);
        piece(kit.lining,x,bottom,z,{w,top-bottom,depth},{1,1,1});
    }
    void stack(Opening kind,float x,float width,float z,int row,int n,float depth) const {
        bool deck=kind==Opening::Gallery;
        float dz=depth/(deck?2:.45f);
        Vec3 p=at(x,level(row),z-(deck?2:1)*dz);
        int pattern=(std::abs(int(p.x*7+p.z*11))+row)%2;
        const auto& ids=deck?kit.galleries[n-5]:kind==Opening::Triplet?kit.triplets[n-6]:kit.lights[n-5][pattern];
        bands(ids,p,{scale*width*.5f,1,dz});
    }

    // A field of apertures starts and ends at a continuous change in plane.
    struct Field {
        const Wall& wall;
        float cursor,z;
        int row,n;
        void gap(float x) {
            if (x>cursor+.001f) wall.face(cursor,x,wall.level(row),wall.level(row+n),z);
            cursor=x;
        }
        void slot(float x,float width,Opening kind=Opening::Pair) {
            float l=x-width*.5f,r=x+width*.5f;
            float low=wall.level(row),high=wall.level(row+n);
            gap(l);
            cursor=r;
            bool deck=kind==Opening::Gallery;
            float depth=deck?2.64f:.41f;
            float front=deck?z-.148f:z;
            wall.side(l,low,high,z,front-depth,umbra);
            wall.side(r,low,high,front-depth,z);
            wall.stack(kind,x,width,front,row,n,depth);
            if (kind==Opening::Triplet) for (float s:{-1.f,1.f}) {
                // Two narrow sidelights separated from the middle sash by
                // full-height masonry. Carry the returns back to the glass.
                float u=x+s*width*.289f;
                wall.face(u-.105f,u+.105f,low,high,z+.054f,salmon);
                Wall detail(wall.kit,wall.kit.trim,wall.edge,wall.half*2);
                detail.side(u-.105f,low,high,z-depth,z+.054f);
                detail.side(u+.105f,low,high,z+.054f,z-depth);
            }
        }
    };

    void end() const;
    void oriel() const;
    void crown(const Segment& cap) const;
    void slip(const Segment& cap) const;
    void podium(bool road) const;
    void corner(bool road,Vec3 foot) const;
};

// Q_8065 shows the left wing before the palms mask it. Five rows with
// two square lights, seven with three, then six with four and a row of
// fans. Each step takes the place of one column of balconies.
template<class Segment>
void Wall<Segment>::end() const {
    const float base=level(0),belt=level(5),neck=level(12),top=level(19);
    Wall detail(kit,kit.trim,edge,2*half);
    for (float s:{-1.f,1.f}) {
        auto wing=[&](int row,int n,float inner,int count,float spacing) {
            float l=s<0?-half:inner,r=s<0?-inner:half;
            Field f{*this,l,0,row,n};
            for (int j=0;j<count;++j) {
                float x=s*(inner+spacing*((s<0?count-1-j:j)+.5f));
                f.slot(x,1.54f);
                if (j) {
                    float u=x-spacing*.5f;
                    detail.face(u-.084f,u+.084f,level(row),level(row+n),.067f,salmon);
                    detail.side(u-.084f,level(row),level(row+n),0,.067f);
                }
            }
            f.gap(r);
        };
        wing(0,5,15.52f,2,2.74f);
        wing(5,7,11.31f,3,3.23f);
        wing(12,6,8.08f,4,3.23f);

        float l=s<0?-half:8.08f,r=s<0?-8.08f:half;
        const float y=level(18);
        face(l,r,y,y+.58f,0);
        for (int i=0;i<4;++i) {
            float x=s*(8.08f+(i+.5f)*3.23f);
            face(x-1.615f,x-1.265f,y+.58f,top,0);
            face(x+1.265f,x+1.615f,y+.58f,top,0);
            aperture(x,2.53f,y+.58f,top,0,.55f,i%2?sea*.78f:sea);
            arch(x,2.53f,top,3.17f,0,.55f);
            for (float dx:{-.53f,.53f}) detail.face(x+dx-.058f,x+dx+.058f,y+.58f,top-.67f,-.483f,steel,Metal);
        }
        detail.ledge(l,r,y+.46f,y+.58f,.132f,-.19f);

        // Deep glazed galleries. The broad lower colonnade terminates one
        // bay farther out than the middle one, leaving a walkable terrace.
        auto rank=[&](int row,int n,int bays,float outer,float z) {
            float a=s<0?-outer:4.03f,b=s<0?-4.03f:outer;
            float low=level(row),high=level(row+n), step=(b-a)/bays;
            Field f{*this,a,z,row,n};
            for (int i=0;i<bays;++i) f.slot(a+(i+.5f)*step,step-(row?.87f:1.02f),Opening::Gallery);
            f.gap(b);
            side(a,low,high,s>0?-.49f:0,z);
            side(b,low,high,z,s<0?-.49f:0);
            ledge(a-.17f,b+.17f,high-.49f,high,z+.281f,-.55f,salmon);
            detail.ledge(a-.22f,b+.22f,high-.211f,high+.049f,z+.414f,z+.138f,sand);
        };
        rank(0,5,3,15.52f,1.37f);
        rank(5,7,2,11.31f,.786f);

        // The two taller bays behind the central oriel rise to the stepped
        // turrets. A blue middle sash has a slim light on either side.
        float a=s<0?-8.08f:4.16f,b=s<0?-4.16f:8.08f;
        Field tower{*this,a,.945f,12,7};
        tower.slot(s*6.12f,2.935f,Opening::Triplet);
        tower.gap(b);
        side(a,neck,top,s>0?.16f:0,.945f);
        side(b,neck,top,.945f,s<0?.16f:0);
        ledge(a,b,top-.318f,top,1.064f,-.37f);
    }
    Field porch{*this,-4.03f,-.49f,0,6};
    for (float s:{-1.f,1.f}) porch.slot(s*1.944f,3.09f,Opening::Triplet);
    porch.gap(4.03f);
    beam(0,(base+level(6))*.5f,-.39f,.37f,level(6)-base,.28f,salmon);
    oriel();

    Field upper{*this,-4.16f,.16f,13,6};
    for (float s:{-1.f,1.f}) {
        float x=s*2.025f;
        upper.slot(x,3.775f,Opening::Gallery);
        arch(x,3.775f,top,2.76f,.16f,2.788f);
        // The aprons here are solid and panelled, unlike the open rails below.
        for (int i=13;i<19;++i) {
            float y=level(i);
            detail.face(x-1.64f,x+1.64f,y+.17f,y+.953f,.123f,salmon);
            detail.face(x-1.55f,x+1.55f,y+.247f,y+.884f,.145f,orange);
        }
    }
    upper.gap(4.16f);
    ledge(-4.16f,4.16f,top-.28f,top,.44f,-2.67f);
    for (float s:{-1.f,1.f}) {
        float x=s*(half-.46f);
        detail.ledge(x-.26f,x+.26f,belt-.76f,belt-.45f,.268f,0);
    }
}

// A shallow bow in plan. Each half is a chord with its own three lights,
// so the two halves reflect different patches of sky. Close the underside
// back to the recessed pier, including the two short chamfers.
template<class Segment>
void Wall<Segment>::oriel() const {
    const float low=level(6),high=level(13);
    const Vec3 spine=at(0,0,1.91f), rear=at(0,0,-.49f);
    for (float s:{-1.f,1.f}) {
        Vec3 shoulder=at(s*3.72f,0,1.216f),root=at(4.03f*s,0,-.49f);
        Segment facet(s<0?shoulder:spine,s<0?spine:shoulder);
        Wall bay(kit,g,facet,3.8f);
        Field f{bay,-1.9f,0,6,6};
        f.slot(0,3.22f,Opening::Triplet);
        f.gap(1.9f);
        float y=level(12);
        bay.face(-1.9f,1.9f,y,y+.73f,0);
        bay.face(-1.9f,-1.593f,y+.73f,high,0);
        bay.face(1.593f,1.9f,y+.73f,high,0);
        bay.aperture(0,3.186f,y+.73f,high,0,1.79f,ink);
        bay.arch(0,3.186f,high,2.98f,0,1.79f);
        bay.ledge(-1.9f,1.9f,high-.31f,high,.102f,-.75f);
        Vec3 a=root,b=shoulder;
        if (s>0) std::swap(a,b);
        g.quad(a+up*low,b+up*low,b+up*high,a+up*high,salmon,Stone);
        auto close=[&](float y,bool lid) {
            Vec3 h=up*y;
            if (lid==(s<0)) g.quad(rear+h,root+h,shoulder+h,spine+h,lid?salmon:umbra,Stone);
            else g.quad(spine+h,shoulder+h,root+h,rear+h,lid?salmon:umbra,Stone);
        };
        close(low,false);
        close(high,true);
    }
    face(-4.16f,-4.03f,level(12),high,.16f,clay);
    face(4.03f,4.16f,level(12),high,.16f,clay);
    side(-4.03f,level(12),high,.16f,-.49f);
    side(4.03f,level(12),high,-.49f,.16f);
}

// The two faintly horseshoe-shaped lancets are inside a single much
// larger pointed recess. Only the central column reaches the inner arch.
// The flat penthouse slab ends behind the outer arch's deep return.
template<class Segment>
void Wall<Segment>::crown(const Segment& cap) const {
    Wall detail(kit,kit.trim,edge,2*half);
    const float low=level(19),roof=level(21),lid=roof+2.56f;
    constexpr float outer=1.044f,inner=.117f,back=-2.14f;
    arch(0,8.32f,lid,6.53f,outer,outer-inner,true);
    ledge(-4.16f,4.16f,low,low+1.24f,outer,back,orange);
    ledge(-4.16f,4.16f,lid-.375f,lid,outer+.095f,-4.21f);
    face(4.16f,-4.16f,roof,lid,-4.21f,clay);
    face(-.159f,.159f,low+1.24f,lid,inner);
    side(-.159f,low+1.24f,lid,back,inner);
    side(.159f,low+1.24f,lid,inner,back);
    // Flared stone capital where the two lancets spring off the pier.
    const float shoulder=low+3.78f;
    Vec3 a=at(-.179f,shoulder,.16f),b=at(.179f,shoulder,.16f);
    Vec3 c=at(.491f,shoulder+.426f,.282f),d=at(-.491f,shoulder+.426f,.282f);
    Vec3 depth=edge.out*.861f;
    g.quad(a,b,c,d,salmon,Stone);
    g.quad(a-depth,a,d,d-depth,clay,Stone);
    g.quad(b,b-depth,c-depth,c,clay,Stone);
    g.quad(d,c,c-depth,d-depth,sand,Stone);
    g.quad(a-depth,b-depth,b,a,umbra,Stone);
    const float end=dot(cap.at(cap.length)-at(0,0,0),edge.along)/scale;
    for (float s:{-1.f,1.f}) {
        float x=s*2.023f;
        float spring=low+4.12f,glaze=low+1.24f,head=roof-.078f;
        face(x-1.864f,x+1.864f,glaze,head,back,sea*.69f,Glass);
        face(x-1.864f,x+1.864f,head,lid,inner);
        arch(x,3.728f,head,head-spring,inner,inner-back,true);
        for (float t:{-1.f,1.f}) {
            float u=x+t*1.864f;
            // Narrow straight jambs spring outwards before the two-centre arc.
            float a=std::min(u,u-t*.219f),b=std::max(u,u-t*.219f);
            face(a,b,glaze,spring-.427f,inner);
            float post=u-t*.219f;
            side(post,glaze,spring-.427f,t<0?inner:back,t<0?back:inner);
            Vec3 p=at(post,spring-.427f,inner),q=at(u,spring,inner);
            Vec3 k=at(u,spring-.427f,inner),d=edge.out*(inner-back);
            if (t<0) {g.tri(k,p,q,orange,Stone); g.quad(p,p-d,q-d,q,clay,Stone);}
            else {g.tri(p,k,q,orange,Stone); g.quad(q,q-d,p-d,p,clay,Stone);}
            detail.face(x+t*.659f-.062f,x+t*.659f+.062f,glaze,spring+2.78f,back+.069f,steel,Metal);
        }
        detail.face(x-1.86f,x+1.86f,spring-.326f,spring-.193f,back+.089f,steel,Metal);
        detail.face(x-1.86f,x+1.86f,glaze+.83f,glaze+.939f,back+.089f,steel,Metal);
        for (float t:{-1.f,1.f}) {
            float u=x+t*.851f;
            detail.face(u-.796f,u+.796f,low+.228f,low+1.004f,outer+.038f,salmon);
            detail.face(u-.702f,u+.702f,low+.325f,low+.929f,outer+.083f,orange);
        }
        float a=s<0?-4.16f:3.887f,b=s<0?-3.887f:4.16f;
        face(a,b,glaze,lid,inner);
        side(s*3.887f,glaze,lid,s<0?inner:back,s<0?back:inner);

        // A tall, slit-like blue door and a curved Juliet balcony in each
        // projecting fin. The backs of the fins extend down to the roof.
        x=s*6.12f;
        constexpr float z=1.286f;
        float left=x-1.96f,right=x+1.96f,h=roof+7.21f;
        face(left,x-1.328f,low,h,z);
        face(x+1.328f,right,low,h,z);
        face(x-1.328f,x+1.328f,low,low+.42f,z);
        face(x-1.328f,x+1.328f,roof-.73f,h,z);
        side(left,low,h,-4.14f,z);
        side(right,low,h,z,-4.14f);
        face(right,left,roof,h,-4.14f,clay);
        aperture(x,2.656f,low+.42f,roof-.73f,z,.627f,sea*.82f);
        detail.face(x-.071f,x+.071f,low+.42f,roof-.73f,.757f,steel,Metal);
        for (int i=0;i<7;++i) {
            auto pt=[&](int j,float y,float r) {
                float theta=(j/7.f-.5f)*pi;
                return at(x+1.661f*std::sin(theta),low+y,1.274f+r*std::cos(theta));
            };
            Vec3 a0=pt(i,-.098f,.816f),b0=pt(i+1,-.098f,.816f);
            Vec3 centre=at(x,low-.098f,1.274f);
            g.quad(a0,b0,b0+up*.409f,a0+up*.409f,salmon,Stone);
            g.tri(centre,b0,a0,clay,Stone);
            g.tri(centre+up*.409f,a0+up*.409f,b0+up*.409f,sand,Stone);
            kit.trim.quad(pt(i,.31f,.756f),pt(i+1,.31f,.756f),pt(i+1,1.29f,.756f),pt(i,1.29f,.756f),
                          sea*.71f,Glass);
            kit.trim.quad(pt(i,1.29f,.79f),pt(i+1,1.29f,.79f),pt(i+1,1.384f,.79f),pt(i,1.384f,.79f),
                          bronze,Metal);
        }
        // Stepped outline against the sky. The original basin lookout
        // remains the highest point at 110 m.
        beam(x,h-.114f,-1.42f,3.92f,.236f,5.42f,salmon);
        beam(x,h+.417f,-1.46f,2.79f,.84f,5.05f,orange);
        for (float t:{-1.f,1.f}) {
            beam(x+t*1.069f,h+1.452f,-1.46f,.651f,1.247f,5.09f,salmon);
            beam(x+t*.629f,h+1.113f,-1.46f,.231f,.564f,5.09f,orange,215);
        }
        detail.ledge(x-.494f,x+.494f,roof+3.59f,roof+3.797f,1.405f,1.27f,salmon);
        detail.face(x+.328f,x+.494f,roof+2.12f,roof+3.59f,1.356f,salmon);

        // The outer rooms step down twice, from twin pointed glazing to
        // the square light over the pergola. Follow the actual cap mitres.
        float limit=s<0?dot(at(0,0,0)-cap.a,edge.along)/scale:end;
        auto panel=[&](float from,float to,float u,float w,float sill,float head,float top,bool pointed) {
            float a=s<0?-to:from,b=s<0?-from:to;
            u*=s;
            float front=-.57f;
            face(a,u-w*.5f,low,top,front);
            face(u+w*.5f,b,low,top,front);
            face(u-w*.5f,u+w*.5f,low,sill,front);
            face(u-w*.5f,u+w*.5f,head,top,front);
            aperture(u,w,sill,head,front,.871f,sea);
            if (pointed) arch(u,w,head,3.77f,front,.871f,true);
            for (float y:{sill+.713f,head-3.78f,head-2.99f}) {
                if (y>sill) detail.face(u-w*.5f,u+w*.5f,y,y+.133f,-1.336f,steel,Metal);
            }
            detail.face(u-.062f,u+.062f,sill,head-.77f,-1.374f,ink,Metal);
            if (pointed) for (float t:{-1.f,1.f}) {
                float v=u+t*(w*.5f+.067f);
                detail.face(v-.067f,v+.067f,sill,head,.014f+front,salmon);
            }
        };
        panel(8.08f,11.48f,9.78f,2.752f,low+.37f,roof-.14f,roof+1.82f,true);
        panel(11.48f,14.88f,13.18f,2.752f,low+.37f,roof-.14f,roof+1.82f,true);
        panel(14.88f,limit,(limit+14.88f)*.5f,3.07f,low+3.87f,roof-.84f,roof+.53f,false);
        for (int i=0;i<2;++i) {
            float l=i?14.88f:8.08f,r=i?limit:14.88f,top=roof+(i?.53f:1.82f);
            ledge(s<0?-r:l,s<0?-l:r,top-.268f,top,-.459f,-4.23f);
            float u=s*(r-.195f);
            beam(u,top+.448f,-2.28f,.39f,.91f,3.87f,salmon);
            beam(u-s*.372f,top+.23f,-2.28f,.36f,.47f,3.87f,orange,215);
            face(s<0?-l:r,s<0?-r:l,roof,top,-4.23f,clay);
        }
        side(s*14.88f,roof+.53f,roof+1.82f,s<0?-4.23f:-.57f,s<0?-.57f:-4.23f);
        // Return to the actual mitre below the roof. Extending the whole
        // parapet down would fill the adjacent face's last arched window.
        float join=dot(cap.a-edge.a,edge.out);
        side(s*limit,low,roof,s<0?join:-.57f,s<0?-.57f:join);
        side(s*limit,roof,roof+.53f,s<0?-4.23f:-.57f,s<0?-.57f:-4.23f);
        for (float u:{11.69f,15.02f,18.35f})
            beam(s*u,low+1.19f,.706f,.236f,2.38f,.287f,salmon);
        beam(s*15.02f,low+2.353f,.709f,7.21f,.21f,.347f,sand);
        piece(kit.pergola,s*14.98f,low+2.447f,.352f,{1,1,1},{1,1,1},215);
    }
}

// The two gallery stacks have small square vents on the piers. At the
// lowest string three more openings step forward across the deep centre.
// Above the visible part of Q_8122 continue the same vertical divisions.
template<class Segment>
void Wall<Segment>::slip(const Segment& cap) const {
    Wall detail(kit,kit.trim,edge,half*2);
    const float base=level(0),belt=level(5),high=level(19),top=level(21);
    constexpr float centre=3.6f, slot=3.75f;
    for (float s:{-1.f,1.f}) {
        float x=centre+s*7.45f;
        float l=s<0?-half:x+3.7f,r=s<0?x-3.7f:half;
        for (int row:{0,5,12}) {
            int n=row?7:5;
            Field outer{*this,l,0,row,n};
            if (s<0) for (float u:{-17.18f,-13.35f,-9.54f}) outer.slot(u,1.67f);
            else outer.slot(17.12f,1.67f);
            outer.gap(r);

            float z=row?1.035f:.627f;
            Field deck{*this,x-3.7f,z,row,n};
            auto pier=[&](float u) {
                deck.gap(u-.217f);
                deck.cursor=u+.217f;
                float dz=.236f/.45f;
                bands(kit.vents[row>0],at(u,level(row),z-dz),{.434f*scale,1,dz});
            };
            pier(x-3.009f);
            deck.slot(x,4.83f,Opening::Gallery);
            pier(x+3.009f);
            deck.gap(x+3.7f);
            float low=level(row),end=level(row+n),cleft=row?-1.46f:0;
            side(x-3.7f,low,end,s<0?0:cleft,z);
            side(x+3.7f,low,end,z,s<0?cleft:0);
            if (row>0) for (int k=2;k<n;k+=3)
                ledge(x-2.42f,x+2.42f,level(row+k)-.34f,level(row+k)+.074f,z+.037f,-.44f,orange);
        }
        ledge(x-3.84f,x+3.84f,belt-.736f,belt+.02f,1.56f,-1.49f,orange);
        detail.ledge(x-3.94f,x+3.94f,belt-.244f,belt+.097f,1.768f,1.49f,salmon);
    }
    const float l=centre-slot,r=centre+slot;
    Field porch{*this,l,1.621f,0,5};
    for (int i=-1;i<=1;++i) porch.slot(centre+i*2.38f,1.83f,Opening::Gallery);
    porch.gap(r);
    side(l,base,belt,.627f,1.621f);
    side(r,base,belt,1.621f,.627f);
    ledge(l-.29f,r+.29f,belt-1.03f,belt-.27f,1.918f,-1.75f);
    detail.ledge(l-.32f,r+.32f,belt-.45f,belt-.21f,2.036f,1.87f,sand);

    for (int row:{5,12}) {
        Field slit{*this,l,-1.46f,row,7};
        for (float s:{-1.f,1.f}) slit.slot(centre+s*1.58f,1.72f);
        slit.gap(r);
    }
    ledge(l,r,high-.57f,high,-1.18f,-2.74f,clay);
    face(l,r,high,top,-1.46f,clay);
    for (float s:{-1.f,1.f}) {
        // Retain the setback and rooms of the loft against the common cap.
        Vec3 corner=s<0?cap.a:cap.at(cap.length);
        float end=dot(corner-at(0,0,0),edge.along)/scale;
        float a=s<0?end:r,b=s<0?l:end;
        float z=-.57f;
        int count=s<0?4:3;
        float step=(b-a)/count;
        for (int i=0;i<count;++i) {
            float x=a+step*(i+.5f),w=.64f*step;
            face(x-.5f*step,x-.5f*w,high,top,z);
            face(x+.5f*w,x+.5f*step,high,top,z);
            face(x-.5f*w,x+.5f*w,high,high+1.32f,z);
            aperture(x,w,high+1.32f,top,z,.932f,i%2?sea:sea*.72f);
            arch(x,w,top,2.86f,z,.932f);
            detail.face(x-.062f,x+.062f,high+1.32f,top-.73f,-1.428f,steel,Metal);
            detail.face(x-w*.5f,x+w*.5f,high+3.83f,high+3.958f,-1.418f,steel,Metal);
        }
        side(s<0?b:a,high,top,s<0?z:-1.46f,s<0?-1.46f:z);
        float join=dot(corner-edge.a,edge.out);
        side(end,high,top,s<0?join:z,s<0?z:join);
        ledge(a,b,top-.416f,top,.886f,-3.49f);
    }
    ledge(l,r,top-.39f,top,-.923f,-2.33f);
}

// Both elevations terminate on the same skew bisector. Carry even the
// undersides round the bend, where the street camera looks almost along it.
template<class Segment>
void Wall<Segment>::corner(bool road,Vec3 foot) const {
    Vec3 root=at(road?half:-half,0,0),v=foot-root;
    auto turn=[&](int row,float width,float h,float z,float left,float right) {
        float y=level(row);
        Vec3 a=at(road?half:-half,0,z),b=root+v*(z/dot(edge.out,v));
        if (!road) std::swap(a,b);
        g.quad(a+up*(y-h),b+up*(y-h),b+up*y,a+up*y,salmon,Stone);
        g.tri(root+up*y,a+up*y,b+up*y,salmon,Stone);
        g.tri(root+up*(y-h),b+up*(y-h),a+up*(y-h),clay,Stone);
        float l=road?left:-half,r=road?half:-width;
        float farL=road?-half:width, farR=road?right:half;
        for (auto [start,end]:{std::pair{l,r},std::pair{farL,farR}}) {
            face(start,end,y-h,y,z,salmon);
            g.quad(at(start,y-h,0),at(end,y-h,0),at(end,y-h,z),at(start,y-h,z),clay,Stone);
            g.quad(at(start,y,z),at(end,y,z),at(end,y,0),at(start,y,0),salmon,Stone);
        }
    };
    turn(5,15.52f,.635f,.813f,14.75f,-7.55f);
    turn(12,11.31f,.206f,.188f,14.75f,-7.55f);
    turn(19,8.08f,.431f,1.341f,7.35f,-.15f);
}

// The number is on the left of the end wall, directly above a shutter.
// The parking screens stop short of the open storey below the first string.
template<class Segment>
void Wall<Segment>::podium(bool road) const {
    Wall detail(kit,kit.trim,edge,half*2);
    const float top=level(0);
    const float left=road?-8.28f:-15.89f,right=road?15.99f:15.89f;
    constexpr float plinth=5.27f,screen=12.79f;
    auto louvre=[&](float x,float width,float low,float high,float z) {
        aperture(x,width,low,high,z,.28f,umbra,Metal);
        piece(kit.grille,x,low,z-.19f,{width,high-low,1},{1,1,1},215);
    };
    // The narrow corner pier and both ends of the side wall stay on the
    // parcel line. The lower edge of every garage is behind that line.
    face(-half,-half+.34f,-.25f,top,0);
    face(half-.34f,half,-.25f,top,0);
    side(-half+.34f,-.25f,top,0,-.71f);
    side(half-.34f,-.25f,top,-.71f,0);
    auto wing=[&](float a,float b,int count) {
        float step=(b-a)/count;
        for (int i=0;i<count;++i) {
            float x=a+(i+.5f)*step, w=std::min(2.52f,step-.95f);
            face(x-step*.5f,x-w*.5f,-.25f,top,-.71f);
            face(x+w*.5f,x+step*.5f,-.25f,top,-.71f);
            face(x-w*.5f,x+w*.5f,-.25f,plinth,-.71f,clay);
            louvre(x,w,plinth,10.13f,-.71f);
            face(x-w*.5f,x+w*.5f,10.13f,top,-.71f);
        }
    };
    wing(-half+.34f,left,2);
    wing(right,half-.34f,road?1:2);
    if (!road) {
        const float u=-21.954f;
        detail.ledge(u-1.002f,u+1.002f,10.12f,12.49f,-.537f,-.71f,salmon);
        for (float x:{u-.475f,u+.475f}) {
            beam(x,11.236f,-.381f,.176f,1.62f,.324f,cream,215);
            beam(x,10.483f,-.361f,.821f,.157f,.34f,cream,215);
            // Short ascending serif, with the shaded underside visible at G.
            Vec3 a=at(x-.409f,11.776f,-.221f),b=at(x-.042f,11.992f,-.221f);
            Vec3 d=edge.out*.303f,h=up*.128f;
            kit.trim.quad(a,b,b+h,a+h,cream,Stone);
            kit.trim.quad(a,a-d,b-d,b,clay,Stone);
            kit.trim.quad(a+h,b+h,b+h-d,a+h-d,sand,Stone);
        }
    }
    int n=road?3:4;
    float step=(right-left)/n;
    side(left,-.25f,plinth,-.71f,-.472f);
    side(right,-.25f,plinth,-.472f,-.71f);
    for (int i=0;i<n;++i) {
        float a=left+i*step,b=a+step;
        face(a,a+.588f,-.25f,plinth,-.472f);
        face(b-.588f,b,-.25f,plinth,-.472f);
        face(a+.588f,b-.588f,3.71f,plinth,-.472f);
        aperture((a+b)*.5f,step-1.176f,-.25f,3.71f,-.472f,1.287f,umbra,Metal);
        piece(kit.shutter,(a+b)*.5f,.255f,-1.702f,{step-1.176f,3.06f,1},{1,1,1},215);
    }
    ledge(-half+.38f,half-.38f,plinth-.442f,plinth,-.052f,-1.82f,clay);
    detail.ledge(-half+.37f,half-.37f,plinth-.702f,plinth-.528f,-.172f,-.78f,salmon);

    auto bank=[&](float a,float b,int count,float z) {
        float step=(b-a)/count;
        side(a,plinth,top,-.71f,z);
        side(b,plinth,top,z,-.71f);
        for (int i=0;i<count;++i) {
            float x=a+(i+.5f)*step, w=step-(road?.99f:1.34f);
            face(x-step*.5f,x-w*.5f,plinth,top,z,salmon);
            face(x+w*.5f,x+step*.5f,plinth,top,z,salmon);
            if (!road && count==2) face(x-w*.5f,x+w*.5f,plinth,screen,z);
            else louvre(x,w,plinth,screen,z);
            // The opening above already includes the full sill and the
            // grille below includes its head. Only the fascia lies between.
            face(x-w*.5f,x+w*.5f,screen,screen+.743f,z,salmon);
            aperture(x,w,screen+.743f,top,z,1.742f,ink,Glass);
            detail.face(x-w*.5f,x+w*.5f,screen+1.42f,screen+1.644f,z-.202f,sand);
        }
    };
    if (road) {
        bank(left,-.178f,1,-.437f);
        bank(-.178f,7.968f,3,-.24f);
        bank(7.968f,right,1,-.437f);
    } else {
        bank(left,-4.13f,3,-.283f);
        bank(-4.13f,4.13f,2,-.548f);
        bank(4.13f,right,3,-.283f);
    }
    ledge(left-.27f,right+.27f,top-.584f,top-.041f,-.072f,-2.52f,clay);
    detail.ledge(left-.31f,right+.31f,top-.813f,top-.581f,-.096f,-.53f,sand);
}

template<class Segment>
void Kit::build(Geo& g,const Segment& foot,const Segment& wall,const Segment& cap) {
    bool road=wall.out.z<-.94f;
    Wall(*this,g,foot,road?42.6f:46.6f).podium(road);
    Wall f(*this,g,wall,road?38.f:42.f);
    if (road) f.slip(cap);
    else {
        f.end();
        f.crown(cap);
    }
    f.corner(road,foot.at(road?foot.length:0));
    auto detail=trim.finish(scene);
    scene.objects.push_back({detail,{},0,{1,1,1},{1,1,1},0,46});
    scene.objects.push_back({detail,{},0,{1,1,1},{1,1,1},46,215});
}

} // namespace pearl::districts::eleven
