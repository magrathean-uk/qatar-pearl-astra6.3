#pragma once
// Private to Districts.cpp. Each bay is built once, facing +z, with its feet at y=0.
// The map fitter varies bay widths and storey heights independently of reveal depth.
#include "Geo.hpp"
#include <array>
#include <numbers>

namespace pearl::districts {
constexpr Color ivory{.974f,.945f,.862f}, chalk{.99f,.98f,.946f}, limestone{.879f,.813f,.695f};
constexpr Color salmon{.935f,.557f,.427f}, iron{.131f,.156f,.147f}, bronze{.284f,.211f,.174f};
constexpr Color jade{.054f,.453f,.413f}, rose{.641f,.224f,.214f};
constexpr Color pane{.215f,.316f,.313f}, seaGlass{.334f,.521f,.584f};
constexpr float pi = std::numbers::pi_v<float>;
constexpr float floorPitch = 3.45f, basePitch = 4.4f;

enum class Bay {
    Grille, Garage, ShutterDoor, Shop, Cafe, Arcade, Porch, Lobby, Plant, // ground
    Fan, Triple, Gallery, Stair, Pointed, Lemon, Blush, Apricot, // Qanat
    Medina, Loggia, Marina, Villa, Shutters, Gewan, Ribbon, // other low rise
    GateEye, GatePortal, GateWindow, Panels, Service, ArcDoors, Plinth,
    Pair, RosePair, Shade, HighSill, Petal, Juliet, Venetian, Timber, Recessed, GardenPair, Garden,
    CanalDeck, CanalIron, Planter, Parking, Access, // fitted Qanat elevations and attachments
    Porto, Terrace, Viva, Recess, BayView, Curtain, Crown, Lancet, Colonnade // towers
};
enum class Lod { Near, Middle, Far };

constexpr float widthOf(Bay b) {
    if (b >= Bay::Porto) return 10.8f;
    if (b == Bay::Stair) return 3.4f;
    if (b >= Bay::GateEye && b <= Bay::GateWindow) return 4.5f;
    return 6.6f;
}
constexpr float pitchOf(Bay b) {
    return b<=Bay::Plant || (b>=Bay::GateEye && b<=Bay::Plinth) ||
           b==Bay::Parking || b==Bay::Access ? basePitch : floorPitch;
}

struct Elevation {
    Geo g;
    Bay type;
    int rows;
    bool near, far;
    float width;

    Elevation(Bay b, int n, Lod level)
        : type(b), rows(n), near(level==Lod::Near), far(level==Lod::Far), width(widthOf(b)) {}

    bool fitted() const {
        return (type>=Bay::GateEye && type<Bay::Porto) || (type==Bay::Apricot && rows==4) ||
               (type>=Bay::Fan && type<=Bay::Apricot && rows==5);
    }

    // Backless, mitre-free trim. Shadowed returns meet the plaster at z=0.
    void face(float x, float y, float w, float h, float z, Color c, Material m = Stucco) {
        float a=x-w*.5f, b=x+w*.5f;
        g.quad({a,y,z},{b,y,z},{b,y+h,z},{a,y+h,z},c,m);
    }
    enum Returns { TopBottom=1, Left=2, Right=4, LeftRight=Left|Right, AllReturns=TopBottom|LeftRight };
    void relief(float x, float y, float w, float h, float z, Color c, Material m = Stucco,
                float back = -.008f, unsigned sides = AllReturns) {
        float a=x-w*.5f, b=x+w*.5f;
        face(x,y,w,h,z,c,m);
        if (far) return;
        if (sides&TopBottom) {
            g.quad({a,y,back},{b,y,back},{b,y,z},{a,y,z},c*.83f,m);
            g.quad({a,y+h,z},{b,y+h,z},{b,y+h,back},{a,y+h,back},c,m);
        }
        if (sides&Left) g.quad({a,y,back},{a,y,z},{a,y+h,z},{a,y+h,back},c*.92f,m);
        if (sides&Right) g.quad({b,y,z},{b,y,back},{b,y+h,back},{b,y+h,z},c*.92f,m);
    }
    // Outward-facing balcony or shop glazing. The atlas is top-down, with
    // individual panes inside the quadrant gutters. No atlas at long range.
    void glass(float x, float y, float w, float h, int swatch, float z=.055f) {
        if (swatch<0 || far) {
            Color clear=fitted() && swatch!=-1 ? Color{.467f,.571f,.553f} : pane;
            face(x,y,w,h,z,swatch==-2 ? seaGlass : clear,Glass);
            return;
        }
        float u=.5f*(swatch&1), v=.5f*(swatch>>1);
        float l=x-.5f*w, r=x+.5f*w;
        g.quadUV({l,y,z},{r,y,z},{r,y+h,z},{l,y+h,z},{.944f,.944f,.93f},Facade,
                 u+.006f,v+.494f,u+.494f,v+.006f);
    }
    // A relief ring with an actual soffit. The spring line is the flat base
    // of a filled tympanum, or the top of an open colonnade if fill is false.
    void arch(float x, float y, float r, float rise, float trim, Color stone, Color field,
              ArchShape shape=ArchShape::Round, float z=.215f, bool fill=true, bool light=false) {
        int n=far ? 4 : near ? 14 : 8;
        auto inner=Geo::archCurve(r,rise,shape,n);
        auto outer=Geo::archCurve(r+trim,rise+trim,shape,n);
        auto p=[&](GeoPt a, float d) { return Vec3{x+a.x,y+a.y,d}; };
        float depth=z-.125f;
        for (int j=0;j<n;++j) {
            Vec3 a=p(inner[j],z), b=p(inner[j+1],z), c=p(outer[j+1],z), d=p(outer[j],z);
            Vec3 ai=p(inner[j],depth), bi=p(inner[j+1],depth);
            if (fill) g.tri({x,y,depth},bi,ai,field,light ? Glass : Stucco);
            if (far) continue;
            g.quad(a,b,c,d,stone);
            g.quad(ai,bi,b,a,stone*.82f);
            if (near) {
                g.quad(d,c,p(outer[j+1],-.006f),p(outer[j],-.006f),stone*.95f);
                // A second, narrow bead just proud of the main archivolt.
                Vec3 k=(c-b)*.28f, l=(d-a)*.28f, step{0,0,.024f};
                g.quad(a+step,b+step,b+k+step,a+l+step,chalk);
                g.quad(a+l+step,b+k+step,b+k,a+l,ivory);
            }
        }
        if (near) {
            relief(x,y+rise-.039f,.154f,trim+.109f,z+.068f,chalk);
            for (float s : {-1.f,1.f})
                relief(x+s*(r+trim*.5f),y-.065f,trim+.118f,.102f,z+.047f,chalk);
        }
    }
    void pediment(float x, float y, float w) {
        Vec3 a{x-w*.5f,y,.188f}, b{x+w*.5f,y,.188f}, t{x,y+.33f,.188f};
        g.tri(a,b,t,limestone);
        g.beam(a,t,.155f,.09f,ivory,Stucco);
        g.beam(t,b,.155f,.09f,ivory,Stucco);
        if (near) {
            g.beam({x-w*.33f,y,.226f},{x,y+.22f,.226f},.09f,.035f,chalk,Stucco);
            g.beam({x,y+.22f,.226f},{x+w*.33f,y,.226f},.09f,.035f,chalk,Stucco);
        }
    }

