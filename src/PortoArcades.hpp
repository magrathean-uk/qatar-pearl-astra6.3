#pragma once
// Private to Districts.cpp. The quay is the front (+z) of each bay.
// All reveals run back into the building. Distances below are in metres.
#include "DistrictsRoofs.hpp"
#include "Shopfronts.hpp"

namespace pearl::districts::portico {

constexpr int64_t first=155286891, second=1052359212, north=1054156847;
constexpr float deck=5.86f, bay=6.6f;
constexpr Color cream{.972f,.922f,.832f}, sand{.913f,.811f,.687f}, peach{.924f,.765f,.647f},
                pale{.993f,.974f,.922f}, shade{.347f,.289f,.247f}, tile{.628f,.504f,.433f},
                slate{.402f,.395f,.368f}, green{.162f,.243f,.226f};
enum class Part { Arch, Point, Store, Merchant, Pair, French, Loggia, Rotunda, Pavilion };

// A bay includes its own returns. Keep the aperture, recess and sill even
// in the basin view, where a shop is still 20-35 pixels across.
struct Panel : Elevation {
    Part part;
    bool distant;
    Panel(Part k,int n,Lod lod,bool last=false)
        :Elevation(Bay::Marina,n,lod),part(k),distant(last) {}

    // Outline of the masonry above a shop door or the last balcony.
    // The bottom edge is also the front lip of the intrados.
    void vault(float half,float spring,float rise,float high,float front,float back,ArchShape shape) {
        auto arc=Geo::archCurve(half,rise,shape,near?14:distant?4:far?6:8);
        auto point=[&](GeoPt p) {return Vec3{p.x,spring+p.y,front};};
        Vec3 d{0,0,back-front};
        for (size_t i=1;i<arc.size();++i) {
            Vec3 a=point(arc[i-1]), b=point(arc[i]);
            g.quad(a,b,{b.x,high,front},{a.x,high,front},ivory,Stone);
            g.quad(a,a+d,b+d,b,limestone*.69f,Stone);
            if (!far) {
                auto rim=[&](Vec3 p) {return Vec3{p.x*1.065f,spring+(p.y-spring)*1.10f,front+.06f};};
                Vec3 lip{0,0,.06f};
                g.quad(a+lip,b+lip,rim(b),rim(a),chalk,Stone);
                g.quad(a,b,b+lip,a+lip,limestone,Stone);
            }
        }
    }
    void jambs(float half,float bottom,float top,float z,float back,Color c) {
        for (float s:{-1.f,1.f}) {
            float x=s*half;
            face(s*(3.3f+half)*.5f,bottom,3.3f-half,top-bottom,z,c,Stone);
            Vec3 a{x,bottom,z}, b{x,bottom,back}, h=up*(top-bottom);
            if (s>0) std::swap(a,b);
            g.quad(a,b,b+h,a+h,c*.71f,Stone);
        }
    }
    void shop() {
        bool square=part==Part::Store;
        float half=square?2.79f:2.55f;
        constexpr float front=-.19f, rear=-1.64f;
        // A shaded, paved passage behind the colonnade. Its outer edge is
        // flush with the survey line, including at the change of bearing.
        if (!distant) {
            face(0,0,bay,deck,rear-.03f,shade,Stone);
            g.quad({-3.3f,.03f,0},{3.3f,.03f,0},{3.3f,.03f,rear},{-3.3f,.03f,rear},limestone,Stone);
        }
        jambs(half,0,deck,front,rear,ivory);
        if (square) {
            face(0,4.08f,2*half,deck-4.08f,front,ivory,Stone);
            g.quad({-half,4.08f,rear},{half,4.08f,rear},{half,4.08f,front},{-half,4.08f,front},shade,Stone);
        } else if (part==Part::Point) vault(half,2.03f,2.68f,deck,front,rear,ArchShape::Pointed);
        else vault(half,2.68f,2.03f,deck,front,rear,ArchShape::Round);
        if (distant) {
            face(0,0,bay,deck,rear,green,Glass);
            face(0,deck-.32f,bay,.96f,-.09f,ivory,Stone);
            return;
        }
        // An unbroken glazed transom is visible through the arch above
        // two separately fitted shop windows.
        for (float s:{-1.f,1.f}) {
            glass(s*1.36f,.14f,2.64f,2.88f,s<0?2:3,rear);
            face(s*1.36f,3.08f,2.64f,1.68f,rear,green,Glass);
        }
        face(0,.12f,.116f,4.59f,rear+.04f,iron,Metal);
        face(0,2.96f,5.43f,.14f,rear+.061f,bronze,Metal);
        if (!far) {
            for (float s:{-1.f,1.f}) {
                float x=s*(half+3.2f)*.5f;
                relief(x,.03f,3.4f-half,.36f,-.041f,limestone,Stone,front);
                relief(x,part==Part::Point?1.91f:2.56f,3.4f-half,.21f,-.055f,chalk,Stone,front);
                face(s*1.36f,.14f,.084f,3.96f,rear+.025f,iron,Metal);
                if (near) {
                    g.box({s*.17f,1.06f,rear+.052f},{.039f,.57f,.105f},bronze,Metal);
                    for (int j=1;j<6;++j)
                        face(s*(half+3.3f)*.5f,.35f+j*.36f,3.29f-half,.021f,front+.015f,limestone*.72f,Stone);
                }
            }
        }
        // Coping and short piers above the continuous parapet.
        g.box({0,deck+.25f,-.32f},{bay,.54f,.32f},ivory,Stone);
        if (far) {
            face(0,deck-.34f,bay,.32f,-.028f,chalk,Stone);
            face(-3.06f,deck-.09f,.48f,.92f,-.03f,ivory,Stone);
            face(0,deck+.51f,bay,.13f,-.11f,chalk,Stone);
            return;
        }
        g.box({0,deck-.18f,-.29f},{bay,.32f,.56f},chalk,Stone);
        g.box({-3.06f,deck+.37f,-.29f},{.48f,.94f,.52f},ivory,Stone);
        g.box({0,deck+.58f,-.32f},{bay,.13f,.42f},chalk,Stone);
        g.cone({-3.06f,deck+.83f,-.29f},{-3.06f,deck+1.19f,-.29f},
               .261f,.074f,limestone,Stone,6);
    }

