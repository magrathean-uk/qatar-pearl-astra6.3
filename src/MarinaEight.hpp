#pragma once
// Private to Districts.cpp. The two elevations at the Gateway bend share
// the same deck, punched light, arch and pergola sections.
#include "MarinaTowers.hpp"

namespace pearl::districts::eight {

inline bool fits(const Way& w,const Ring& ring) {
    constexpr Vec3 plot[]{{-1036.77f,0,-267.91f},{-990.22f,0,-222.62f},
                          {-963.14f,0,-250.15f},{-1009.69f,0,-295.43f}};
    if (w.id!=548166244 || !w.closed || ring.size()!=4 || w.pts.size()!=4 ||
        w.get("pearl")!="building" || w.get("building")!="apartments" ||
        w.get("name")!="Porto Arabia Tower 8" || w.get("building:levels")!="25" ||
        buildingMinHeight(w)!=0 || buildingHeight(w)!=110) return false;
    // cleanRing standardises winding but allows any starting corner.
    auto start=std::find_if(ring.begin(),ring.end(),[&](Vec3 p){return length(p-plot[0])<.025f;});
    if (start==ring.end()) return false;
    for (int i=1;i<4;++i)
        if (!(length(ring[(start-ring.begin()+i)%4]-plot[i])<.025f)) return false;
    return true;
}

constexpr Color rose{.934f,.773f,.679f}, buff{.903f,.723f,.622f}, pale{.982f,.863f,.778f},
                white{.998f,.969f,.916f}, gold{.948f,.796f,.547f}, teal{.292f,.718f,.716f},
                recess{.375f,.296f,.252f}, timber{.252f,.164f,.134f};
constexpr float rear=-1.18f;
using Models=std::array<uint32_t,4>;
using Save=Models(*)(Scene&,std::array<Geo,4>);

// Stack three- and four-row modules to make seven, eight or nine floors.
// Local z=0 is the sliding glass, behind the front of the masonry.
struct Flats : Elevation {
    bool last;
    float pitch;
    Flats(int count,float step,Lod l,bool distant):Elevation(Bay::Porto,count,l),last(distant),pitch(step) {}

    void lights() {
        for (int i=0;i<rows;++i) {
            float y=i*pitch;
            auto c=marina::room(2,i,1).light;
            Color glass{c.x*.84f,c.y*1.14f,c.z*1.18f};
            marina::graded(*this,0,y+.87f,2,1.77f,.28f,glass,glass*.79f,.76f,Glass);
            if (!i) face(0,y,2,.87f,.72f,buff,Stone);
            face(0,y+2.64f,2,pitch-2.64f+(i+1<rows?.87f:0),.72f,buff,Stone);
            if (far) continue;
            g.quad({-1,y+2.64f,.28f},{1,y+2.64f,.28f},{1,y+2.64f,.72f},{-1,y+2.64f,.72f},
                   recess,Stone);
            g.quad({-1,y+.87f,.78f},{1,y+.87f,.78f},{1,y+.87f,.28f},{-1,y+.87f,.28f},
                   pale,Stone);
            face(0,y+.757f,2,.113f,.78f,pale,Stone);
        }
        if (!last) face(0,.87f,.104f,rows*pitch-2.04f,.349f,bronze,Metal);
    }

