#pragma once
// The two walls visible on the drive past Tower 8. Private to Districts.cpp.
#include "MarinaTowers.hpp"

namespace pearl::districts::nine {

inline bool fits(const Way& w,const Ring& ring) {
    constexpr Vec3 corners[]{{-985.84f,0,-315.59f},{-959.79f,0,-283.05f},
                             {-915.25f,0,-318.90f},{-941.98f,0,-351.57f}};
    if (w.id!=548166243 || !w.closed || w.pts.size()!=4 || ring.size()!=4 ||
        w.get("pearl")!="building" || w.get("building")!="apartments" ||
        w.get("name")!="Porto Arabia Tower 9" || w.get("building:levels")!="25" ||
        buildingMinHeight(w)!=0 || buildingHeight(w)!=110) return false;
    // cleanRing has already resolved winding. Locate the approach corner.
    for (int start=0;start<4;++start) {
        if (length(ring[start]-corners[0])>=.025f) continue;
        for (int j=1;j<4;++j)
            if (!(length(ring[(start+j)%4]-corners[j])<.025f)) return false;
        return true;
    }
    return false;
}

constexpr Color rose{.731f,.649f,.638f}, clay{.637f,.571f,.568f}, chalk{.943f,.884f,.820f},
                shell{.806f,.726f,.709f}, shadow{.352f,.237f,.213f}, deep{.122f,.092f,.098f},
                marine{.138f,.511f,.569f}, ink{.104f,.182f,.218f}, milk{.993f,.927f,.833f};
template<size_t N> using Models=std::array<uint32_t,N>;
template<size_t N> using Save=Models<N>(*)(Scene&,std::array<Geo,N>);
enum class Kind { Light, Vent, Gallery };

// One aperture stack between continuous masonry jambs. The front plane is
// zero. Each placement scales depth independently of width and floor pitch.
struct Stack : Elevation {
    float pitch;
    bool last;
    Stack(int n,float step,int band):Elevation(Bay::Porto,n,band==0?Lod::Near:band==1?Lod::Middle:Lod::Far),
                                     pitch(step),last(band==3) {}

    void windows(bool vent) {
        float sill=vent?1.81f:1.03f, head=vent?2.66f:2.91f;
        if (last) face(0,0,2,rows*pitch,-1,vent?deep:ink,Glass);
        face(0,0,2,sill,0,rose,Stone);
        for (int i=0;i<rows;++i) {
            float y=i*pitch;
            face(0,y+head,2,pitch-head+(i+1<rows?sill:0),0,rose,Stone);
            if (last) continue;
            bool blue=!vent && (i==1 || i==rows-1);
            Color light=vent?deep:blue?marine:ink;
            marina::graded(*this,0,y+sill,2,head-sill,-1,light*.77f,light,.71f,Glass);
            if (far) continue;
            g.quad({-1,y+head,-1},{1,y+head,-1},{1,y+head,0},{-1,y+head,0},shadow,Stone);
            g.quad({-1,y+sill,0},{1,y+sill,0},{1,y+sill,-1},{-1,y+sill,-1},shell,Stone);
            if (vent) continue;
            if (blue || near) face(i%2?-.143f:.14f,y+sill,.082f,head-sill,-.91f,bronze,Metal);
            if (near) {
                face(0,y+head-.092f,2,.092f,-.751f,deep,Metal);
                for (float s:{-1.f,1.f}) face(.96f*s,y+sill,.08f,head-sill,-.923f,bronze,Metal);
                relief(0,y+sill-.088f,2.035f,.088f,.105f,shell,Stone,-.045f,TopBottom);
            }
        }
    }