    // A framed casement, with deep jamb returns and a sill extending past
    // both jambs. The glazing sits behind the frame and the masonry lip.
    enum Backing { Unspecified, Plaster };
    void window(float x,float y,float w,float h,int swatch,Color stone=ivory,Backing backing=Unspecified) {
        if (far) {
            if ((type>=Bay::Fan && type<=Bay::Apricot) || fitted())
                face(x,y-.10f,w+.27f,h+.25f,.043f,stone);
            glass(x,y,w,h,swatch,.096f);
            return;
        }
        const Color frame=fitted()?Color{.079f,.137f,.129f}:(type==Bay::Medina || type==Bay::Loggia) ? bronze : iron;
        face(x,y-.04f,w+.12f,h+.1f,.026f,frame,Metal);
        glass(x,y,w-.106f,h-.11f,swatch);
        if (near) {
            // The upper street wall closes the stonework at z=0. Both stiles
            // run into the sill, lintel and jambs. The transom ends inside
            // the stiles. Keep every return where the backing isn't known.
            bool inset=backing==Plaster;
            for (float s : {-1.f,1.f})
                relief(x+s*(w*.5f-.025f),y-.01f,.057f,h+.028f,.102f,frame,Metal,.024f,
                       inset ? (s<0 ? Right : Left) : AllReturns);
            relief(x,y+h*.63f,w-.09f,.056f,.094f,frame,Metal,.047f,inset ? TopBottom : AllReturns);
            relief(x,y,.052f,h,.097f,frame,Metal,.05f,inset ? LeftRight : AllReturns);
            if (fitted() && swatch>=0) relief(x+.047f,y+h*.39f,.034f,.144f,.129f,bronze,Metal,.089f);
        } else {
            face(x,y,fitted()?.084f:.063f,h,.102f,frame,Metal);
            if (fitted()) face(x,y+h*.63f,w-.09f,.085f,.096f,frame,Metal);
        }
        for (float s : {-1.f,1.f}) {
            float col=x+s*(w*.5f+.067f);
            if (near) {
                relief(col,y-.05f,.145f,h+.12f,.187f,stone);
                relief(col+s*.053f,y,.041f,h,.212f,chalk);
            } else {
                face(col,y-.05f,.145f,h+.12f,.187f,stone);
                float ix=col-s*.0725f;
                Vec3 a{ix,y,.025f}, b{ix,y,.187f}, v{0,h,0};
                if (s<0) std::swap(a,b);
                g.quad(a,b,b+v,a+v,stone*.82f);
            }
        }
        relief(x,y+h-.018f,w+.377f,.135f,.231f,stone);
        relief(x,y-.129f,w+.43f,.143f,.26f,stone);
        if (near) {
            relief(x,y-.043f,w+.488f,.066f,.303f,chalk);
            relief(x,y+h+.096f,w+.424f,.046f,.278f,chalk);
            for (float s : {-1.f,1.f})
                relief(x+s*w*.38f,y-.224f,.114f,.11f,.193f,stone);
        }
    }