    // The Merchants cases bolt to the bronze transom at the usual Lobby
    // datum. The projecting high cornice here is shallower than a street bay.
    void merchant() {
        for (float x:{-1.65f,1.65f}) storefront(x,2.822f,x<0?2:3,3.38f);
        relief(0,3.62f,bay,.78f,.23f,ivory,Stone);
        relief(0,4.17f,bay,.17f,.299f,chalk,Stone);
        if (far) face(0,2.67f,bay,.12f,.13f,bronze,Metal);
    }

    // Recessed paired lights or tall French doors in the lower wings.
    void lights() {
        bool tall=part==Part::French;
        int count=tall?1:2;
        float w=tall?4.37f:2.16f, step=bay/count, h=rows*floorPitch;
        float sill=tall?.28f:.59f, head=tall?h-.69f:2.59f;
        for (int j=0;j<count;++j) {
            float x=(j-.5f*(count-1))*step;
            for (float s:{-1.f,1.f}) {
                float edge=x+s*w*.5f;
                face(x+s*(w+step)*.25f,0,(step-w)*.5f,h,0,ivory);
                if (distant) continue;
                Vec3 a{edge,0,0},b{edge,0,-.32f};
                if (s>0) std::swap(a,b);
                g.quad(a,b,b+up*h,a+up*h,limestone*.75f,Stone);
            }
            face(x,0,w,sill,0,ivory);
            if (distant) face(x,0,w,h,-.315f,pane,Glass);
            for (int i=0;i<(tall?1:rows);++i) {
                float y=i*floorPitch, bottom=y+sill, top=y+head;
                face(x,top,w,(tall || i+1==rows?h:((i+1)*floorPitch+sill))-top,0,ivory);
                if (distant) continue;
                glass(x,bottom-.03f,w,top-bottom+.06f,(i+j)%2,-.315f);
                face(x,bottom,tall?.152f:.096f,top-bottom,-.26f,iron,Metal);
                if (tall) {
                    // Low wings in v01-1956 have a transom, a narrow Juliet
                    // rail and a small projecting head over the tall lights.
                    relief(x,top-.03f,w+.87f,.234f,.164f,chalk,Stone,-.02f);
                    relief(x,bottom+(top-bottom)*.64f,w,.188f,-.125f,limestone,Stone,-.32f);
                    relief(x,bottom+.91f,w+.13f,.117f,.105f,bronze,Metal);
                    for (float s:{-1.f,1.f})
                        face(x+s*w*.26f,bottom,.081f,top-bottom,-.264f,bronze,Metal);
                    if (!far) for (int k=-5;k<=5;++k)
                        face(x+k*.39f,bottom,.052f,.94f,.067f,iron,Metal);
                } else if (!far) face(x,bottom+1.28f,w,.098f,-.25f,bronze,Metal);
                g.quad({x-w*.5f,bottom,0},{x+w*.5f,bottom,0},
                       {x+w*.5f,bottom,-.32f},{x-w*.5f,bottom,-.32f},limestone,Stone);
                g.quad({x-w*.5f,top,-.32f},{x+w*.5f,top,-.32f},
                       {x+w*.5f,top,0},{x-w*.5f,top,0},limestone*.72f,Stone);
                if (!far) {
                    relief(x,bottom-.117f,w+.29f,.137f,.119f,chalk,Stone,-.024f);
                    relief(x,top-.023f,w+.23f,.119f,.082f,ivory,Stone,-.32f);
                    if (near) for (float s:{-1.f,1.f})
                        face(x+s*(w*.5f-.045f),bottom,.09f,top-bottom,-.24f,bronze,Metal);
                }
            }
        }
    }