    void galleries() {
        if (far) face(0,0,2,rows*pitch,-1,ink*.76f,Glass);
        for (int i=0;i<rows;++i) {
            float y=i*pitch;
            // A strip of shadow separates the low parapet from the slab.
            if (last) {
                face(0,y,2,1.21f,0,shell,Stone);
                continue;
            }
            face(0,y,2,.47f,0,shell,Stone);
            face(0,y+.91f,2,.405f,-.055f,chalk,Stone);
            g.quad({-1,y-.14f,-1},{1,y-.14f,-1},{1,y,0},{-1,y,0},shadow,Stone);
            if (far) continue;
            marina::graded(*this,0,y+.4f,2,pitch-.4f,-1,ink,ink*.77f,.54f,Glass);
            g.quad({-1,y+.47f,0},{1,y+.47f,0},{1,y+.47f,-1},{-1,y+.47f,-1},shell,Stone);
            face(0,y+.47f,2,.44f,-.093f,clay,Stone);
            unsigned returns=near?unsigned(TopBottom):0u;
            relief(0,y+.176f,2,.175f,.038f,chalk,Stone,-.008f,returns);
            if (near) relief(0,y+.583f,2,.183f,-.019f,shell,Stone,-.093f,TopBottom);
            relief(0,y+1.218f,2,.116f,.012f,milk,Stone,-.076f,returns);
            if (near) {
                for (float x:{-.34f,.34f}) face(x,y+.47f,.059f,pitch-.47f,-.969f,bronze,Metal);
                face(0,y+3.18f,2,.086f,-.972f,bronze,Metal);
            }
        }
    }
};

// One scalable barrel, including the haunches above it. The lining stands
// proud of the springers in the close views.
inline Geo arch(int band) {
    Geo g;
    auto curve=Geo::archCurve(.5f,.76f,ArchShape::Round,band==0?14:band==1?8:4);
    for (size_t j=1;j<curve.size();++j) {
        Vec3 a{curve[j-1].x,curve[j-1].y,0}, b{curve[j].x,curve[j].y,0};
        Vec3 d{0,0,1};
        g.quad(a,b,{b.x,1,0},{a.x,1,0},rose,Stone);
        if (band<2) {
            g.quad(a,a-d,b-d,b,shadow,Stone);
            auto outer=[](Vec3 q){return Vec3{q.x*1.119f,q.y*1.096f,.061f};};
            g.quad(a,b,outer(b),outer(a),chalk,Stone);
            if (band==0) g.quad(outer(a),outer(b),outer(b)-d*.061f,outer(a)-d*.061f,shell,Stone);
        }
    }
    return g;
}

// Open cross grille. The horizontal pieces sit just ahead of the uprights,
// with a dark cavity behind both. At a distance only the recessed panel shows.
inline Geo grille(bool close) {
    Geo g;
    g.quad({0,0,-.26f},{1,0,-.26f},{1,1,-.26f},{0,1,-.26f},deep,Stone);
    for (int i=0;i<=6;++i) {
        float l=std::max(0.f,(i-.313f)/6), r=std::min(1.f,(i+.313f)/6);
        g.quad({l,0,-.028f},{r,0,-.028f},{r,1,-.028f},{l,1,-.028f},rose,Stone);
    }
    int bars=close?8:6;
    for (int i=0;i<=bars;++i) {
        float a=std::max(0.f,(i-.315f)/bars), b=std::min(1.f,(i+.315f)/bars);
        g.quad({0,a,0},{1,a,0},{1,b,0},{0,b,0},rose,Stone);
        if (close && i) g.quad({0,a,-.061f},{1,a,-.061f},{1,a,0},{0,a,0},shadow,Stone);
    }
    return g;
}

inline Geo knee(bool close) {
    Geo g;
    constexpr GeoPt profile[]{{0,0},{.15f,.48f},{.44f,.785f},{1,1}};
    for (int j=close?1:3;j<=3;++j) {
        GeoPt a=profile[close?j-1:0], b=profile[j];
        g.quad({-.5f,a.y,a.x},{.5f,a.y,a.x},{.5f,b.y,b.x},{-.5f,b.y,b.x},chalk,Stone);
        for (float sign:{-.5f,.5f}) {
            Vec3 p{sign,a.y,a.x}, q{sign,b.y,b.x};
            if (sign<0) std::swap(p,q);
            g.tri(p,q,{sign,1,0},shell,Stone);
        }
    }
    return g;
}

inline Geo balusters(int n) {
    Geo g;
    for (int i=0;i<n;++i) {
        float x=(i+.5f)/n-.5f;
        g.quad({x-.018f,0,0},{x+.018f,0,0},{x+.012f,1,0},{x-.012f,1,0},milk,Stone);
    }
    return g;
}

// Q_7974 through Q_7992. The open drum stays on the first broad stack
// as the nearer Tower 8 trellis moves across the roofline.
inline Geo lantern(int band) {
    Geo g;
    int n=band<2?16:band==2?10:7;
    if (band<2) {
        g.lathe({},up,{{2.11f,102.96f},{2.11f,104.48f},{2.29f,104.62f},{0,104.62f}},shell,Stone,n);
        g.lathe({},up,{{0,107.56f},{2.458f,107.56f},{2.458f,107.83f},{2.24f,107.97f},
                      {1.76f,108.71f},{.87f,109.21f},{0,109.43f}},milk,Stone,n,false,64);
        g.cone(up*109.36f,up*110,.099f,.041f,bronze,Metal,5);
    } else {
        g.lathe({},up,{{2.11f,102.96f},{2.19f,104.62f},{0,104.62f}},shell,Stone,n);
        g.lathe({},up,{{0,107.56f},{2.458f,107.56f},{1.69f,108.83f},{0,109.43f}},milk,Stone,n,false,64);
    }
    int count=band<3?8:4;
    for (int j=0;j<count;++j) {
        Vec3 q=right(j*2*geo_detail::kPi/count)*1.943f;
        g.lathe(q,up,{{.198f,104.62f},{.198f,107.57f}},milk,Stone,band==0?7:band==1?5:3);
    }
    return g;
}

struct Kit {
    Scene& scene;
    Geo& trim;
    float base,pitch;
    Models<4> bays[3][2],drum;
    Models<3> heads;
    Models<2> screen,bracket,rail;
    Kit(Scene& s,Geo& detail,float y,float step,Save<4> save,Save<3> arcade,Save<2> close)
        :scene(s),trim(detail),base(y),pitch(step) {
        for (Kind kind:{Kind::Light,Kind::Vent,Kind::Gallery}) for (int n:{4,5}) {
            auto make=[&](int band) {
                Stack f(n,pitch,band);
                if (kind==Kind::Gallery) f.galleries();
                else f.windows(kind==Kind::Vent);
                return std::move(f.g);
            };
            bays[int(kind)][n-4]=save(s,{make(0),make(1),make(2),make(3)});
        }
        heads=arcade(s,{arch(0),arch(1),arch(2)});
        drum=save(s,{lantern(0),lantern(1),lantern(2),lantern(3)});
        screen=close(s,{grille(true),grille(false)});
        bracket=close(s,{knee(true),knee(false)});
        rail=close(s,{balusters(13),balusters(7)});
    }
    template<class Segment> void build(Geo& g,const Segment& foot,const Segment& wall,const Segment& cap) const;
};

// x increases to the right when facing an elevation. z is positive towards
// the camera. The plot and inset shaft have separate origins and widths.
template<class Segment>
struct Wall {
    const Kit& kit;
    Geo& g;
    const Segment& edge;
    float half,scale;
    Wall(const Kit& k,Geo& shellGeo,const Segment& e,float width)
        :kit(k),g(shellGeo),edge(e),half(width*.5f),scale(e.length/width) {}
    Vec3 at(float x,float y,float z) const {return edge.at(edge.length*.5f+x*scale,y,z);}
    float level(int row) const {return kit.base+kit.pitch*row;}