    // Scrolled stone consoles cut through a transverse section, down the
    // underside of the cantilever. The outside of a right-hand section is +x.
    void console(float x,float y,float depth,float half) {
        std::array<Vec3,6> p{{{x+half,y,.015f},{x+half,y-.426f,.015f},
            {x+half,y-.426f,.23f*depth},{x+half,y-.249f,.43f*depth},
            {x+half,y-.132f,.84f*depth},{x+half,y,.90f*depth}}};
        Vec3 dx{2*half,0,0};
        for (int j=1;j<5;++j) {
            g.tri(p[0],p[j+1],p[j],ivory);
            g.tri(p[0]-dx,p[j]-dx,p[j+1]-dx,ivory);
            g.quad(p[j],p[j+1],p[j+1]-dx,p[j]-dx,ivory*.91f);
        }
    }
    enum Sockets { Neither, AtA, AtB, Both };
    void railBeam(Vec3 a,Vec3 b,float width,float depth,Color c,Material m,Sockets sockets) {
        auto start=g.mark();
        g.beam(a,b,width,depth,c,m);
        if (sockets==Neither || g.m.v.size()!=start.v+24) return;
        // Geo::beam uses boxAxes' six independent quads. The third and
        // fourth are the caps at a and b. All have the same index pattern.
        auto first=g.m.v.begin()+start.v+(sockets==AtB ? 12 : 8);
        int count=sockets==Both ? 2 : 1;
        g.m.v.erase(first,first+4*count);
        g.m.i.resize(g.m.i.size()-6*count);
    }

    // Balustrades wrap the cheeks as well as the front. Turned profile taken
    // down to a silhouette in the middle band. The upper storey gets iron.
    void rail(Vec3 a, Vec3 b, bool black, Sockets posts=Neither) {
        Vec3 u=unit(b-a), up{0,1,0};
        float len=length(b-a);
        Color c=black ? iron : chalk;
        Material m=black ? Metal : Stucco;
        float thick=black ? .048f : .155f;
        g.beam(a+up*.852f,b+up*.852f,thick*1.2f,thick*.72f,c,m);
        // Both handrails project above the posts. Only the lower runs fit.
        if (black && near) railBeam(a+up*.724f,b+up*.724f,.024f,.028f,c,m,posts);
        if (near || !black) railBeam(a+up*.092f,b+up*.092f,thick,thick*.86f,c,m,posts);
        int divisions=std::max(2,int(std::round(len/(black?.168f:.265f))));
        // A 27 mm square fits even on a diagonal (half-diagonal <20 mm).
        bool seated=a.y==b.y && len/divisions>.020f;
        for (int j=1;j<divisions;++j) {
            Vec3 foot=a+(b-a)*(float(j)/divisions);
            if (black) {
                if (near) {
                    railBeam(foot+up*.08f,foot+up*.85f,.027f,.027f,c,m,seated ? Both : Neither);
                    if (j%3==1 && j+1<divisions) {
                        Vec3 mid=foot+up*.464f+u*(len/divisions*.5f);
                        // Separate forged flats avoid twisting a sweep frame at
                        // the two vertical tangents of this upright lozenge.
                        for (float side : {-1.f,1.f}) for (float end : {-1.f,1.f})
                            g.beam(mid+u*(side*.085f),mid+up*(end*.233f),.023f,.021f,c,m);
                    }
                } else if (j%2) {
                    g.quad(foot-u*.024f,foot+u*.024f,foot+u*.024f+up*.85f,foot-u*.024f+up*.85f,c,m);
                }
            } else if (near) {
                g.lathe(foot,up,{{.083f,.12f},{.083f,.193f},{.05f,.226f},{.097f,.35f},
                            {.092f,.415f},{.044f,.588f},{.055f,.69f},{.084f,.742f},{.084f,.818f}},
                        c,m,6,false,62);
            } else {
                Vec3 v=u*.073f;
                g.quad(foot-v+up*.136f,foot+v+up*.136f,foot+v*.56f+up*.79f,foot-v*.56f+up*.79f,c,m);
            }
        }
    }
    void balcony(float y,float w,float d,bool black) {
        float half=w*.5f;
        if (far) {
            face(0,y-.21f,w,.245f,d,ivory);
            face(0,y+.69f,w,black?.07f:.14f,d,black?iron:chalk);
            if (fitted() || type==Bay::Apricot) {
                g.quad({-half,y-.21f,0},{half,y-.21f,0},{half,y-.21f,d},{-half,y-.21f,d},limestone);
                for (float x : {-half,half}) {
                    Vec3 a{x,y-.21f,0}, b{x,y-.21f,d}, rise{0,.245f,0};
                    if (x>0) std::swap(a,b);
                    g.quad(a,b,b+rise,a+rise,ivory);
                    face(x*.97f,y,.106f,.721f,d-.042f,black?iron:chalk);
                }
            }
            return;
        }
        relief(0,y-.233f,w,.236f,d,ivory);
        if (near || fitted()) {
            relief(0,y-.068f,w+.06f,.082f,d+.043f,chalk);
            for (float s : {-1.f,1.f}) console(s*(half-.186f),y-.232f,d,.109f);
            if (type==Bay::Gallery || type==Bay::Pointed || type==Bay::Petal) {
                for (float s : {-1.f,1.f}) console(s*.952f,y-.232f,d,.109f);
            } else if (type!=Bay::CanalDeck && type!=Bay::CanalIron) console(0,y-.232f,d,.109f);
        }
        float px=half-.117f, pz=d-.119f;
        rail({-px,y,pz},{px,y,pz},black,Both);
        rail({-px,y,.17f},{-px,y,pz},black,AtB);
        rail({px,y,pz},{px,y,.17f},black,AtA);
        for (float s : {-1.f,1.f}) {
            float a=black?.062f:.197f;
            g.box({s*px,y+.426f,pz},{a,.88f,a},black?iron:chalk,black?Metal:Stucco);
        }
    }