    void balconies() {
        constexpr float half=2.65f, back=-1.38f;
        float h=rows*floorPitch;
        jambs(half,0,h,0,back,ivory);
        vault(half,h-1.45f,1.01f,h,0,back,ArchShape::Segmental);
        if (distant) face(0,0,2*half,h,back,pane,Glass);
        for (int i=0;i<rows;++i) {
            float y=i*floorPitch;
            if (distant) {
                face(0,y,2*half,.31f,.16f,ivory,Stone);
                face(0,y+.76f,2*half,.16f,-.117f,chalk,Stone);
                continue;
            }
            glass(0,y,2*half,floorPitch,i%3==0?0:-1,back);
            for (float s:{-1.f,1.f}) face(s*.91f,y,.115f,floorPitch,back+.07f,bronze,Metal);
            g.box({0,y+.13f,-.62f},{5.38f,.26f,1.57f},ivory,Stone);
            face(0,y+.26f,5.31f,.51f,-.16f,green,Glass);
            face(0,y+.76f,5.35f,.156f,-.117f,chalk,Stone);
            if (!far) {
                g.box({0,y+.945f,-.115f},{5.42f,.066f,.093f},iron,Metal);
                for (int k=1;k<10;++k)
                    face((k-5)*.53f,y+.25f,.058f,.70f,-.088f,iron,Metal);
            }
        }
    }