    void decks() {
        for (int i=0;i<rows;++i) {
            float y=i*pitch;
            int leaves=last?1:far?2:3;
            for (int j=0;j<leaves;++j) {
                auto room=marina::room(3,i,j);
                Color c=room.light*.72f;
                float w=4.f/leaves;
                marina::graded(*this,-2+(j+.5f)*w,y+.5f,w,pitch-.5f,0,c,c*.87f,.54f,Glass);
            }
            // Projecting edge, deeply shaded concrete soffit and separate
            // handrail. The fascia turns back on both exposed ends.
            face(0,y,4,.5f,2,white,Stone);
            face(0,y+.963f,4,.519f,1.97f,white,Stone);
            if (last) continue;
            auto first=g.mark().v;
            g.quad({-2,y-.14f,0},{2,y-.14f,0},{2,y,2},{-2,y,2},pale*.82f,Stone);
            g.m.v[first].c=g.m.v[first+1].c=recess;
            if (far) continue;
            g.quad({-2,y+.5f,2},{2,y+.5f,2},{2,y+.5f,0},{-2,y+.5f,0},white,Stone);
            face(0,y+.086f,4,.143f,2.044f,limestone,Stone);
            face(0,y+.36f,4,.202f,2.068f,white,Stone);
            face(0,y+.652f,4,.193f,1.979f,ivory,Stone);
            face(0,y+1.074f,4,.183f,1.995f,limestone,Stone);
            face(0,y+1.38f,4,.124f,2.027f,white,Stone);
            g.quad({-2,y+.963f,1.77f},{2,y+.963f,1.77f},{2,y+.963f,1.97f},
                   {-2,y+.963f,1.97f},limestone,Stone);
            for (float s:{-1.f,1.f}) {
                float x=s*2, a=s>0?2:0, b=2-a;
                g.quad({x,y,a},{x,y,b},{x,y+.5f,b},{x,y+.5f,a},pale,Stone);
                g.quad({x,y+.5f,a},{x,y+.5f,b},{x,y+1.482f,b},{x,y+1.482f,a},ivory,Stone);
            }
            // The raking view in Q_7986 shows regular ribs under the
            // white nosings. Carry them back into the shadow of the room.
            for (int k=1;k<8;++k) {
                float x=4*k/8.f-2;
                if (k%2==0) face(x,y+.5f,.102f,.49f,1.918f,ivory,Stone);
                g.quad({x-.047f,y-.236f,0},{x+.047f,y-.236f,0},
                       {x+.047f,y-.094f,1.934f},{x-.047f,y-.094f,1.934f},buff*.67f,Stone);
                if (near) for (float s:{-1.f,1.f}) {
                    float u=x+s*.047f;
                    Vec3 a{u,y-.236f,0},b{u,y-.14f,0},c{u,y,1.934f},d{u,y-.094f,1.934f};
                    if (s<0) g.quad(d,c,b,a,recess,Stone);
                    else g.quad(a,b,c,d,recess,Stone);
                }
            }
            if (near) face(0,y+2.55f,4,.091f,.066f,bronze,Metal);
        }
        if (!far) for (float s:{-1.f,1.f}) face(s*2/3,0,.093f,rows*pitch,.053f,bronze,Metal);
    }
};

// Arch in a one-metre opening. Scale the rise independently of the span.
// Carry the intrados right to the back, even in the cross-basin view.
inline Geo arch(int segments,bool lining=false) {
    Geo g;
    auto arc=Geo::archCurve(.5f,.69f,ArchShape::Round,segments);
    for (size_t j=1;j<arc.size();++j) {
        Vec3 a{arc[j-1].x,arc[j-1].y,1}, b{arc[j].x,arc[j].y,1};
        if (lining) {
            // Raised stone archivolt. This separate, shallow section
            // sits over the same curve as the structural arch below it.
            auto outside=[](Vec3 p){return Vec3{p.x*1.13f,p.y*1.105f,1};};
            g.quad(a,b,outside(b),outside(a),white,Stone);
            g.quad(a,a-Vec3{0,0,1},b-Vec3{0,0,1},b,buff,Stone);
            continue;
        }
        auto first=g.mark().v;
        g.quad(a,b,{b.x,1,1},{a.x,1,1},rose,Stone);
        g.m.v[first].c=g.m.v[first+1].c=pale;
        Vec3 d{0,0,1};
        g.quad(a,a-d,b-d,b,buff*.69f,Stone);
    }
    return g;
}

struct Kit {
    Scene& scene;
    Geo& trim;
    float base,pitch;
    Models balconies[2],windows[2];
    uint32_t head,fan,rim,smallRim,beam,block,jamb,ledge,screen,capitals;
    Kit(Scene& sc,Geo& detail,float y,float step,Save save):scene(sc),trim(detail),base(y),pitch(step) {
        for (int n:{3,4}) for (bool light:{false,true}) {
            auto make=[&](Lod level,bool distant=false) {
                Flats f(n,pitch,level,distant);
                if (light) f.lights(); else f.decks();
                return std::move(f.g);
            };
            (light?windows:balconies)[n-3]=save(sc,{make(Lod::Near),make(Lod::Middle),
                                                     make(Lod::Far),make(Lod::Far,true)});
        }
        head=arch(8).finish(sc);
        fan=arch(6).finish(sc);
        rim=arch(8,true).finish(sc);
        smallRim=arch(6,true).finish(sc);
        constexpr Color plain{1,1,1};
        Geo wood,stone;
        wood.box({},{1,1,1},plain,Wood);
        stone.box({},{1,1,1},plain,Stone);
        beam=wood.finish(sc);
        block=stone.finish(sc);
        // A full-height pier and a horizontal course both need only
        // three faces. Keep one indexed section of each for both walls.
        Geo post;
        post.quad({0,0,1},{1,0,1},{1,1,1},{0,1,1},plain,Stone);
        Geo sill=post;
        post.quad({0,0,0},{0,0,1},{0,1,1},{0,1,0},plain*.77f,Stone);
        post.quad({1,0,1},{1,0,0},{1,1,0},{1,1,1},plain*.77f,Stone);
        sill.quad({0,0,0},{1,0,0},{1,0,1},{0,0,1},plain*.68f,Stone);
        sill.quad({0,1,1},{1,1,1},{1,1,0},{0,1,0},plain,Stone);
        jamb=post.finish(sc);
        ledge=sill.finish(sc);
        Geo lattice;
        for (int i=0;i<17;++i) {
            float y=i/17.f;
            lattice.quad({-.5f,y,.034f},{.5f,y,.034f},{.5f,y+.033f,0},{-.5f,y+.033f,0},
                         pale,Stone);
        }
        for (int i=-4;i<=4;++i) {
            float x=i*.112f;
            lattice.quad({x-.016f,0,.045f},{x+.016f,0,.045f},{x+.016f,1,.045f},{x-.016f,1,.045f},
                         ivory,Stone);
        }
        screen=lattice.finish(sc);
        Geo caps;
        caps.box({0,base-2.13f,-.31f},{.59f,.296f,.472f},white);
        caps.box({0,7.76f,-.274f},{.56f,.32f,.39f},ivory);
        capitals=caps.finish(sc);
    }
    template<class Segment> void build(Geo& shell,const Segment& foot,const Segment& wall) const;
};

// x is measured from the middle of the selected wall, positive to the
// driver's right when square-on. Only the span is fitted to the two mitres.
template<class Segment>
struct Wall {
    const Kit& kit;
    Geo& g;
    const Segment& edge;
    float half,scale;
    Wall(const Kit& k,Geo& shell,const Segment& e,float width)
        :kit(k),g(shell),edge(e),half(width*.5f),scale(e.length/width) {}
    Vec3 at(float x,float y,float z) const {return edge.at(.5f*edge.length+x*scale,y,z);}
    float level(int row) const {return kit.base+row*kit.pitch;}