    template<size_t N>
    void place(const Models<N>& ids,float x,float y,float z,Vec3 size,Color c={1,1,1}) const {
        constexpr float distance[]{0,46,215,N==3?1100.f:938.f,16000};
        size.x*=scale;
        for (size_t i=0;i<N;++i)
            kit.scene.objects.push_back({ids[i],at(x,y,z),edge.yaw,size,c,distance[i],distance[i+1]});
    }
    void face(float l,float r,float bottom,float top,float z,Color c=rose,Material m=Stone) const {
        g.quad(at(l,bottom,z),at(r,bottom,z),at(r,top,z),at(l,top,z),c,m);
    }
    void side(float x,float y,float high,float from,float to,Color c=clay) const {
        g.quad(at(x,y,from),at(x,y,to),at(x,high,to),at(x,high,from),c,Stone);
    }
    void course(float l,float r,float y,float h,float back,float z,Color c=shell) const {
        face(l,r,y,y+h,z,c);
        kit.trim.quad(at(l,y,back),at(r,y,back),at(r,y,z),at(l,y,z),c*.74f,Stone);
        kit.trim.quad(at(l,y+h,z),at(r,y+h,z),at(r,y+h,back),at(l,y+h,back),c,Stone);
    }
    void opening(float x,float w,float top,float rise,float z,float depth) const {
        place(kit.heads,x,top-rise,z,{w,rise,depth});
    }
    void archLight(float x,float w,float low,float top,float rise,float z,float depth,Color tint) const {
        float l=x-w*.5f,r=x+w*.5f,back=z-depth;
        face(l,r,low,top,back,tint,Glass);
        Wall trim(kit,kit.trim,edge,half*2);
        trim.side(l,low,top-rise,z,back,shadow);
        trim.side(r,low,top-rise,back,z,clay);
        opening(x,w,top,rise,z,depth);
        kit.trim.quad(at(l,low,z),at(r,low,z),at(r,low,back),at(l,low,back),shell,Stone);
    }
    void vent(float x,float y,float w,float h,float z) const {
        face(x-w*.5f,x+w*.5f,y,y+h,z-.33f,clay*.77f);
        place(kit.screen,x-w*.5f,y,z,{w,h,1});
    }
    void stack(Kind kind,float x,float w,int row,int n,float z,float depth) const {
        // Distribute four- and five-storey units without stretching a floor.
        int fives=n%4;
        for (int j=0;j<n;) {
            int count=fives-- > 0?5:4;
            float t=kind==Kind::Gallery?1.f:.973f+.009f*(int(33+x+j)%4);
            place(kit.bays[int(kind)][count-4],x,level(row+j),z,{w*.5f,1,depth},{t,t,t});
            j+=count;
        }
    }

    // Fill each stretch between two changes in plane. All apertures are
    // cut through the plaster, including the narrow lights beside the decks.
    struct Field {
        const Wall& wall;
        float cursor,z;
        int row,n;
        void gap(float end) {
            if (end>cursor) wall.face(cursor,end,wall.level(row),wall.level(row+n),z);
            cursor=end;
        }
        void slot(float x,float w,Kind kind=Kind::Light,bool crown=false) {
            float a=x-w*.5f,b=x+w*.5f;
            gap(a);
            cursor=b;
            bool deck=kind==Kind::Gallery;
            float depth=deck?2.47f:kind==Kind::Vent?.33f:.43f;
            float inset=deck?.164f:0;
            float low=wall.level(row), high=wall.level(row+n);
            Wall trim(wall.kit,wall.kit.trim,wall.edge,wall.half*2);
            auto& cheeks=deck?wall:trim;
            cheeks.side(a,low,high,z,z-inset-depth,shadow);
            cheeks.side(b,low,high,z-inset-depth,z,clay);
            wall.stack(kind,x,w,row,n,z-inset,depth);
            if (crown) wall.opening(x,w,high,2.24f,z,depth+inset);
        }
    };