    // The dome at the end of the terrace has a glazed, faceted drum.
    // The neighbouring square lookout is open to the sky through all sides.
    void turret(bool dome) {
        int sides=dome?10:4;
        float radius=dome?4.02f:3.12f, half=radius*std::tan(pi/sides);
        float spring=dome?10.24f:9.7f;
        for (int j=0;j<sides;++j) {
            auto start=g.mark();
            face(0,0,2*half,5.96f,0,cream,Stone);
            int lights=dome?1:2;
            for (int k=0;k<lights;++k) {
                float x=(k-.5f*(lights-1))*2*half/lights,w=1.41f*half/lights;
                face(x,.56f,w,4.91f,.06f,green,Glass);
                face(x,2.65f,w,.246f,.115f,ivory,Stone);
                if (!far) face(x,.56f,.081f,4.91f,.081f,bronze,Metal);
            }
            if (dome) face(0,5.86f,2*half,spring-5.86f,-.017f,green,Glass);
            // The square belvedere needs both faces of each arch even on
            // the horizon. The glazed drum only exposes the outer reveal.
            if (dome && distant) {
                float aperture=half*.71f;
                for (float s:{-1.f,1.f})
                    face(s*(half+aperture)*.5f,5.86f,half-aperture,spring-5.86f,.37f,ivory,Stone);
                vault(aperture,8.04f,1,spring,.37f,0,ArchShape::Round);
            } else g.archway({0,5.86f,.19f},2*half,spring-5.86f,half*(dome?1.42f:1.22f),
                             dome?2.18f:1.43f,.39f,ivory,Stone,0,ArchShape::Round,far?6:10,dome?1.f:1.46f);
            for (float y:{.06f,5.68f,spring-.31f}) {
                if (distant) face(0,y,2*half+.18f,.34f,.476f,chalk,Stone);
                else g.box({0,y+.17f,.186f},{2*half+.18f,.34f,.58f},chalk,Stone);
            }
            g.transform(start,-forward(2*pi*j/sides)*radius,2*pi*j/sides);
        }
        if (dome) {
            g.tube(up*(spring-.13f),up*(spring+.16f),4.64f,chalk,Stone,20);
            g.dome(up*(spring+.16f),{4.27f,2.99f,4.27f},cream,Stone,distant?12:far?20:30,distant?3:far?5:8);
            if (!far) for (int j=0;j<sides;++j) {
                auto p=[&](float t) {return right(2*pi*j/sides)*(4.29f*std::cos(t))
                    +up*(spring+.16f+3.f*std::sin(t));};
                for (int k=0;k<8;++k)
                    g.beam(p(k*pi/16),p((k+1)*pi/16),.089f,.092f,limestone,Stone);
            }
        } else {
            g.box({0,5.87f,0},{6.28f,.18f,6.28f},limestone,Stone);
            g.box({0,spring,0},{7.37f,.34f,7.37f},ivory,Stone);
            hip(g,rectangle(3.94f,3.94f),spring+.17f,1.94f,slate);
        }
    }
    Geo build() {
        switch (part) {
            case Part::Arch: case Part::Point: case Part::Store: shop(); break;
            case Part::Merchant: merchant(); break;
            case Part::Loggia: balconies(); break;
            case Part::Pair: case Part::French: lights(); break;
            case Part::Rotunda: case Part::Pavilion: turret(part==Part::Rotunda); break;
        }
        return std::move(g);
    }
};

// Dimensioned along the chord of the quay, from left to right in the film.
// The shopfront follows every map vertex. Above it the houses step in and
// out separately, with a second row facing the service street.
template<class Edge,class Library,class Site>
bool build(Library& lib,const Site& s,const Ring& ring) {
    if (s.id!=first && s.id!=second && s.id!=north) return false;
    const bool bend=s.id==north;
    if (s.base!=0 || s.top!=(bend?10:24) || ring.size()!=(s.id==first?4u:6u)) return false;
    size_t start=bend?1:2, end=bend?3:ring.size()-1;
    Edge quay(ring[start],ring[end]);
    // These designs only fit the supplied outlines. Leave changed surveys
    // to the generic district fitter rather than extruding beyond a plot.
    float run=s.id==first?90.42f:bend?171.69f:116.12f;
    if (std::abs(quay.length-run)>.1f || quay.out.x<.55f) return false;
    // A survey can change the rear boundary but leave the frontage intact.
    constexpr float lengths[][6]={{90.42f,18.20f,90.42f,18.20f},
                                  {119.18f,19.32f,14.64f,42.12f,59.41f,19.61f},
                                  {27.04f,77.72f,94.20f,23.58f,91.84f,84.14f}};
    for (size_t i=0;i<ring.size();++i)
        if (std::abs(length(ring[i]-ring[(i+1)%ring.size()])-lengths[s.id==first?0:bend?2:1][i])>.1f)
            return false;
    Geo& base=lib.block(quay.at(run*.5f));
    roofSlab(base,ring,deck,limestone,Stone);
    base.walls(ring,-.25f,.035f,limestone,Stone);
    for (size_t j=0;j<ring.size();++j) {
        Edge edge(ring[j],ring[(j+1)%ring.size()]);
        auto& g=lib.block(edge.at(edge.length*.5f));
        const bool water=j>=start && j<end;
        int n=std::max(1,int(std::round(edge.length/6.55f)));
        float step=edge.length/n;
        auto corner=[&](float x,float y) {
            auto l=edge.at(x),r=edge.at(y);
            g.quad(l,r,r+up*deck,l+up*deck,cream,Stone);
            // Return the stone coping continuously around each bend. Mitre
            // the inside edge so it also stays in the plot at acute corners.
            auto inset=[&](Vec3 p,size_t side) {
                Vec3 n=Edge(ring[side],ring[(side+1)%ring.size()]).out;
                return p-(n+edge.out)*(.48f/(1+dot(n,edge.out)));
            };
            Vec3 a=x<.001f?inset(l,(j+ring.size()-1)%ring.size()):l-edge.out*.48f;
            Vec3 b=y>edge.length-.001f?inset(r,(j+1)%ring.size()):r-edge.out*.48f;
            g.extrude({l,r,b,a},deck,.64f,ivory,Stone);
        };
        auto returnWall=[&](float a,float b,float depth) {
            Vec3 l=edge.at(a),r=edge.at(b),d=edge.out*depth;
            g.quad(l-d,r-d,r-d+up*deck,l-d+up*deck,cream,Stone);
            g.quad(l,l-d,l-d+up*deck,l+up*deck,sand,Stone);
            g.quad(r-d,r,r+up*deck,r-d+up*deck,sand,Stone);
        };
        for (int k=0;k<n;++k) {
            float a=step*k,b=step*(k+1);
            if (bend && water) {
                // The six surveyed Merchants retain their actual fitted bays
                // and lettering. Seat each one inside the new stone surround.
                Vec3 p=edge.at((a+b)*.5f);
                auto sign=std::find_if(std::begin(shops::addresses),std::end(shops::addresses),
                    [&](const auto& address){return address.way==s.id && std::abs(p.x-address.x)<.6f &&
                                                                     std::abs(p.z-address.z)<.6f;});
                if (sign!=std::end(shops::addresses)) {
                    Vec3 address{float(sign->x),0,float(sign->z)};
                    float shift=dot(address-p,edge.along);
                    corner(a,a+.18f);
                    corner(b-.18f,b);
                    returnWall(a+.18f,b-.18f,.32f);
                    Vec3 foot=edge.at((a+b)*.5f+shift,0,-.314f);
                    float width=step-.36f-2*std::abs(shift);
                    lib.arcade(Part::Merchant,1,foot,edge.yaw,{width/bay,deck/basePitch,1},cream);
                    lib.fittings.fit(lib.scene,s.id,Bay::Lobby,foot,edge.yaw,width,deck);
                    g.box(edge.at((a+b)*.5f,deck+.18f,-.29f),{step-.08f,.81f,.51f},ivory,Stone,edge.yaw);
                    continue;
                }
            }
            // Full masonry at corners keeps the perpendicular shop reveals
            // apart, even at the acute end by Marina Gate 2.
            // Only a slim joint separates shops on the near-straight runs.
            if (k==0) {a=water && j>start?.24f:1.84f;corner(0,a);}
            if (k==n-1) {
                float joint=water && j+1<end?.24f:1.84f;
                corner(b-joint,b);
                b-=joint;
            }
            int group=(k+int(j))%9;
            Part type=group>=6?Part::Store:group<3?Part::Point:Part::Arch;
            lib.arcade(type,1,edge.at((a+b)*.5f),edge.yaw,{(b-a)/bay,1,1},
                       !water?cream:group>=6?pale:group<3?peach:cream);
            for (float x:{a,b}) if (x<2 || x>edge.length-2) {
                Vec3 l=edge.at(x,0,-1.68f),r=edge.at(x);
                if (x<2) std::swap(l,r);
                g.quad(l,r,r+up*deck,l+up*deck,sand,Stone);
            }
        }
    }

    // A real rectangular wing, including the long return, rear elevation
    // and roof. The gallery's front plane lies on the perimeter, with the
    // glass as far as 1.38 m behind it. Short party returns use solid stone.
    auto house=[&](float left,float right,float setback,float depth,float top,int rows,
                   std::string_view pattern,Color colour,float rise,bool rear=false) {
        Edge front(quay.at(left,0,-setback),quay.at(right,0,-setback));
        float width=front.length;
        Vec3 mid=front.at(width*.5f,0,-depth*.5f);
        Geo& g=lib.block(mid);
        Ring plan{front.a,front.at(width),front.at(width,0,-depth),front.at(0,0,-depth)};
        float h=top-deck;
        for (int i=0;i<4;++i) {
            Edge e(plan[i],plan[(i+1)%4]);
            bool publicFace=i==(rear?2:0);
            bool endWall=(i==1 && right>run-2) || (i==3 && left<2);
            int n=publicFace?int(pattern.size()):int(std::round(e.length/5.9f));
            if (!publicFace && !endWall && (i%2 || (i==2 && !bend))) n=0;
            if (!n) {
                g.quad(e.at(0,deck),e.at(e.length,deck),e.at(e.length,top),e.at(0,top),colour,Stucco);
                continue;
            }
            float step=e.length/n;
            for (int j=0;j<n;++j) {
                char key=publicFace?pattern[j]:'p';
                Part kind=key=='a'?Part::Loggia:key=='f'?Part::French:Part::Pair;
                lib.arcade(kind,rows,e.at(step*(j+.5f),deck),e.yaw,{step/bay,h/(rows*floorPitch),1},colour);
            }
            // Slender squared end pilasters return onto the side walls.
            for (float x:{.17f,e.length-.17f})
                g.box(e.at(x,deck+h*.5f,-.02f),{.37f,h,.32f},colour,Stone,e.yaw);
        }
        g.box(mid+up*(top-.32f),{width+.23f,.25f,depth+.25f},colour*.78f,Stone,front.yaw);
        g.box(mid+up*(top-.10f),{width+.48f,.22f,depth+.48f},colour,Stone,front.yaw);
        Ring roof=rectangle(width*.5f+.23f,depth*.5f+.23f);
        for (Vec3& v:roof) v=mid+front.along*v.x+front.out*v.z;
        hip(g,roof,top,rise,colour.z>.8f?slate:tile);
    };
    auto turret=[&](float x,float inset,Part part) {
        lib.arcade(part,1,quay.at(x,deck,-inset),quay.yaw,{1,1,1},part==Part::Rotunda?pale:sand);
    };
    auto stair=[&](float x,float d,float top) {
        // Roof access rising through the tiled hipped roof. Start inside
        // the house so the lookout never perches on a sloping face.
        auto& g=lib.block(quay.at(x));
        auto mark=g.mark();
        g.box({0,1.04f,0},{7.16f,2.5f,6.18f},sand,Stone);
        for (float s:{-1.f,1.f}) {
            g.box({0,1.45f,s*3.10f},{3.84f,.95f,.13f},shade,Metal);
            g.box({0,1.45f,s*3.19f},{.18f,1.f,.11f},cream,Stone);
        }
        g.box({0,2.32f,0},{7.75f,.31f,6.63f},ivory,Stone);
        hip(g,rectangle(3.96f,3.43f),2.47f,2.03f,slate);
        g.transform(mark,quay.at(x,top,-d),quay.yaw);
    };

    // p = paired windows, f = double-height French doors, a = arched loggia.
    if (s.id==first) {
        house(1,21,2.78f,7.7f,12.36f,2,"fppf",cream,1.47f);
        house(21.6f,34,1.81f,8.7f,14.85f,3,"fap",sand,1.37f);
        house(34.6f,58,1.12f,9.6f,17.94f,4,"paap",peach,1.92f);
        house(58.6f,70,2.08f,8.44f,14.87f,3,"pa",sand,1.53f);
        turret(75.37f,5.62f,Part::Rotunda);
        turret(85.17f,6.36f,Part::Pavilion);
        house(1.21f,31,11.43f,6,14.13f,2,"ppafp",sand,1.04f,true);
        house(31.66f,63,11.57f,5.9f,16.42f,3,"pfppap",peach,1.32f,true);
        house(63.64f,88.9f,11.45f,6,12.75f,2,"pfpf",cream,1.14f,true);
    } else if (s.id==second) {
        turret(5.34f,5.84f,Part::Rotunda);
        house(10.58f,30.75f,3.58f,7.31f,12.19f,2,"fppf",sand,1.23f);
        house(31.34f,42.4f,2.49f,8.61f,14.45f,2,"fp",cream,1.71f);
        house(43,73.91f,2.33f,8.97f,18.18f,4,"apappa",peach,1.76f);
        stair(60.95f,6.89f,18.18f);
        house(74.51f,84.4f,2.48f,8.33f,14.28f,2,"pf",sand,1.54f);
        house(85,101.15f,3.25f,7.57f,12.35f,2,"fpf",cream,1.17f);
        house(101.76f,114.92f,1.37f,9.28f,14.84f,2,"ffa",sand,1.73f);
        house(.87f,33,12.01f,6.7f,14.22f,2,"pappfp",sand,1.05f,true);
        house(33.68f,70,12.16f,6.49f,16.03f,3,"fppapap",peach,1.37f,true);
        house(70.62f,98,11.83f,6.9f,14.07f,2,"pfppf",cream,1.17f,true);
        house(98.66f,115.26f,11.95f,6.78f,13.93f,2,"pap",sand,1.36f,true);
    } else {
        // v01-1992. The longer plot turns in front of the pale twin.
        turret(5.62f,6.31f,Part::Rotunda);
        house(11,34,3.45f,10.69f,12.78f,2,"fpfp",cream,1.42f);
        house(34.63f,48,3.72f,10.64f,14.33f,3,"paf",sand,1.56f);
        house(48.64f,78.21f,5.54f,9.57f,17.92f,4,"pappap",peach,1.61f);
        stair(58.1f,10.53f,17.92f);
        house(78.84f,100,6.49f,8.59f,12.58f,2,"fppf",cream,1.21f);
        house(100.66f,128,4.44f,10.44f,16.71f,3,"paapf",sand,1.66f);
        house(128.67f,140,3.66f,10.45f,14.04f,2,"fp",peach,1.51f);
        house(140.64f,160.42f,2.91f,11.36f,12.62f,2,"fpfp",cream,1.31f);
        turret(166.27f,6.36f,Part::Rotunda);
        house(1.22f,45.36f,16.51f,8.93f,14.18f,2,"papfppap",sand,1.21f,true);
        house(46.1f,88.3f,17.71f,11.47f,15.63f,3,"ppappfap",peach,1.68f,true);
        house(89,125.7f,17.31f,9.86f,14.35f,2,"fpppafp",cream,1.36f,true);
        house(126.32f,170.4f,15.97f,6.94f,12.69f,2,"ppfpapfp",sand,1.16f,true);
    }
    return true;
}
} // namespace pearl::districts::portico