    void part(uint32_t mesh,float x,float y,float z,Vec3 size,Color c={1,1,1},float limit=16000) const {
        size.x*=scale;
        kit.scene.objects.push_back({mesh,at(x,y,z),edge.yaw,size,c,0,limit});
    }
    void stack(bool light,float x,float span,int row,int n,float back,float front) const {
        // Chunks of three and four share the same origins and view bands
        // as the other Marina stacks. A window reveal is 44 cm deep.
        constexpr float cuts[]{0,46,215,938,16000};
        for (int left=n;left>0;) {
            int count=left%3?4:3;
            auto& ids=(light?kit.windows:kit.balconies)[count-3];
            Vec3 size{scale*span/(light?2:4),1,light?1.f:(front-back)*.5f};
            Vec3 p=at(x,level(row),light?front-.72f:back);
            float t=.964f+.009f*((int(x+32)+row)%5);
            for (int i=0;i<4;++i)
                kit.scene.objects.push_back({ids[i],p,edge.yaw,size,{t,t,t},cuts[i],cuts[i+1]});
            left-=count;
            row+=count;
        }
    }
    void opening(float x,float w,float top,float h,float z,float back,Color c={1,1,1}) const {
        part(w>2.8f?kit.head:kit.fan,x,top-h,back,{w,h,z-back},c);
    }
    void face(float l,float r,float y,float top,float z,Color c,Material mat=Stone) const {
        g.quad(at(l,y,z),at(r,y,z),at(r,top,z),at(l,top,z),c,mat);
    }
    void pier(float l,float r,float y,float top,float z,Color c=rose,float back=rear) const {
        if (r-l>.001f) part(kit.jamb,l,y,back,{r-l,top-y,z-back},c);
    }
    void course(float l,float r,float y,float h,float z,Color c=white,float back=rear) const {
        part(kit.ledge,l,y,back,{r-l,h,z-back},c);
    }
    void box(float x,float y,float z,float w,float h,float d,Color c,Material mat=Stone) const {
        part(mat==Wood?kit.beam:kit.block,x,y,z,{w,h,d},c);
    }

    // Each register runs between two horizontal strings. The openings
    // consume the whole width between the adjacent full-height cheeks.
    struct Register {
        const Wall& wall;
        float cursor;
        int row,n;
        void gap(float x,float w,float z,Color c=rose) {
            wall.pier(cursor,x-w*.5f,wall.level(row),wall.level(row+n),z,c);
            cursor=x+w*.5f;
        }
        void deck(float x,float w,float jamb,float lip,float archHeight=0,float back=-.89f) {
            gap(x,w,jamb);
            wall.stack(false,x,w,row,n,back,lip);
            if (archHeight>0) wall.opening(x,w,wall.level(row+n),archHeight,jamb,back);
        }
        void light(float x,float w,float jamb,float face) {
            gap(x,w,jamb,pale);
            wall.stack(true,x,w,row,n,0,face);
        }
        void light(float x,float w,float jamb) {light(x,w,jamb,jamb-.22f);}
        void finish(float right,float z) {gap(right,0,z);}
    };