    void podium(bool slip) const;
    void podiumTurn(float x,float belt,float sill) const;
    void number(float x,float y) const;
    void avenue() const;
    void end() const;
    void loft(bool slip,Vec3 footCorner,const Segment& cap) const;
    void turn(bool slip,Vec3 footCorner) const;
};

// The centre projects twice, first over the parking arcade and again at
// the paired arches. The three and four outer stacks run up to fanlights.
template<class Segment>
void Wall<Segment>::avenue() const {
    Wall trim(kit,kit.trim,edge,half*2);
    const float base=level(0), low=level(4), mid=level(9), high=level(10), cap=level(19);
    constexpr float axis=-1.6f;
    auto wing=[&](float l,float r,float x,int start) {
        Field f{*this,l,0,start,18-start};
        f.slot(x,1.84f);
        f.gap(r);
        face(l,x-1.36f,level(18),cap,0);
        face(x+1.36f,r,level(18),cap,0);
        face(x-1.36f,x+1.36f,level(18),level(18)+.79f,0);
        archLight(x,2.72f,level(18)+.79f,cap,2.29f,0,.71f,ink);
        if (start<7) trim.course(x-1.29f,x+1.29f,level(7)-.73f,.116f,-.08f,.133f,shell);
    };
    wing(-half,-21.61f,-23.64f,0);
    wing(-21.61f,-17.62f,-19.57f,0);
    wing(-17.62f,-14.35f,-15.73f,4);
    wing(9,13.19f,10.89f,9);
    wing(14.05f,17.31f,15.21f,0);
    face(13.19f,14.05f,low,cap,0);
    wing(17.31f,21.47f,19.39f,0);
    wing(21.47f,half,23.64f,0);

    // The diagonal end of the bottom gallery has a pierced stone panel
    // between the ledges. It turns into the wing at the shaft plane.
    float front[2]{};
    for (float s:{-1.f,1.f}) {
        float x=axis+s*14.67f, end=s<0?-17.62f:14.05f;
        Vec3 a=at(x,0,1.78f),b=at(end,0,0);
        if (s<0) std::swap(a,b);
        Segment cheek(a,b);
        Wall turn(kit,g,cheek,2);
        turn.face(-1,-.61f,base,low,0);
        turn.face(.61f,1,base,low,0);
        turn.face(-.61f,.61f,base,low,-.36f,clay*.77f);
        turn.opening(0,1.22f,low-.28f,1.06f,.034f,.34f);
        Wall vents(kit,kit.trim,cheek,2);
        for (int j=0;j<4;++j) {
            float y=level(j);
            vents.face(-.61f,.61f,y,y+.22f,0);
            vents.face(-.61f,.61f,level(j+1)-.22f,level(j+1),0);
            vents.vent(0,y+.22f,1.22f,kit.pitch-.44f,.028f);
        }
        // Intersect the fascia with both adjoining planes. A square
        // end here would leave daylight through the bevel at the turn.
        Vec3 nose=at(x,0,1.78f);
        Vec3 joint=nose+(edge.out+cheek.out)*(.14f/(1+dot(edge.out,cheek.out)));
        Vec3 tip=at(end,0,0)+edge.along*(.14f/dot(edge.along,cheek.out));
        front[s>0]=dot(joint-at(0,0,0),edge.along)/scale;
        Vec3 p=at(front[s>0],0,-.1f),q=at(end,0,-.1f);
        if (s<0) {std::swap(joint,tip); std::swap(p,q);}
        Vec3 y=up*(low-.36f), h=up*low;
        g.quad(joint+y,tip+y,tip+h,joint+h,shell,Stone);
        kit.trim.quad(p+y,q+y,tip+y,joint+y,clay,Stone);
        kit.trim.quad(joint+h,tip+h,q+h,p+h,shell,Stone);
    }
    Field lower{*this,axis-14.67f,1.78f,0,4};
    for (int j=0;j<8;++j) {
        float x=axis+(j-3.5f)*3.61f;
        if (j==3 || j==4) lower.slot(x,1.695f);
        else {
            lower.slot(x,2.76f,Kind::Gallery,true);
            place(kit.rail,x,level(3)+1.254f,1.397f,{2.76f,.413f,1});
            trim.face(x-1.38f,x+1.38f,level(3)+1.64f,level(3)+1.725f,1.456f,chalk);
        }
    }
    lower.gap(axis+14.67f);
    course(front[0],front[1],low-.36f,.36f,-.1f,1.92f);
    trim.course(front[0],front[1],low-.199f,.137f,1.88f,2.006f,chalk);

    // Four recessed loggias flank two broad blue lights. Their upper
    // pair of heads sits one floor higher, on a bracketed shared balcony.
    Field centre{*this,-14.35f,1.13f,4,5};
    for (int j=0;j<6;++j) {
        float x=axis+(j-2.5f)*4.25f;
        if (j==2 || j==3) centre.slot(x,2.826f);
        else centre.slot(x,2.96f,Kind::Gallery,true);
    }
    centre.gap(11.15f);
    side(-14.35f,low,mid,0,1.13f);
    side(11.15f,low,mid,1.13f,0);
    face(11.15f,13.19f,low,mid,0);
    course(-14.35f,11.15f,mid-.29f,.29f,-.23f,1.38f);
    course(axis-4.72f,axis+4.72f,mid-.41f,.47f,1.09f,2.03f,chalk);
    for (float dx:{-4.38f,0.f,4.38f})
        place(kit.bracket,axis+dx,mid-1.12f,1.108f,{.29f,.74f,.89f});
    for (float s:{-1.f,1.f}) {
        float x=axis+s*2.13f;
        face(x-2.13f,x-1.45f,mid,high,1.38f);
        face(x+1.45f,x+2.13f,mid,high,1.38f);
        archLight(x,2.9f,mid,high,2.32f,1.38f,2.05f,ink);
        course(x-1.45f,x+1.45f,mid,.54f,-.67f,1.44f,chalk);
        trim.course(x-1.45f,x+1.45f,mid+1.06f,.245f,1.22f,1.445f,chalk);
        place(kit.rail,x,mid+.53f,1.322f,{2.9f,.54f,1});
    }
    course(axis-4.26f,axis+4.26f,high-.28f,.28f,-1.39f,1.63f);

    // The deep vertical slit above the paired arches separates two narrow
    // projecting faces. Their hoods continue across the attic terrace.
    for (float s:{-1.f,1.f}) {
        float x=axis+s*6.33f, l=s<0?-10.68f:axis+4.26f, r=s<0?axis-4.26f:7.48f;
        Field upper{*this,l,.42f,9,10};
        upper.slot(x,2.77f);
        upper.gap(r);
        side(l,mid,cap,0,.42f);
        side(r,mid,cap,.42f,0);
    }
    face(-14.35f,-10.68f,mid,cap,0);
    face(7.48f,9,mid,cap,0);
    Field cleft{*this,axis-4.26f,-.88f,10,9};
    cleft.slot(axis+.46f,4.14f,Kind::Gallery);
    cleft.gap(axis+4.26f);
    side(axis-4.26f,high,cap,0,-.88f);
    side(axis+4.26f,high,cap,-.88f,0);
    side(axis-4.26f,mid,high,.42f,1.38f);
    side(axis+4.26f,mid,high,1.38f,.42f);
    course(axis-4.26f,axis+4.26f,cap-.4f,.4f,-3.56f,-.62f);
}

// Q_7995 and Q_8019. The broad opening on the left has a very small
// square vent on its outer side and a narrow vertical light on the other.
template<class Segment>
void Wall<Segment>::end() const {
    const float cap=level(19);
    for (float s:{-1.f,1.f}) {
        float x=s*16.22f, l=s<0?-half:13.74f, r=s<0?-13.74f:half;
        Field wing{*this,l,0,0,18};
        wing.slot(x,2.07f);
        wing.gap(r);
        face(l,x-1.445f,level(18),cap,0);
        face(x+1.445f,r,level(18),cap,0);
        face(x-1.445f,x+1.445f,level(18),level(18)+.776f,0);
        archLight(x,2.89f,level(18)+.776f,cap,2.323f,0,.604f,marine);
        float a=s<0?-13.74f:3.61f,b=s<0?-3.61f:13.74f;
        Field gallery{*this,a,.49f,0,19};
        if (s<0) gallery.slot(-12.14f,.808f,Kind::Vent);
        gallery.slot(s*7.35f,5.83f,Kind::Gallery);
        if (s>0) gallery.slot(12.14f,.808f,Kind::Vent);
        gallery.gap(b);
        side(a,level(0),cap,s<0?0:-.607f,.49f);
        side(b,level(0),cap,.49f,s<0?-.607f:0);
        course(a,b,level(7)-.268f,.268f,.29f,.783f);
        course(a,b,cap-.371f,.371f,-1.61f,.907f);
        Wall trim(kit,kit.trim,edge,half*2);
        trim.side(a,level(7)-.268f,level(7),s<0?.28f:.49f,.783f);
        trim.side(b,level(7)-.268f,level(7),.783f,s<0?.49f:.28f);
        trim.side(a,cap-.371f,cap,s<0?.436f:-.19f,.907f);
        trim.side(b,cap-.371f,cap,.907f,s<0?-.19f:.436f);
        trim.course(x-1.41f,x+1.41f,level(7)-.73f,.133f,-.07f,.145f,shell);
    }
    Field spine{*this,-3.61f,-.607f,4,15};
    spine.slot(-2.675f,.856f);
    spine.slot(0,2.14f);
    spine.slot(2.675f,.856f);
    spine.gap(3.61f);
    Field porch{*this,-3.61f,.156f,0,4};
    porch.slot(0,4.32f,Kind::Gallery,true);
    porch.gap(3.61f);
    course(-3.61f,3.61f,level(4)-.32f,.32f,-.75f,.419f);
    course(-3.61f,3.61f,cap-.37f,.37f,-1.63f,-.19f);
}

// The shoulder and the thinner string turn at the intersection of the
// offsets, not at a square cut through the skew survey corner.
template<class Segment>
void Wall<Segment>::turn(bool slip,Vec3 footCorner) const {
    float x=slip?half:-half;
    Vec3 root=at(x,0,0), v=footCorner-root;
    auto strip=[&](float l,float r,float y,float h,float z) {
        course(l,r,y-h,h,-.18f,z);
        Vec3 a=at(x,0,z),b=root+v*(z/dot(edge.out,v));
        if (!slip) std::swap(a,b);
        g.quad(a+up*(y-h),b+up*(y-h),b+up*y,a+up*y,shell,Stone);
        g.tri(root+up*y,a+up*y,b+up*y,shell,Stone);
        g.tri(root+up*(y-h),b+up*(y-h),a+up*(y-h),clay,Stone);
    };
    strip(slip?11.15f:-half,slip?half:-13.74f,level(7),.268f,.28f);
    strip(slip?7.48f:-half,slip?half:-13.74f,level(19),.371f,.436f);
    if (slip) {
        course(-half,-14.35f,level(7)-.268f,.268f,-.18f,.28f);
        course(-half,-10.68f,level(19)-.371f,.371f,-.18f,.436f);
    } else {
        course(13.74f,half,level(7)-.268f,.268f,-.18f,.28f);
        course(13.74f,half,level(19)-.371f,.371f,-.18f,.436f);
    }
}

// The overflight is separate from the twin hipped crest on the water side.
// Keep the common loft datum. Both sides of the corner share one terrace.
template<class Segment>
void Wall<Segment>::loft(bool slip,Vec3 footCorner,const Segment& cap) const {
    const float y=level(19), top=level(21), roof=top-.97f;
    Wall trim(kit,kit.trim,edge,half*2);
    Vec3 root=at(slip?half:-half,0,0);
    auto corner=[&](float z){return root+(footCorner-root)*(z/dot(footCorner-root,edge.out));};
    float l=dot(cap.a-at(0,0,0),edge.along)/scale, r=l+cap.length/scale;
    face(l+1.72f,r-1.72f,y,top,-3.02f,shadow);
    auto salon=[&](float a,float b,int count,float z,float lid) {
        float pitch=(b-a)/count;
        float w=std::min(3.01f,pitch*.61f);
        float sill=y+1.13f;
        face(a,b,y,sill,z);
        for (int j=0;j<count;++j) {
            float x=a+(j+.5f)*pitch;
            face(x-pitch*.5f,x-w*.5f,sill,lid,z);
            face(x+w*.5f,x+pitch*.5f,sill,lid,z);
            bool square=!slip && count==2 && ((a==l && j==1) || (b==r && j==0));
            if (square) {
                float head=lid-1.39f;
                face(x-w*.5f,x+w*.5f,head,lid,z);
                face(x-w*.5f,x+w*.5f,sill,head,z-1.24f,marine,Glass);
                trim.side(x-w*.5f,sill,head,z,z-1.24f,shadow);
                trim.side(x+w*.5f,sill,head,z-1.24f,z);
                kit.trim.quad(at(x-w*.5f,head,z-1.24f),at(x+w*.5f,head,z-1.24f),
                              at(x+w*.5f,head,z),at(x-w*.5f,head,z),shadow,Stone);
            } else archLight(x,w,sill,lid,2.21f,z,1.24f,j%2?ink:marine);
            trim.face(x-.056f,x+.056f,sill,lid-.7f,z-1.158f,bronze,Metal);
            trim.face(x-w*.5f,x+w*.5f,lid-2.28f,lid-2.17f,z-1.153f,bronze,Metal);
            for (float s:{-1.f,1.f})
                place(kit.bracket,x+s*(w*.5f+.31f),lid-1.73f,z-.043f,{.29f,1.52f,1.64f});
        }
        if (lid<top) face(a,b,lid,top,-1.44f);
    };
    // Each joint shares two vertices with the other elevation on both
    // edges of the soffit. Neither elevation caps the diagonal.
    auto shade=[&](float a,float b,float lid,float nose,bool turns=false) {
        auto slab=[&](Geo& geo,float bottom,float h,float back,float z,Color c) {
            auto left=[&](float d){return (turns && !slip?corner(d):at(a,0,d))+up*bottom;};
            auto right=[&](float d){return (turns && slip?corner(d):at(b,0,d))+up*bottom;};
            Vec3 u=up*h, f=left(z), q=right(z), s=right(back), t=left(back);
            geo.quad(f,q,q+u,f+u,c,Stone);
            geo.quad(f+u,q+u,s+u,t+u,c,Stone);
            geo.quad(t,s,q,f,c*.77f,Stone);
            if (!turns || slip) geo.quad(t,f,f+u,t+u,chalk,Stone);
            if (!turns || !slip) geo.quad(q,s,s+u,q+u,chalk,Stone);
        };
        slab(g,lid-.44f,.44f,-2.86f,nose,milk);
        slab(kit.trim,lid-.53f,.09f,-1.67f,nose-.18f,shell);
    };

    if (slip) {
        salon(l,-11.27f,3,-1.44f,roof);
        salon(8.07f,r,4,-1.44f,roof);
        shade(l-.67f,-10.61f,roof,1.53f);
        shade(7.41f,half,roof,1.53f,true);
        face(-4.42f,1.22f,y,top,-1.44f,clay);
        // Each raised hood shades a tall window above a curved projecting
        // sill. The gap between them reads against the sky from the slip.
        for (float x:{-7.845f,4.645f}) {
            float a=x-3.425f,b=x+3.425f,h=top+1.04f;
            salon(a,b,1,-.21f,h);
            side(a,y,h,-1.44f,-.21f);
            side(b,y,h,-.21f,-1.44f);
            shade(a-.4f,b+.4f,h,1.989f);
            for (int j=0;j<8;++j) {
                auto pt=[&](int i,float lift,float radius) {
                    float theta=(i-4)*geo_detail::kPi/8;
                    return at(x+radius*std::sin(theta),y+lift,-.2f+.516f*radius*std::cos(theta));
                };
                Vec3 a0=pt(j,.28f,2.45f),b0=pt(j+1,.28f,2.45f);
                g.quad(a0,b0,pt(j+1,1.09f,2.45f),pt(j,1.09f,2.45f),chalk,Stone);
                kit.trim.tri(at(x,y+.28f,-.2f),b0,a0,clay,Stone);
                kit.trim.tri(at(x,y+1.09f,-.2f),pt(j,1.09f,2.45f),pt(j+1,1.09f,2.45f),milk,Stone);
                kit.trim.quad(pt(j,.59f,2.49f),pt(j+1,.59f,2.49f),
                              pt(j+1,.77f,2.49f),pt(j,.77f,2.49f),rose,Stone);
            }
        }
    } else {
        salon(l,-5.22f,2,-1.44f,roof);
        salon(-5.22f,5.22f,2,-.58f,top);
        salon(5.22f,r,2,-1.44f,roof);
        side(-5.22f,y,top,-1.44f,-.58f);
        side(5.22f,y,top,-.58f,-1.44f);
        shade(-half,-5.04f,roof,1.53f,true);
        shade(5.04f,r+.67f,roof,1.53f);
        shade(-5.69f,5.69f,top,1.918f);

        place(kit.drum,-7.23f,0,-.64f,{1/scale,1,1});
    }
}

// Raised stone numeral. Its bowl and curved descending stroke have a
// separate face and returns, so the daylight can catch the lower edge.
template<class Segment>
void Wall<Segment>::number(float x,float y) const {
    auto join=[&](Vec3 a,Vec3 b,Vec3 c,Vec3 d) {
        Vec3 back=edge.out*.187f;
        g.quad(a,b,c,d,milk,Stone);
        g.quad(a,a-back,b-back,b,shell,Stone);
        g.quad(c,c-back,d-back,d,shell,Stone);
    };
    auto rim=[&](int j,float r) {
        float a=j*geo_detail::kPi/7;
        return at(x+r*std::cos(a),y+1.126f*r*std::sin(a),-.06f);
    };
    for (int i=0;i<14;++i) join(rim(i,.498f),rim(i+1,.498f),rim(i+1,.341f),rim(i,.341f));
    constexpr GeoPt stroke[]{{.417f,0},{.43f,-.38f},{.38f,-.727f},{.245f,-.974f},
                             {.055f,-1.151f},{-.205f,-1.256f},{-.397f,-1.285f}};
    for (int j=1;j<=6;++j) {
        auto p=[&](int i,float s) {
            float a=geo_detail::kPi*i/12;
            return at(x+stroke[i].x+s*.079f*std::cos(a),y+stroke[i].y-s*.079f*std::sin(a),-.054f);
        };
        join(p(j,1),p(j-1,1),p(j-1,-1),p(j,-1));
    }
}

// Q_8016 and Q_8027 show a balcony and two screens looking obliquely
// down the slip just right of the numeral. The stair is a separate bay.
template<class Segment>
void Wall<Segment>::podiumTurn(float x,float belt,float sill) const {
    constexpr float end=20.72f, step=24.89f;
    Segment edgeBay(at(x,0,-.226f),at(end,0,-2.62f));
    Wall bay(kit,g,edgeBay,4), detail(kit,kit.trim,edgeBay,4);
    float top=level(0);
    bay.face(-2,-1.42f,-.25f,top,0);
    bay.face(1.42f,2,-.25f,top,0);
    bay.face(-1.42f,1.42f,-.25f,sill,-.51f,clay);
    bay.face(-1.42f,1.42f,sill,top,-1.46f,deep,Glass);
    detail.side(-1.42f,-.25f,top,0,-1.46f,shadow);
    detail.side(1.42f,-.25f,top,-1.46f,0);
    detail.vent(0,3.02f,2.84f,2.83f,-.09f);
    for (int i=0;i<2;++i) detail.vent(0,belt+.21f+2.63f*i,2.84f,2.63f,-.09f);
    detail.course(-2,2,belt-.19f,.28f,-.61f,.127f,clay);
    detail.course(-2,2,sill-.54f,.54f,-1.51f,.14f,shell);
    detail.course(-1.42f,1.42f,sill+.65f,.13f,-.29f,.042f,chalk);
    detail.course(-2,2,top-.24f,.24f,-1.51f,.147f,shell);
    detail.place(kit.rail,0,sill,-.189f,{2.84f,.67f,1});
    face(end,step,-.25f,top,-2.62f);
    side(step,-.25f,top,-2.62f,0);
    Wall trim(kit,kit.trim,edge,half*2);
    trim.vent(22.44f,belt+.34f,2.43f,2.58f,-2.23f);
    trim.course(end,step,6.08f,.23f,-2.71f,-2.21f);
    face(step,half,-.25f,top,0);
}

template<class Segment>
void Wall<Segment>::podium(bool slip) const {
    const float top=level(0);
    float left=slip?-20.7f:-18.01f,right=slip?17.5f:18.01f;
    // The ground plane stops at the site boundary, including the reveals.
    face(-half,left,-.25f,top,0);
    if (!slip) face(right,half,-.25f,top,0);
    side(left,-.25f,top,0,-2.52f);
    side(right,-.25f,top,-2.52f,slip?-.226f:0);
    face(left,right,-.25f,slip?2.92f:3.35f,-2.52f,slip?deep:clay);
    face(left,right,slip?2.92f:3.35f,top,-2.52f,clay);
    g.quad(at(left,0,0),at(right,0,0),at(right,0,-2.52f),at(left,0,-2.52f),shell,Stone);
    course(left,right,top-.241f,.233f,-2.64f,-.059f,shell);
    Wall trim(kit,kit.trim,edge,half*2);
    const float belt=8.27f, sill=top-3.12f;
    if (slip) {
        // Garage mouths with screened spandrels. One tall, arched grille
        // sits below the 9, between solid, flush returns.
        constexpr float limits[]{-20.7f,-13.28f,-5.94f,1.38f,8.7f,17.5f};
        for (int j=0;j<5;++j) {
            float a=limits[j], b=limits[j+1],x=(a+b)*.5f,w=b-a-1.04f;
            float y=2.92f,z=-.456f;
            face(a,a+.52f,-.25f,belt,z);
            face(b-.52f,b,-.25f,belt,z);
            trim.side(a+.52f,-.25f,belt,z,-2.52f,shadow);
            trim.side(b-.52f,-.25f,belt,-2.52f,z,shadow);
            kit.trim.quad(at(a+.52f,y,-2.52f),at(b-.52f,y,-2.52f),at(b-.52f,y,z),at(a+.52f,y,z),shadow,Stone);
            float end=j==4?belt:5.98f;
            for (float s:{-1.f,1.f}) trim.vent(x+s*w*.25f,y,w*.5f,end-y,-.614f);
            if (j==4) opening(x,w,belt,belt-y,-.293f,.321f);
            else trim.face(a+.52f,b-.52f,end,belt,z);
        }
        course(left,right,belt-.19f,.28f,-1.14f,-.088f,clay);
        const float step=(right-left)/8;
        float start=left;
        for (int j=0;j<8;++j) {
            float x=left+(j+.5f)*step,w=3.17f;
            face(start,x-w*.5f,belt,top,-.226f);
            start=x+w*.5f;
            if (j>=2 && j<=4) {
                for (int k=0;k<2;++k) trim.vent(x,belt+.158f+k*2.57f,w,2.57f,-.316f);
                face(x-w*.5f,x+w*.5f,belt+5.298f,sill,-.226f);
            } else {
                face(x-w*.5f,x+w*.5f,belt,sill,-.226f);
                trim.face(x-w*.5f,x+w*.5f,belt+.31f,11.04f,-.197f,clay);
                if (j==7) trim.number(x,12.84f);
            }
            archLight(x,w,sill,top,2.39f,-.226f,1.69f,deep);
            trim.course(x-w*.5f,x+w*.5f,sill-.56f,.565f,-.42f,-.115f,shell);
            trim.course(x-w*.5f,x+w*.5f,sill-.308f,.107f,-.156f,-.066f,chalk);
            place(kit.rail,x,sill,-.451f,{w,.643f,1});
            trim.course(x-w*.5f,x+w*.5f,sill+.61f,.131f,-.565f,-.363f,chalk);
        }
        face(start,right,belt,top,-.226f);
        podiumTurn(right,belt,sill);
    } else {
        // Mostly blind return. Two banks of vents and a small projecting
        // two-light stair pavilion visible between the palms in Q_8019.
        constexpr float tower=-13.36f;
        face(left,right,-.25f,top,-.9f,rose);
        for (int j=0;j<3;++j) {
            float x=-5.74f+8.84f*j;
            trim.face(x-4.41f,x+4.41f,-.25f,3.37f,-.42f,clay);
            for (int k=-1;k<=1;++k) {
                float u=x+k*2.504f;
                trim.vent(u,3.35f,2.46f,3.43f,-.439f);
                if (j || k!=-1) trim.vent(u,7.21f,2.21f,2.68f,-.439f);
                else trim.face(x-4.41f,u+1.27f,7.21f,9.89f,-.42f);
            }
            trim.course(x-4.41f,x+4.41f,6.76f,.45f,-.905f,-.345f);
            trim.face(x-4.41f,x+4.41f,9.89f,top,-.42f);
        }
        course(-7.03f,right,10.14f,.252f,-.933f,-.166f);
        // Shallow blind arch beside the stair. The solid back is visible
        // where the upper row of screened openings stops.
        constexpr float recess=-8.72f;
        trim.face(recess-.99f,recess+.99f,8.41f,12.52f,-.356f,clay);
        for (float s:{-1.f,1.f}) {
            float x=recess+s*.99f;
            trim.side(x,8.41f,11.02f,s<0?-.128f:-.356f,s<0?-.356f:-.128f,shell);
            trim.course(x-.2f,x+.2f,10.92f,.133f,-.46f,-.065f,chalk);
        }
        trim.place(Models<2>{kit.heads[0],kit.heads[1]},recess,11.02f,-.128f,{1.98f,1.5f,.228f});
        trim.course(recess-1.18f,recess+1.18f,12.46f,.165f,-.46f,-.103f,shell);
        float a=tower-3.04f,b=tower+3.04f,high=top+3.99f;
        face(a,b,-.25f,top-.38f,-.152f);
        for (float s:{-1.f,1.f}) {
            float x=tower+1.182f*s;
            face(x-.95f,x+.95f,top-.38f,top+.75f,-.152f);
            archLight(x,1.9f,top+.75f,high,1.64f,-.152f,1.35f,ink);
            side(tower+3.04f*s,-.25f,high,s<0?-2.76f:-.152f,s<0?-.152f:-2.76f);
        }
        face(a,tower-2.132f,top-.38f,high,-.152f);
        face(tower-.232f,tower+.232f,top-.38f,high,-.152f,shell);
        face(tower+2.132f,b,top-.38f,high,-.152f);
        course(a,b,belt,.216f,-.36f,-.061f);
        g.box(at(tower,high+.197f,-1.716f),{6.73f*scale,.398f,3.342f},chalk,Stone,edge.yaw);
    }
}

template<class Segment>
void Kit::build(Geo& g,const Segment& foot,const Segment& wall,const Segment& cap) const {
    bool slip=wall.out.z<0;
    Vec3 corner=foot.at(slip?foot.length:0);
    Wall(*this,g,foot,slip?57.f:42.f).podium(slip);
    Wall face(*this,g,wall,slip?52.f:37.5f);
    // Catch grazing views past a dropped reveal in the distant bands.
    face.face(-face.half+3.9f,face.half-3.9f,base,face.level(19),-3.74f,shadow);
    if (slip) face.avenue(); else face.end();
    face.turn(slip,corner);
    face.loft(slip,corner,cap);
}
} // namespace pearl::districts::nine