    void cornice(float y, bool dentils) {
        relief(0,y-.20f,width,.203f,.53f,ivory);
        if (far) return;
        relief(0,y-.354f,width,.155f,.29f,limestone);
        if (near) {
            relief(0,y-.078f,width,.08f,.601f,chalk);
            relief(0,y-.41f,width,.062f,.323f,ivory);
        }
        if (dentils) {
            int n=int(width/.405f);
            for (int j=0;j<n;++j) {
                float x=width*((j+.5f)/n-.5f);
                if (near) {
                    relief(x,y-.48f,.153f,.275f,.434f,ivory);
                    relief(x,y-.345f,.166f,.14f,.495f,chalk);
                } else face(x,y-.458f,.17f,.242f,.44f,ivory);
            }
        }
        if ((type>=Bay::Fan && type<=Bay::Apricot) || (type>=Bay::Pair && type<=Bay::Garden)) {
            // The first course overhangs the cornice. Its individual clay
            // rolls are easiest to see looking up from the narrow canals.
            constexpr Color tile{.541f,.398f,.321f};
            if (!near) {face(0,y,width,.084f,.622f,tile,Tile); return;}
            int n=int(std::round(width/.213f));
            float w=width/n;
            Vec3 back{0,.099f,-.657f};
            for (int i=0;i<n;++i) {
                Vec3 centre{(i+.5f)*w-.5f*width,y+.003f,.659f};
                auto roll=[&](int k) {
                    float phi=pi*k*.25f;
                    return centre+Vec3{-.5f*w*std::cos(phi),.074f*std::sin(phi),0};
                };
                for (int j=0;j<4;++j) {
                    Vec3 a=roll(j), b=roll(j+1);
                    g.quad(a,b,b+back,a+back,tile,Tile);
                    g.tri(centre,b,a,tile*.755f,Tile);
                }
            }
        }
    }

    void valance(Vec3 a,Vec3 b,Color colour) {
        Vec3 drop{0,.147f,0};
        g.quad(a-drop,b-drop,b,a,colour*.93f,Cloth);
        if (!near) return;
        int count=std::max(1,int(length(a-b)/.192f));
        for (int i=0;i<count;++i) {
            Vec3 mid=a-drop+(b-a)*((i+.5f)/count), r=(b-a)*(.5f/count);
            auto pt=[&](int q) {
                float phi=pi*q*.25f;
                return mid-r*std::cos(phi)-Vec3{0,.083f*std::sin(phi),0};
            };
            for (int k=0;k<4;++k) g.tri(mid,pt(k),pt(k+1),colour,Cloth);
        }
    }
    void awning(float x,float y,float w,Color colour,bool round) {
        if (round && !far) {
            int n=near?16:8, m=near?6:3;
            auto shell=[&](int i,int j) {
                float theta=pi*i/n, phi=pi*.5f*j/m;
                return Vec3{x-.5f*w*std::cos(theta)*std::cos(phi),
                            y-.764f+.764f*std::sin(phi),.16f+.976f*std::sin(theta)*std::cos(phi)};
            };
            for (int i=0;i<n;++i) {
                for (int j=0;j<m;++j) {
                    Vec3 a=shell(i,j), b=shell(i+1,j), c=shell(i,j+1);
                    if (j+1==m) g.tri(a,b,{x,y,.16f},colour,Cloth);
                    else g.quad(a,b,shell(i+1,j+1),c,colour,Cloth);
                    if (near && i%4==0) g.beam(a,c,.024f,.025f,colour*1.21f,Cloth);
                }
                valance(shell(i,0),shell(i+1,0),colour);
            }
            return;
        }
        Vec3 a{x-w*.5f,y,.175f}, b=a+Vec3{0,-.74f,1.21f};
        Vec3 span{w,0,0};
        g.quad(b,b+span,a+span,a,colour,Cloth);
        if (!far) {
            Vec3 corner{a.x,b.y,a.z};
            g.tri(a,corner,b,colour*.85f,Cloth);
            g.tri(a+span,b+span,corner+span,colour*.85f,Cloth);
        }
        valance(b,b+span,colour);
        if (near) g.beam(b,b+span,.027f,.036f,ivory,Cloth);
    }
    void lantern(float x,float y) {
        if (!near) return;
        relief(x,y-.17f,.158f,.44f,.109f,bronze,Metal);
        g.beam({x,y+.11f,.088f},{x,y+.27f,.377f},.05f,.046f,iron);
        g.cone({x,y+.095f,.381f},{x,y+.269f,.381f},.163f,.038f,iron,Metal,6);
        g.cone({x,y-.159f,.381f},{x,y+.093f,.381f},.077f,.142f,{.768f,.672f,.431f},Glass,6);
        g.cone({x,y-.28f,.381f},{x,y-.158f,.381f},.024f,.096f,bronze,Metal,6);
    }