    void podium(bool avenue) const;
    void number() const;
    void shaft(bool avenue,Vec3 corner) const;
    void attic(bool avenue) const;
};

// The raised number on the wide pier beside the slip. Build both rims
// in the short-range trim batch, set into the parcel like the grilles.
template<class Segment>
void Wall<Segment>::number() const {
    auto loop=[&](float y,float radius,float front) {
        auto p=[&](int j,float r,float z) {
            float a=j*geo_detail::kPi/6;
            return at(half-1.085f+.88f*r*std::cos(a),y+r*std::sin(a),z);
        };
        for (int j=0;j<12;++j) {
            float inner=radius-.137f;
            Vec3 a=p(j,radius,front), b=p(j+1,radius,front);
            Vec3 c=p(j+1,inner,front), d=p(j,inner,front);
            g.quad(a,b,c,d,white,Stone);
            g.quad(a,p(j,radius,-.21f),p(j+1,radius,-.21f),b,buff,Stone);
            g.quad(c,p(j+1,inner,-.21f),p(j,inner,-.21f),d,buff,Stone);
        }
    };
    loop(kit.base-1.14f,.461f,-.058f);
    loop(kit.base-2.055f,.556f,-.044f);
}

// The slip side has a nearly blind centre under the projecting four arches.
// The triangular brackets, recessed panels and the short perforated screens
// read at the last two stops before the car passes the corner.
template<class Segment>
void Wall<Segment>::podium(bool avenue) const {
    const float top=kit.base, low=-.25f;
    Wall trim(kit,kit.trim,edge,half*2);
    float centre=avenue?10.91f:8.4f;
    auto blind=[&](float x,float w,float y,float h) {
        face(x-w*.5f,x+w*.5f,y,y+h,-.673f,rose*.68f);
        part(kit.screen,x,y,-.659f,{w,h,1},{1,1,1},683);
    };
    // Set the entire ground-level centre back from the parcel line.
    float z=avenue?-1.83f:-2.25f;
    face(-centre,centre,low,top,z,buff);
    for (float s:{-1.f,1.f}) {
        float x=s*centre, a=s>0?z:-.31f, b=s>0?-.31f:z;
        g.quad(at(x,low,a),at(x,low,b),at(x,top,b),at(x,top,a),buff*.82f,Stone);
    }
    g.quad(at(-centre,0,0),at(centre,0,0),at(centre,0,z),at(-centre,0,z),limestone,Stone);
    if (avenue) {
        for (int i=-2;i<=2;++i) {
            float x=3.56f*i;
            face(x-1.44f,x+1.44f,.25f,6.38f,z+.038f,rose);
            face(x-1.44f,x+1.44f,6.31f,6.39f,z+.063f,recess);
            face(x-1.44f,x+1.44f,.31f,2.58f,z+.06f,buff*.71f,Metal);
            for (int j=0;j<4;++j)
                trim.face(x-1.44f,x+1.44f,.56f+j*.5f,.65f+j*.5f,z+.119f,buff,Metal);
            Vec3 a=at(x-.33f,10.02f,z), b=at(x+.33f,10.02f,z);
            Vec3 c=at(x+.48f,13.66f,-.37f), d=at(x-.48f,13.66f,-.37f);
            g.quad(a,b,c,d,rose,Stone);
            g.tri(a,d,at(x-.48f,13.66f,z),buff,Stone);
            g.tri(b,at(x+.48f,13.66f,z),c,buff,Stone);
        }
        course(-centre,centre,13.63f,top-13.63f,-.24f,rose,z);
    } else {
        // A low portico under the paired blue lights on the return.
        for (int i=-1;i<=1;++i) {
            float x=5.4f*i;
            face(x-2.14f,x+2.14f,.06f,5.8f,z+.038f,recess,Glass);
            opening(x,4.28f,6.03f,2.61f,-.86f,z+.04f);
            pier(x-2.7f,x-2.14f,low,6.03f,-.86f,pale,z);
            pier(x+2.14f,x+2.7f,low,6.03f,-.86f,pale,z);
            for (float s:{-1.f,1.f})
                trim.face(x+s*.87f-.078f,x+s*.87f+.078f,.06f,4.64f,z+.129f,bronze,Metal);
        }
        course(-centre,centre,6.03f,.48f,-.061f,pale,z);
        for (int j=0;j<2;++j)
            g.quad(at(-centre+j*.66f,6.51f+j*.77f,-.061f-j*1.61f),
                   at(centre-j*.66f,6.51f+j*.77f,-.061f-j*1.61f),
                   at(centre-(j+1)*.66f,7.28f+j*.77f,-1.671f-j*1.61f),
                   at(-centre+(j+1)*.66f,7.28f+j*.77f,-1.671f-j*1.61f),umber,Tile);
        for (float s:{-1.f,1.f}) {
            float x=2.01f*s;
            pier(x-1.96f,x+1.96f,7.17f,top,-.58f,rose,z);
            for (int j=0;j<2;++j)
                face(x-1.47f,x+1.47f,8.03f+2.86f*j,9.78f+2.86f*j,-.55f,buff);
            face(x-1.47f,x+1.47f,13.56f,15.57f,-.51f,teal,Glass);
            face(x-.061f,x+.061f,13.56f,15.57f,-.46f,bronze,Metal);
            pier(x*3.07f-2.1f,x*3.07f+2.1f,7.17f,top,-.59f,pale,z);
        }
    }
    // Blind arcades. The heads are open to a dark recessed fanlight,
    // while the lower reveals terminate against stone ventilation grilles.
    int groups=avenue?1:3;
    for (float s:{-1.f,1.f}) {
        // Wrap the front to the surveyed vertex. A square return on the
        // *outer* edge would cross the other face of this slightly skew lot.
        bool corner=avenue?s>0:s<0;
        float endWidth=corner?2.11f:1.24f;
        float step=(half-centre-endWidth)/groups;
        bool numbered=corner && avenue;
        float xEnd=s*(half-(numbered?.08f:0)), xInside=s*(half-endWidth);
        float front=numbered?-.205f:0;
        face(std::min(xEnd,xInside),std::max(xEnd,xInside),low,top,front,rose);
        if (numbered) {
            g.quad(at(xEnd,low,front),at(half,low,0),at(half,top,0),at(xEnd,top,front),rose,Stone);
            trim.number();
        }
        float a=s<0?front:-.93f, b=s<0?-.93f:front;
        g.quad(at(xInside,low,a),at(xInside,low,b),at(xInside,top,b),at(xInside,top,a),buff,Stone);
        for (int j=0;j<groups;++j) {
            float x=s*(centre+(j+.5f)*step), l=x-step*.5f, r=x+step*.5f;
            face(l,r,low,top,-.87f,buff);
            course(l,r,low,7.86f,-.71f,rose,-.88f);
            blind(x,step-.98f,4.73f,2.04f);
            float bay=(step-1.16f)/3;
            for (int k=-1;k<=1;++k) {
                float ax=x+k*bay, w=bay-.34f;
                opening(ax,w,top-.23f,1.86f,-.265f,-.831f);
                face(ax-w*.5f,ax+w*.5f,top-2.09f,top-.48f,-.849f,recess,Glass);
                blind(ax,w,7.61f,top-9.7f);
            }
            for (int k=0;k<=3;++k) {
                float a=x+(k-1.5f)*bay;
                pier(k?a-.17f:l,k<3?a+.17f:r,7.56f,top-.23f,-.265f,pale,-.87f);
                if (k==1 || k==2) part(kit.capitals,a,0,0,{1,1,1},{1,1,1},683);
            }
            course(l,r,7.42f,.32f,-.25f,pale,-.87f);
        }
    }
    course(-half+.08f,half-.08f,top-.228f,.221f,-.05f,ivory,-2.49f);
}

template<class Segment>
void Wall<Segment>::shaft(bool avenue,Vec3 corner) const {
    const float y0=level(0),belt=level(4),middle=level(12),shoulder=level(19);
    face(-half,half,y0,shoulder,rear,marina::shadow);
    // The two shaft mitres meet inside the parcel. Wrap the corner post
    // and every projecting string to the same point on the bisector.
    // Butt joints at the shaft would leave a dark groove down the bend.
    float x0=avenue?half:-half;
    Vec3 root=at(x0,0,0), bisector=corner-root;
    auto wrap=[&](float low,float high,float nose,float depth,Color c) {
        Vec3 a=at(x0,0,nose), b=root+bisector*(depth/dot(bisector,edge.out));
        if (!avenue) std::swap(a,b);
        g.quad(a+up*low,b+up*low,b+up*high,a+up*high,c,Stone);
        g.tri(root+up*low,b+up*low,a+up*low,c*.72f,Stone);
        g.tri(root+up*high,a+up*high,b+up*high,c,Stone);
    };
    wrap(y0,belt-.47f,avenue?.95f:1.18f,1.23f,rose);
    wrap(belt-.47f,belt-.15f,1.95f,1.95f,pale);
    wrap(belt-.15f,belt+.01f,2.022f,2.022f,white);
    wrap(belt+.01f,middle-.67f,avenue?1.31f:1.36f,1.48f,rose);
    wrap(middle-.67f,middle-.513f,1.832f,1.832f,white);
    wrap(middle-.513f,middle+.02f,1.69f,1.69f,pale);
    wrap(middle+.02f,shoulder-.46f,1.49f,1.49f,rose);
    wrap(shoulder-.46f,shoulder-.175f,1.81f,1.81f,pale);
    wrap(shoulder-.175f,shoulder+.032f,1.96f,1.96f,white);
    Register low{*this,-half,0,4};
    if (avenue) {
        low.deck(-13.98f,4.89f,.95f,1.62f,1.36f);
        low.light(-10.35f,1.49f,1.94f);
        for (int j=0;j<4;++j) low.deck((j-1.5f)*4.42f,3.29f,1.94f,1.29f,2.22f);
        low.light(10.35f,1.49f,1.94f);
        low.deck(13.98f,4.89f,1.94f,1.62f,1.36f);
        low.finish(half,.95f);
        course(-11.54f,11.54f,y0,.39f,2.02f);
        course(-11.54f,11.54f,belt-.33f,.42f,2.039f);
    } else {
        low.deck(-24.9f,8.46f,1.18f,1.87f,1.53f);
        low.deck(-16.69f,6.06f,1.18f,1.69f,1.30f);
        for (int j=0;j<6;++j) {
            float x=(j-2.5f)*4.1f;
            if (j==2 || j==3) low.light(x,2.56f,1.39f);
            else low.deck(x,3.14f,1.39f,1.11f,1.67f);
        }
        low.deck(16.69f,6.06f,1.18f,1.69f,1.3f);
        low.deck(24.9f,8.46f,1.18f,1.87f,1.53f);
        low.finish(half,1.18f);
    }
    course(-half,half,belt-.47f,.48f,1.95f,pale);
    course(-half,half,belt-.15f,.153f,2.022f);

    // Open corner decks turn the bend on either side of a single tall
    // corner pier. Their noses pass in front of the inset square lights.
    Register mid{*this,-half,4,8};
    if (avenue) {
        mid.deck(-12.56f,7.73f,1.31f,1.997f);
        mid.light(-6.82f,1.52f,.81f);
        mid.deck(-2.07f,3.04f,1.74f,1.33f,2.13f);
        mid.deck(2.07f,3.04f,1.74f,1.33f,2.13f);
        mid.light(6.82f,1.52f,1.74f,.59f);
        mid.deck(12.56f,7.73f,.81f,1.997f);
        mid.finish(half,1.31f);
    } else {
        mid.deck(-24.73f,8.78f,1.36f,1.997f);
        mid.light(-18.61f,1.65f,1.21f);
        mid.light(-15.64f,1.65f,1.21f);
        for (int j=0;j<6;++j) {
            float x=(j-2.5f)*4.1f;
            if (j==2 || j==3) {
                // The middle two arches frame blue fanlights rather than
                // balconies. Stop the rectangular transoms one floor early.
                mid.gap(x,2.39f,1.68f);
                stack(true,x,2.39f,4,7,0,1.46f);
                float l=x-1.195f,r=x+1.195f;
                course(l,r,level(11),.77f,1.46f,buff,1.02f);
                face(l,r,level(11)+.77f,middle,1.02f,teal,Glass);
                face(x-.057f,x+.057f,level(11)+.77f,middle-.7f,1.11f,bronze,Metal);
                opening(x,2.39f,middle,2.26f,1.68f,1.02f);
            } else mid.deck(x,3.17f,1.68f,1.34f,2.28f);
        }
        for (float x:{14.37f,16.94f,19.51f}) mid.light(x,1.52f,1.29f);
        mid.deck(25.04f,8.12f,1.36f,1.997f);
        mid.finish(half,1.36f);
    }
    float spine=avenue?4.96f:12.9f;
    course(-spine,spine,middle-.41f,.5f,1.94f,pale);
    for (float s:{-1.f,1.f}) {
        float l=s<0?-half:half-10.08f;
        course(l,l+10.08f,middle-.63f,.65f,1.69f,pale);
        course(l,l+10.08f,middle-.67f,.157f,1.832f);
        float x=s*(half-.36f);
        pier(x-.135f,x+.135f,belt,middle,1.57f,pale,1.285f);
    }

    // Three openings at the head of each corner. The projecting middle
    // balcony has slimmer flanking arches. The right end of Q_7970
    // instead has wide undivided terraces below the three arch heads.
    Register upper{*this,-half,12,7};
    auto triple=[&](float x) {
        upper.deck(x-3.48f,1.38f,1.49f,1.11f,1.68f);
        upper.deck(x,4.02f,1.49f,1.973f,2.11f);
        upper.deck(x+3.48f,1.38f,1.49f,1.11f,1.68f);
    };
    triple(-half+4.95f);
    if (avenue) {
        upper.light(-6.52f,1.35f,1.02f);
        upper.finish(-4.73f,1.02f);
        upper.cursor=4.73f;
        upper.light(6.52f,1.35f,1.02f);
        triple(half-4.95f);
    } else {
        upper.light(-18.61f,1.65f,1.21f);
        upper.light(-15.64f,1.65f,1.21f);
        upper.finish(-12.04f,1.21f);
        upper.cursor=12.04f;
        for (float x:{14.37f,16.94f,19.51f}) upper.light(x,1.52f,1.29f);
        upper.deck(25.04f,8.12f,1.38f,1.937f);
        // On the right, three arch heads share one continuous terrace.
        for (int j=-1;j<=1;++j)
            opening(25.04f+j*8.12f/3,8.12f/3,shoulder,2.07f,1.38f,-.89f);
        for (float s:{-1.f,1.f}) {
            float l=s<0?-10.22f:4.73f;
            Register wing{*this,l,12,8};
            wing.deck(s*7.39f,3.48f,1.66f,1.32f,2.32f);
            wing.finish(l+5.49f,1.66f);
            course(l,l+5.49f,level(20)-.29f,.34f,1.828f);
            // Thin, deeply shaded slot between the projecting wing
            // and each field of square windows, visible in Q_7970.
            stack(true,s*11.13f,1.82f,12,7,0,-.48f);
            opening(s*11.13f,1.82f,shoulder-.16f,1.72f,1.21f,-.48f);
        }
    }
    upper.finish(half,1.49f);
    // Small blind scallops above the punched lights.
    if (!avenue) {
        for (float x:{-18.61f,-15.64f,14.37f,16.94f,19.51f}) {
            float z=x<0?.99f:1.07f;
            opening(x,x<0?1.65f:1.52f,shoulder-.17f,.965f,z+.217f,z);
        }
    }
    Register centre{*this,-4.73f,12,9};
    for (float s:{-1.f,1.f}) centre.deck(s*2.09f,3.09f,1.861f,1.58f);
    centre.finish(4.73f,1.861f);
    for (float s:{-1.f,1.f}) {
        float l=s<0?-half:avenue?4.73f:10.22f;
        float r=s>0?half:avenue?-4.73f:-10.22f;
        course(l,r,shoulder-.46f,.47f,1.81f,pale);
        course(l,r,shoulder-.175f,.207f,1.96f);
    }
}

// Tall paired lanterns over the central loggias. Lower square pavilions
// stand behind a walkable terrace, with narrow gaps between the sun beams.
// The quay lantern and the common roof slabs remain on their original sites.
template<class Segment>
void Wall<Segment>::attic(bool avenue) const {
    float terrace=level(19), attic=level(21);
    auto pavilion=[&](float x,float width,float bottom,float top,float z,int count,bool high) {
        // The pavilions meeting over point 0 are two faces of ONE room.
        // Terminate the jambs at the glazing and turn only its two blind
        // backs. Extending either jamb to the back cuts off the other light.
        bool corner=!high && (avenue?x>0:x<0);
        float l=x-.5f*width,r=x+.5f*width,back=z-(corner?10.25f:high?6.8f:5.48f);
        float sill=bottom+(high?3.97f:1.14f), headY=top-(high?3.58f:1.94f);
        float step=(width-1.26f)/count, w=step*(high?.731f:.72f);
        float glass=z-(high?1.86f:.89f);
        if (!corner || !avenue) {
            g.quad(at(r,bottom,back),at(l,bottom,back),at(l,top,back),at(r,top,back),buff,Stone);
            g.quad(at(r,bottom,z),at(r,bottom,back),at(r,top,back),at(r,top,z),rose,Stone);
            if (!corner)
                g.quad(at(l,bottom,back),at(l,bottom,z),at(l,top,z),at(l,top,back),rose,Stone);
        }
        course(l,r,headY,top-headY-.30f,z,rose,glass);
        if (!high) course(l,r,bottom,sill-bottom,z,pale,glass);
        float cursor=l, foot=high?bottom:sill;
        for (int j=0;j<count;++j) {
            float ax=x+step*(j-.5f*(count-1)),a=ax-.5f*w,b=ax+.5f*w;
            if (j) pier(cursor,a,foot,headY,z,rose,glass);
            else {
                face(l,a,foot,headY,z,rose);
                g.quad(at(a,foot,z),at(a,foot,glass),at(a,headY,glass),at(a,headY,z),buff,Stone);
            }
            cursor=b;
            float h=std::min(w*.87f,2.31f);
            if (high) {
                face(a,b,bottom,sill,glass,marina::shadow,Glass);
                course(a,b,bottom,.46f,z-.26f,white,glass);
                course(a,b,bottom+1.13f,.246f,z-.29f,white,z-.58f);
                course(a,b,sill-.46f,.46f,z-.13f,pale,glass);
            }
            opening(ax,w,headY,h,z,glass,{1,.951f,.835f});
            part(w>2.8f?kit.rim:kit.smallRim,ax,headY-h,z,{w,h,.115f},
                 high?white:gold,683);
            face(a,b,sill,headY,glass,avenue?marina::shadow:teal,Glass);
            face(ax-.057f,ax+.057f,sill,headY-h*.32f,glass+.074f,bronze,Metal);
            face(a,b,headY-h-.046f,headY-h+.046f,glass+.069f,bronze,Metal);
            // Thin stone lining runs up to the impost inside each surround.
            for (float side:{-1.f,1.f}) {
                float u=ax+side*(.5f*w+.077f);
                face(u-.077f,u+.077f,sill,headY-h,z+.054f,high?pale:gold);
            }
            course(a-.164f,b+.164f,headY,.18f,z+.151f,white,z-.23f);
        }
        face(cursor,r,foot,headY,z,rose);
        g.quad(at(cursor,foot,glass),at(cursor,foot,z),at(cursor,headY,z),at(cursor,headY,glass),buff,Stone);
        if (!corner || !avenue) {
            box(x,top-.42f,(z+back)*.5f,width+.193f,.28f,z-back+.23f,pale);
            box(x,top-.147f,(z+back)*.5f,width+.485f,.294f,z-back+.519f,white);
        }
    };
    pavilion(0,9.46f,attic,110,1.861f,2,true);

    for (float s:{-1.f,1.f}) {
        float inner=avenue?4.73f:10.22f;
        float l=s<0?-half:inner,r=s<0?-inner:half;
        float x=s*(half-6.24f);
        // The loft is set back behind the trellis. Each of the two floors
        // has its own glazing and transom, with a continuous shadow line.
        float a=s<0?-half+1.76f:4.73f,b=s<0?-4.73f:half-1.76f;
        int n=avenue?4:7;
        float step=(b-a)/n;
        for (int i=0;i<=n;++i) {
            float u=a+step*i;
            pier(i?u-step*.16f:a,i<n?u+step*.16f:b,terrace,attic,-1.65f,rose,-2.31f);
        }
        for (int row=0;row<2;++row) {
            float y=level(19+row);
            for (int i=0;i<n;++i) {
                float u=a+step*(i+.5f);
                face(u-step*.34f,u+step*.34f,y+.52f,y+3.09f,-2.29f,marina::shadow,Glass);
            }
            course(a,b,y,.52f,-1.39f,ivory,-2.35f);
            course(a,b,y+3.09f,kit.pitch-3.09f,-1.58f,rose,-2.35f);
        }
        course(a,b,attic-.37f,.37f,-1.13f,pale,-2.79f);
        pavilion(x,10.22f,attic,104.18f,-1.18f,avenue?4:2,false);
        // Step down again alongside the two highest bays.
        if (!avenue) {
            float u=s*11.27f;
            box(u,attic+1.38f,-5.22f,12.72f,2.76f,6.68f,rose);
            box(u,attic+2.87f,-5.21f,12.97f,.266f,6.99f,white);
        }
        auto pergola=[&](float left,float right,float y) {
            float span=right-left, mid=(left+right)*.5f;
            box(mid,y-.15f,.863f,span,.257f,.246f,timber,Wood);
            box(mid,y-.15f,-1.65f,span,.257f,.246f,timber,Wood);
            int beams=int(std::round(span/1.14f));
            for (int j=0;j<=beams;++j)
                part(kit.beam,left+span*j/beams,y+.103f,.021f,{.205f,.26f,3.86f},
                     timber,j%2 && j<beams?683:16000);
            for (float u:{left+.16f,right-.16f})
                box(u,y-.736f,.86f,.204f,1.054f,.204f,timber,Wood);
        };
        pergola(l+.35f,r-.35f,terrace+1.26f);
        if (!avenue) pergola(s*7.49f-2.31f,s*7.49f+2.31f,level(20)+1.26f);
    }
}

template<class Segment>
void Kit::build(Geo& shell,const Segment& foot,const Segment& wall) const {
    bool avenue=wall.out.z<0;
    Wall<Segment>(*this,shell,foot,avenue?38.f:64.f).podium(avenue);
    Wall<Segment> face(*this,shell,wall,avenue?34.f:60.f);
    face.shaft(avenue,foot.at(avenue?foot.length:0));
    face.attic(avenue);
}

} // namespace pearl::districts::eight