    void louvre(float x,float y,float w,float h,bool lattice) {
        face(x,y,w,h,.036f,{.223f,.224f,.198f},Metal);
        if (far) return;
        for (float s : {-1.f,1.f}) relief(x+s*(w*.5f+.07f),y-.04f,.145f,h+.09f,.161f,ivory);
        relief(x,y+h,w+.29f,.083f,.176f,ivory);
        relief(x,y-.106f,w+.29f,.122f,.169f,ivory);
        if (lattice) {
            // Clipped diagonals form a pierced rhombus grille against the
            // dark louvre. Two planes allow clear crossings at grazing angles.
            for (float s : {-1.f,1.f}) {
                for (float offset=-h+.10f;offset<w-.04f;offset+=near?.184f:.304f) {
                    float lo=std::max(0.f,-offset), hi=std::min(h,w-offset);
                    auto at=[&](float t) { return Vec3{x+s*(t+offset-.5f*w),y+t,.108f+.012f*s}; };
                    Vec3 d{near?.021f:.035f,0,0};
                    g.quad(at(lo)-d,at(lo)+d,at(hi)+d,at(hi)-d,limestone,Metal);
                }
            }
        } else {
            int n=near ? 21 : 8;
            for (int k=0;k<n;++k) {
                float sy=y+h*(k+.36f)/n;
                if (near) relief(x,sy,w,.04f,.112f,bronze,Metal,.042f);
                else face(x,sy,w,.061f,.111f,bronze,Metal);
            }
        }
    }
    void storefront(float x, float w, int swatch, float h) {
        face(x,.076f,w+.18f,h+.159f,.021f,iron,Metal);
        glass(x,.15f,w,h,swatch,.059f);
        if (far) return;
        for (float s : {-1.f,0.f,1.f}) relief(x+s*w*.5f,.109f,.071f,h+.098f,.129f,iron,Metal,.023f);
        relief(x,h*.79f,w,.092f,.133f,bronze,Metal,.058f);
        relief(x,.024f,w+.24f,.125f,.253f,limestone,Stone);
        if (near) {
            for (float s : {-1.f,1.f})
                g.tube({x+s*.129f,.813f,.176f},{x+s*.129f,1.31f,.176f},.019f,limestone,Metal,6);
        }
    }
    void portico(float y) {
        for (float x : {-1.65f,1.65f}) {
            storefront(x,2.77f,x<0?2:3,3.33f);
            if (far) {
                face(x,y+2.59f,2.41f,.623f,.19f,pane,Glass);
                continue;
            }
            arch(x,y+2.50f,1.31f,1.24f,.168f,ivory,{},ArchShape::Round,1.274f,false);
        }
        if (!far) {
            g.arcade({-3.3f,y,.83f},{3.3f,y,.83f},2,.68f,4.17f,2.50f,.657f,
                     limestone,Stone,ArchShape::Round,near?14:8,1.24f);
            for (float x : {-3.13f,0.f,3.13f}) {
                float w=x==0 ? .701f : .342f;
                relief(x,y+.035f,w,.24f,1.226f,limestone,Stone,.41f);
                relief(x,y+2.306f,w,.17f,1.282f,ivory,Stone,.42f);
                if (near) {
                    relief(x,y+.255f,w,.055f,1.263f,ivory,Stone,.42f);
                    relief(x,y+2.237f,w,.071f,1.211f,ivory,Stone,.42f);
                    for (int j=1;j<6;++j)
                        face(x,y+.263f+j*.326f,w,.022f,1.164f,limestone*.76f,Stone);
                }
            }
            // Recess ceiling and floor between the arcade and the shop.
            relief(0,4.045f,width,.173f,1.173f,limestone,Stone);
            relief(0,.018f,width,.054f,1.215f,limestone,Stone);
        }
    }
    void ground() {
        switch (type) {
        case Bay::Grille:
            for (float x : {-1.65f,1.65f}) louvre(x,.338f,1.349f,3.166f,true);
            if (!far) relief(0,.037f,width,.212f,.124f,ivory,Stone);
            break;
        case Bay::ShutterDoor:
            relief(0,.06f,5.274f,3.22f,.053f,limestone*.884f,Metal);
            for (float x : {-2.741f,2.741f}) relief(x,.04f,.296f,3.44f,.261f,ivory,Stone);
            relief(0,3.276f,5.79f,.21f,.254f,ivory);
            for (int j=-2;j<=2;++j) {
                face(j*.946f,2.51f,.757f,.325f,.078f,ivory,Metal);
                glass(j*.946f,2.551f,.681f,.244f,-1,.105f);
            }
            if (near) for (int j=1;j<=6;++j)
                face(0,.101f+.46f*j,5.279f,.018f,.069f,limestone*.612f,Metal);
            break;
        case Bay::Garage:
            // Surface doors on utility buildings. Qanat has a cut in its shell.
            face(0,.052f,5.42f,2.98f,.032f,{.119f,.15f,.137f},Interior);
            for (float x : {-2.79f,2.79f}) relief(x,.031f,.20f,3.21f,.31f,ivory,Stone);
            relief(0,3.03f,5.83f,.20f,.338f,ivory);
            if (!far) for (float x : {-1.6f,0.f,1.6f}) louvre(x,3.33f,1.27f,.43f,false);
            break;
        case Bay::Arcade: portico(0); break;
        case Bay::Shop: case Bay::Cafe: case Bay::Lobby:
            for (float x : {-1.65f,1.65f}) {
                storefront(x,2.822f,x<0?2:3,3.38f);
                if (type!=Bay::Lobby) awning(x,3.615f,3.078f,type==Bay::Shop?jade:rose,type==Bay::Cafe);
                else if (!far) {
                    relief(x,3.558f,2.913f,.269f,.166f,bronze,Metal);
                    if (near) for (int k=0;k<4;++k)
                        relief(x,3.573f+k*.064f,2.924f,.028f,.22f,iron,Metal,.151f);
                }
            }
            if (type!=Bay::Lobby) lantern(0,2.57f);
            break;
        case Bay::Plant:
            louvre(-1.411f,.74f,2.44f,2.16f,false);
            louvre(1.411f,.74f,2.44f,2.16f,false);
            break;
        default:
            window(-1.51f,.295f,1.63f,2.549f,-1);
            arch(-1.51f,2.95f,.822f,.717f,.155f,ivory,pane,ArchShape::Round,.233f,true,true);
            window(1.48f,.91f,1.494f,1.971f,1);
            relief(-1.51f,.081f,2.31f,.169f,.43f,limestone,Stone);
            if (!far) {
                for (float s : {-1.f,1.f}) {
                    float x=-1.51f+s*.384f;
                    relief(x,.291f,.726f,1.037f,.118f,bronze,Wood,.042f);
                    if (near) {
                        face(x,.387f,.588f,.793f,.124f,{.386f,.254f,.182f},Wood);
                        relief(-1.51f+s*.10f,1.036f,.037f,.332f,.181f,limestone,Metal,.109f);
                    }
                }
                relief(-1.51f,1.282f,1.537f,.085f,.136f,bronze,Wood);
            }
            lantern(-.12f,2.337f);
            break;
        }
        float z=type==Bay::Arcade ? 1.35f : .388f;
        relief(0,3.895f,width,.506f,z,ivory);
        if (!far) {
            relief(0,3.853f,width,.089f,z+.061f,limestone);
            relief(0,4.284f,width,.115f,z+.095f,chalk);
            if (near) relief(0,4.178f,width,.059f,z+.054f,ivory);
        }
    }

    void palazzo(int row, float y) {
        bool top=row==rows-1;
        bool pointed=type==Bay::Pointed;
        bool italian=type==Bay::Blush || type==Bay::Lemon || type==Bay::Apricot;
        bool gallery=type==Bay::Gallery || type==Bay::Petal || pointed || type==Bay::Blush || type==Bay::Apricot;
        int count=type==Bay::Triple || type==Bay::Gallery || type==Bay::Petal ||
                  (type==Bay::Apricot && rows==4) || pointed ? 3 : 2;
        float step=count==3 ? 1.903f : type==Bay::Stair ? 1.019f : type==Bay::Fan ? 3.15f : 2.43f;
        float w=type==Bay::Stair ? .505f : count==3 ? 1.102f : 1.185f;
        for (int i=0;i<count;++i) {
            float x=step*(i-(count-1)*.5f);
            float sill=y+(gallery?.177f:.332f);
            float spring=y+(top && type!=Bay::Stair ? 2.637f : pointed ? 2.285f : 2.351f);
            int swatch=(i+row*3+int(type))%5;
            // Parted curtains, lowered blinds and clear lights alternate across adjoining rooms.
            constexpr int lights[]{0,1,-1,0,-3,1,0,-1,1,-3,0};
            int room=fitted()?lights[(i*3+row*7+int(type))%11]:(swatch<2?swatch:-1);
            window(x,sill,w,spring-sill,room,chalk,Plaster);
            if (type==Bay::Stair || (!italian && !top)) {
                bool dark=pointed || type==Bay::Stair;
                arch(x,spring+.096f,w*.506f,pointed?.866f:type==Bay::Stair?.335f:.589f,
                     type==Bay::Stair?.073f:.132f,chalk,dark?pane:type==Bay::Petal?Color{.972f,.854f,.599f}:salmon,
                     pointed?ArchShape::Pointed:ArchShape::Round,.241f,true,dark);
            } else if (type==Bay::Blush && row==rows-2) {
                arch(x,spring+.10f,w*.521f,.252f,.106f,ivory,limestone,ArchShape::Segmental);
            } else if (!far && (type==Bay::Lemon || (type==Bay::Blush && top))) {
                pediment(x,spring+.145f,w+.402f);
            }
        }
        if (gallery) {
            bool black=type==Bay::Apricot || (top && type!=Bay::Blush);
            balcony(y+.153f,count==3 ? 5.621f : 4.513f,row==0?.872f:1.595f,black);
        }
        if ((italian && row>0) || (top && type!=Bay::Stair) || row==1) {
            relief(0,y-.106f,width,italian?.181f:.133f,.157f,ivory);
            if (fitted() && !far) relief(0,y+.022f,width,.069f,.222f,chalk);
        }
        if (top) cornice(y+floorPitch,type!=Bay::Blush);
    }
    void lowRise(int row, float y) {
        bool top=row==rows-1;
        bool loggia=type==Bay::Loggia;
        bool villa=type==Bay::Villa || type==Bay::Shutters;
        bool modern=type==Bay::Gewan || type==Bay::Ribbon;
        if (loggia && !far) face(0,y+.071f,5.93f,3.215f,.012f,{.598f,.512f,.415f});
        for (int i=0;i<2;++i) {
            float x=(i-.5f)*3.116f;
            int swatch=(row+i)%3-1;
            if (modern) {
                glass(x,y+.161f,2.864f,2.87f,i==row%2 ? -2 : swatch);
                if (!far) {
                    relief(x,y+.16f,.069f,2.89f,.13f,bronze,Metal);
                    relief(x-1.422f,y+.14f,.075f,2.91f,.138f,iron,Metal);
                    relief(x,y+2.50f,2.838f,.068f,.128f,iron,Metal);
                }
            } else {
                float w=type==Bay::Shutters ? 1.344f : villa ? 1.569f : 1.804f;
                float sill=y+(loggia ? .192f : .406f);
                bool archHead=(top && !villa) || type==Bay::Marina || type==Bay::Shutters;
                float head=y+(archHead ? 2.268f : 2.727f);
                window(x,sill,w,head-sill,swatch,villa?ivory:limestone,Plaster);
                if (archHead)
                    arch(x,head+.103f,w*.51f,.599f,.134f,ivory,pane,
                         type==Bay::Marina ? ArchShape::Round : ArchShape::Segmental,.23f,true,true);
                if (!far && type==Bay::Shutters)
                    for (float s : {-1.f,1.f})
                        relief(x+s*.999f,sill,.333f,head-sill,.105f,{.257f,.276f,.238f},Wood);
            }
        }
        if (loggia) balcony(y+.161f,5.68f,.92f,true);
        if (modern) {
            float front=type==Bay::Gewan ? 1.048f : .397f;
            relief(0,y-.038f,width,.224f,front,limestone,Stone);
            if (type==Bay::Gewan) {
                face(0,y+.19f,6.243f,.919f,front-.095f,{.421f,.558f,.584f},Glass);
                if (!far) relief(0,y+1.104f,6.271f,.052f,front-.057f,iron,Metal,front-.157f);
            }
        }
        if (top) cornice(y+floorPitch,!villa && !modern);
    }
    // A second open storey behind the high arcade of the marina towers.
    // Glazing is at the shell. Columns and balustrade stand a metre forward.
    void colonnade(int row,float y) {
        bool last=row+1==rows;
        for (float x : {-3.6f,0.f,3.6f}) {
            float h=last?1.977f:2.87f;
            glass(x,y+.18f,2.734f,h,far?-1:row%2);
            if (last)
                arch(x,y+2.08f,1.347f,1.057f,.145f,ivory,pane,ArchShape::Round,1.34f,far,true);
            if (far) {
                face(x,y+.875f,2.786f,.174f,1.117f,limestone);
                continue;
            }
            relief(x,y+.18f,.068f,h,.109f,iron,Metal);
            if (near) {
                rail({x-1.35f,y+.145f,1.062f},{x+1.35f,y+.145f,1.062f},false);
            } else face(x,y+.858f,2.771f,.149f,1.114f,ivory);
        }
        if (far) return;
        if (last) {
            g.arcade({-.5f*width,y,.857f},{.5f*width,y,.857f},3,.906f,3.368f,2.08f,.718f,
                     limestone,Stone,ArchShape::Round,near?14:8,1.057f);
        }
        for (float x : {-5.188f,-1.8f,1.8f,5.188f}) {
            float w=std::abs(x)>5?.419f:.836f;
            if (!last) relief(x,y,w,floorPitch,1.185f,limestone,Stone);
            relief(x,y+.136f,w,.175f,1.321f,ivory,Stone,.48f);
            relief(x,y+1.95f,w,.132f,1.291f,ivory,Stone,.48f);
            if (near) relief(x,y+.287f,w*.556f,1.671f,1.246f,limestone,Stone,1.16f);
        }
        relief(0,y,width,.161f,1.303f,ivory,Stone);
        relief(0,y+3.336f,width,.114f,1.349f,ivory,Stone);
    }
    void tower(int row, float y) {
        if (type==Bay::Colonnade) {colonnade(row,y); return;}
        bool terrace=type==Bay::Terrace || type==Bay::Recess || type==Bay::BayView;
        bool crown=type==Bay::Crown || type==Bay::Lancet;
        bool curtain=type==Bay::Curtain;
        bool modern=type==Bay::BayView || curtain;
        Color stone=type==Bay::Porto || type==Bay::Terrace ? limestone : ivory;
        int count=terrace ? 2 : 3;
        float step=terrace ? 3.76f : 3.31f;
        if (terrace) face(0,y,8.69f,floorPitch,.016f,modern ? iron : Color{.43f,.359f,.29f});
        for (int j=0;j<count;++j) {
            float x=(j-(count-1)*.5f)*step;
            float w=terrace ? 3.56f : curtain ? 3.205f : crown ? 2.296f : type==Bay::Viva ? 1.698f : 1.52f;
            float base=y+(terrace || curtain ? .148f : .562f);
            float top=y+(crown ? 2.201f : curtain ? 3.19f : 2.736f);
            int swatch=modern ? -2 : (row+j)%4==0 ? 1 : -1;
            if (near && !modern && !terrace) window(x,base,w,top-base,swatch,stone);
            else {
                glass(x,base,w,top-base,swatch,.066f);
                if (!far) {
                    face(x,base,.083f,top-base,.081f,iron,Metal);
                    if (!curtain) face(x,base-.128f,w+.265f,.13f,.137f,stone);
                    if (near) relief(x,top-.58f,w,.07f,.102f,iron,Metal,.051f);
                }
            }
            if (crown && row==rows-1)
                arch(x,top+.082f,w*.505f,.866f,.162f,stone,pane,
                     type==Bay::Lancet ? ArchShape::Pointed : ArchShape::Round,.31f,true,true);
        }
        if (terrace) {
            float d=type==Bay::Recess ? 1.27f : 1.671f;
            if (far) {
                face(0,y+.032f,8.86f,.264f,d,stone);
                face(0,y+1.065f,8.64f,.111f,d,stone);
            } else if (type==Bay::Terrace) {
                // Bowed Porto balconies, a curved soffit and a following rail.
                for (int j=0;j<6;++j) {
                    auto edge=[&](int k) {
                        float t=(k-3)/3.f;
                        return Vec3{4.36f*t,y+.101f,d-.864f*t*t};
                    };
                    Vec3 a=edge(j), b=edge(j+1), up{0,.208f,0};
                    Vec3 aa{a.x,a.y,0}, bb{b.x,b.y,0};
                    g.quad(a,b,b+up,a+up,stone);
                    g.quad(aa,bb,b,a,stone*.81f);
                    g.quad(a+up,b+up,bb+up,aa+up,stone);
                    if (near) rail(a+up,b+up,true);
                    else {
                        Vec3 r{0,1.05f,0};
                        g.quad(a+r,b+r,b+r+up*.5f,a+r+up*.5f,ivory);
                    }
                }
            } else {
                relief(0,y+.039f,8.813f,.245f,d,stone);
                face(0,y+.292f,8.635f,.846f,d-.146f,modern ? seaGlass : limestone,modern ? Glass : Stone);
                relief(0,y+1.131f,8.684f,.081f,d-.068f,modern?iron:ivory,modern?Metal:Stone,d-.198f);
            }
        }
        if (curtain) relief(0,y+3.154f,width,.291f,.196f,{.471f,.538f,.536f},Metal);
    }

    // At a kilometre a typical sash is about three pixels across at 4K.
    // Retain the floor rhythm, vertical piers and a different glass/stone
    // ratio on each stack, without individual transoms and balcony rails.
    Geo distantTower() {
        bool glassWall=type==Bay::Curtain || type==Bay::BayView;
        bool balconyStack=type==Bay::Recess || type==Bay::Terrace || type==Bay::BayView;
        float w=glassWall ? 9.963f : balconyStack ? 8.451f : 7.54f;
        float h=glassWall ? 2.901f : balconyStack ? 2.381f : 1.962f;
        for (int row=0;row<rows;++row)
            face(0,row*floorPitch+.37f,w,h,.12f,glassWall ? seaGlass : pane,Glass);
        if (!balconyStack && !glassWall)
            face(0,0,1.832f,rows*floorPitch,.21f,type==Bay::Porto?limestone:ivory,Stone);
        return std::move(g);
    }

    Geo build() {
        if (type<=Bay::Plant) ground();
        else for (int j=0;j<rows;++j) {
            float y=j*floorPitch;
            if (type<=Bay::Apricot || type==Bay::Petal) palazzo(j,y);
            else if (type<Bay::Porto) lowRise(j,y);
            else tower(j,y);
        }
        if (type>=Bay::Porto) {
            bool ledge=type==Bay::Terrace || type==Bay::BayView || type==Bay::Recess;
            bool crown=type==Bay::Crown || type==Bay::Lancet;
            if (ledge || crown || type==Bay::Curtain) {
                for (float s : {-1.f,1.f})
                    relief(s*(ledge?4.669f:5.187f),0,ledge?.626f:.263f,rows*floorPitch,
                           ledge?.863f:.427f,type==Bay::Curtain ? limestone : ivory,Stone);
            }
            if (crown) cornice(rows*floorPitch,false);
        }
        if (type==Bay::Loggia || type==Bay::Gewan) {
            for (float s : {-1.f,1.f})
                relief(s*3.097f,0,.311f,rows*floorPitch,.694f,ivory,Stone);
        }
        return std::move(g);
    }
};
} // namespace pearl::districts
