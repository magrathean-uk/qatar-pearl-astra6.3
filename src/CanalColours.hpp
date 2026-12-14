#pragma once
// Private to Districts.cpp. Survey 02, Street 201. The room axes belong to
// the upper elevations, independently of the service doors in the podium.
#include "DistrictsRoofs.hpp"
#include <compare>
#include <span>

namespace pearl::districts::canal {
constexpr Color powder{.536f,.700f,.775f}, sky{.472f,.646f,.749f}, blush{.812f,.684f,.659f},
                lime{.627f,.732f,.525f}, salmon{.749f,.441f,.436f}, apricot{.783f,.453f,.443f};
constexpr Color cream{.989f,.951f,.875f}, enamel{.081f,.109f,.097f};
constexpr float deckLevel=.174f;
enum class Style { Fan, Spaced, Stair, Hood, Corner, Brick, StoneRail, IronRail, Parapet };
struct Part {
    Style style;
    int lights=1;
    bool gallery=false;
    auto operator<=>(const Part&) const = default;
    bool rail() const {return style==Style::StoneRail || style==Style::IronRail || style==Style::Parapet;}
    float span() const {
        if (style==Style::Stair) return 2.82f;
        if (style==Style::Spaced) return 8.12f;
        if (style==Style::Corner) return 9.79f;
        if (rail()) return 6.f;
        if (lights==5) return 8.96f;
        if (lights==3) return 6.22f;
        return lights==2 ? 4.49f : 4.02f;
    }
};

// Use the same socket for the rail and the end of the slab at all LODs.
// The lowest balconies sit over the podium lip. The two three-door canal
// balconies run to full depth even on the lowest course.
inline float reach(Part p,int floor) {
    if (p.style==Style::Fan && p.lights==3) return 2.32f;
    if (!floor) return 1.02f;
    return p.style==Style::Brick ? 2.14f : p.lights==5 ? 2.26f : 1.99f;
}
inline float slabWidth(Part p) {return p.span()-.32f;}

struct Panel : Elevation {
    Part part;
    Panel(Part p,int n,Lod lod) : Elevation(Bay::Pair,n,lod),part(p) {width=p.span();}

    // A fine salmon fillet sits in the shadow of the pale round hood.
    // Share the arc across the fan, front bead and soffit, with separate
    // normals at the two arrises. The stair and corner have glazed heads.
    void fan(float x,float y,float r,float rise,bool glazed) {
        int steps=near?12:far?5:8;
        float lip=glazed?.104f:.139f;
        auto at=[&](int i,float extra,float d) {
            float a=pi*i/steps;
            return Vec3{x-(r+extra)*std::cos(a),y+(rise+extra)*std::sin(a),d};
        };
        auto point=[&](Vec3 v,Color c,Material m=Stucco) {
            return g.vtx(v,{0,0,1},v.x,v.y,c,m);
        };
        Color field=glazed?pane:salmon;
        Material material=glazed?Glass:Stucco;
        uint32_t centre=point({x,y,.082f},field,material);
        for (int i=0;i<=steps;++i) {
            uint32_t a=point(at(i,0,.082f),field,material);
            if (i) g.tri3(centre,a,a-1);
        }
        auto ring=[&](float inner,float outer,float z,Color c) {
            for (int i=0;i<=steps;++i) {
                uint32_t a=point(at(i,inner,z),c);
                point(at(i,outer,z),c);
                if (i) g.quad4(a-2,a,a+1,a-1);
            }
        };
        if (near && !glazed) ring(-.036f,0,.09f,{.878f,.541f,.485f});
        ring(0,lip,.258f,chalk);
        if (far) return;
        for (int i=0;i<steps;++i) {
            g.quad(at(i,0,.08f),at(i+1,0,.08f),at(i+1,0,.258f),at(i,0,.258f),ivory*.83f);
            if (near) g.quad(at(i,lip,.258f),at(i+1,lip,.258f),
                             at(i+1,lip,0),at(i,lip,0),cream);
        }
        if (near && !glazed) {
            relief(x,y+rise-.025f,.134f,lip+.074f,.299f,chalk,Stucco,.194f);
            for (float s:{-1.f,1.f}) face(x+s*(r+.07f),y-.052f,.252f,.101f,.287f,chalk);
        }
    }

    // Deep splayed reveals are visible edge-on from the driving line. The
    // pane is a single dark light behind a thin transom, without a centre bar.
    void light(float x,float y,float w,float h,int room,bool brick,bool stair) {
        float trim=brick?.293f:stair?.108f:.176f;
        float d=brick?.303f:.219f;
        Color stone=brick?cream:chalk;
        if (far) {
            face(x,y-.095f,w+2*trim,h+.204f,.033f,stone);
            glass(x,y,w,h,-1,.057f);
            return;
        }
        face(x,y,w+.028f,h,.024f,enamel,Metal);
        glass(x,y+.056f,w-.119f,h-.109f,room,.048f);
        float a=w*.5f;
        for (float s:{-1.f,1.f}) {
            float bevel=brick?.105f:.048f;
            float left=x+s*a, edge=left+s*bevel, side=left+s*trim;
            Vec3 b{left,y,.02f}, c{edge,y,d}, v{0,h,0};
            if (s<0) std::swap(b,c);
            g.quad(b,c,c+v,b+v,stone*.872f);
            face((edge+side)*.5f,y,trim-bevel,h,d,stone);
            Vec3 l{side,y,0}, r{side,y,d};
            if (s>0) std::swap(l,r);
            g.quad(l,r,r+v,l+v,stone*.953f);
            if (near && !brick && !stair) face(side-s*.022f,y,.045f,h,d+.015f,ivory);
        }
        if (!stair) {
            face(x,y+h*.53f,w-.088f,.063f,.067f,enamel,Metal);
            if (near && room>=0) face(x+w*.4f,y+h*.385f,.035f,.156f,.074f,bronze,Metal);
        }
        // Lintel underside and sill meet the inset glazing plane.
        float edge=a+trim;
        g.quad({x-edge,y+h,0},{x+edge,y+h,0},{x+edge,y+h,d},{x-edge,y+h,d},stone*.78f);
        g.quad({x-edge,y,d},{x+edge,y,d},{x+edge,y,0},{x-edge,y,0},stone);
        if (!stair) face(x,y+h,2*edge,brick?.177f:.124f,d,stone);
        if (brick) g.quad({x-edge,y+h+.177f,d},{x+edge,y+h+.177f,d},
                          {x+edge,y+h+.177f,0},{x-edge,y+h+.177f,0},stone);
        face(x,y-.089f,2*edge,.089f,d,stone);
    }

    // Stepped hoods above the rose windows. The top floor has triangular
    // pediments, the next one down has segmental mouldings.
    void hood(float x,float y,int row) {
        float w=part.lights==5?1.549f:1.693f;
        relief(x,y,w,.104f,.307f,ivory);
        if (far) return;
        if (near) relief(x,y+.081f,w+.102f,.055f,.371f,chalk,Stucco,.164f);
        if (row+2<rows || rows<4) return;
        bool top=row+1==rows;
        int n=top?2:6;
        auto point=[&](int k,float h,float d) {
            float t=2.f*k/n-1.f;
            return Vec3{x+.852f*t,y+.119f+h+(top?.294f:.211f)*(1-t*t),d};
        };
        for (int k=0;k<n;++k) {
            Vec3 a=point(k,0,.362f), b=point(k+1,0,.362f);
            g.quad(a,b,point(k+1,.092f,.362f),point(k,.092f,.362f),chalk);
            g.quad(point(k,0,0),point(k+1,0,0),b,a,ivory*.84f);
            if (near) g.quad(point(k,.092f,.362f),point(k+1,.092f,.362f),
                              point(k+1,.092f,0),point(k,.092f,0),ivory);
        }
    }

    void slab(float y,int row) {
        float d=reach(part,row), w=slabWidth(part);
        // Keep the underside and both cheeks in the distant silhouette.
        float a=w*.5f;
        g.box({0,y-.124f,d*.5f-.004f},{w,.248f,d+.008f},ivory);
        if (far) return;
        relief(0,y-.094f,w+.08f,.091f,d+.047f,chalk);
        if (near) relief(0,y-.206f,w+.041f,.049f,d+.023f,cream);
        int legs=part.lights+1;
        for (int k=0;k<legs;++k) {
            float x=(2.f*k/(legs-1)-1.f)*(a-.256f);
            // Short, sloping support cut back from the nosing. The lowest
            // brackets return into the podium band above the pavement.
            float b=y-.247f, depth=d*.79f, drop=row?.352f:.201f;
            Vec3 l{x-.103f,b-drop,0}, r{x-.103f,b-.076f,depth}, step{.206f,0,0};
            g.quad(l,l+step,r+step,r,ivory*.85f);
            g.quad(l,r,{r.x,b,depth},{l.x,b,0},cream);
            g.quad(r+step,l+step,{l.x+.206f,b,0},{r.x+.206f,b,depth},cream);
            g.quad(r,r+step,{r.x+.206f,b,depth},{r.x,b,depth},ivory);
        }
    }

    void railRun(Vec3 a,Vec3 b,bool dark) {
        Vec3 u=unit(b-a), v{0,1,0};
        Color c=dark?iron:chalk;
        Material m=dark?Metal:Stucco;
        g.beam(a+v*.875f,b+v*.875f,dark?.055f:.21f,dark?.052f:.119f,c,m);
        if (near) g.beam(a+v*.083f,b+v*.083f,dark?.041f:.188f,dark?.042f:.17f,c,m);
        else {
            Vec3 lift=v*(dark?.046f:.17f);
            Vec3 offset=cross(u,v)*(dark?.021f:.094f)+v*(dark?.061f:0.f);
            g.quad(a+offset,b+offset,b+offset+lift,a+offset+lift,c,m);
        }
        bool piers=!dark && b.x>a.x;
        int n=piers?21:std::max(2,int(std::round(length(b-a)/(dark?.218f:.284f))));
        for (int i=1;i<n;++i) {
            Vec3 p=a+(b-a)*(float(i)/n);
            if (piers && i%7==0) continue;
            if (!dark && near) {
                g.lathe(p,v,{{.095f,.14f},{.065f,.239f},{.106f,.37f},{.055f,.596f},
                             {.052f,.703f},{.096f,.779f},{.092f,.835f}},chalk,Stucco,6,false,62);
            } else if (dark && near) {
                g.beam(p+v*.071f,p+v*.89f,.024f,.026f,c,m);
            } else if (dark) {
                Vec3 w=u*.019f;
                g.quad(p-w,p+w,p+w+v*.87f,p-w+v*.87f,c,m);
            } else {
                // Keep the stone waist and shoulder beyond the first cut.
                Vec3 foot=p+v*.144f, shoulder=p+v*.358f, head=p+v*.831f;
                Vec3 w=u*.093f;
                g.quad(foot-w*.69f,foot+w*.69f,shoulder+w,shoulder-w,c,m);
                g.quad(shoulder-w,shoulder+w,head+w*.54f,head-w*.54f,c,m);
            }
        }
    }

    void railings() {
        // Local origin at the front rail. Both cheeks return into the wall.
        bool dark=part.style==Style::IronRail, straight=part.style==Style::Parapet;
        float x=width*.5f-.126f;
        float end=straight?width*.5f:x;
        railRun({-end,0,0},{end,0,0},dark);
        for (float s:{-1.f,1.f}) {
            float a=dark?.062f:.218f;
            g.box({x*s,.46f,0},{a,.92f,a},dark?iron:chalk,dark?Metal:Stucco);
            if (!straight) {
                Vec3 a{x*s,0,-1.837f},b{x*s,0,0};
                if (s>0) std::swap(a,b);
                railRun(a,b,dark);
            }
        }
        if (!dark) for (float s:{-1.f,1.f})
            g.box({s*end/3,.461f,0},{.184f,.881f,.202f},ivory);
    }

    Geo build() {
        auto style=part.style;
        if (part.rail()) {
            railings();
            return std::move(g);
        }
        bool stair=style==Style::Stair, brick=style==Style::Brick;
        bool blue=style==Style::Fan || style==Style::Spaced;
        float spacing=style==Style::Spaced?4.05f:stair?.791f:style==Style::Corner?6.09f:
                      part.lights==5?1.69f:1.817f;
        relief(0,.002f,width,.086f,.413f,chalk);
        for (int row=0;row<rows;++row) {
            float y=row*floorPitch;
            bool top=row+1==rows;
            if (stair && top) break;
            if (row && !brick && !stair && (!blue || top)) {
                float h=blue || top?.139f:.231f;
                relief(0,y-.085f,width,h,blue?.305f:.383f,ivory);
                if (!far) face(0,y+h-.106f,width,.059f,.409f,chalk);
            }
            for (int i=0;i<part.lights;++i) {
                bool corner=style==Style::Corner && !i;
                float x=spacing*(i-(part.lights-1)*.5f);
                if (style==Style::Corner) x-=.721f;
                bool fanlight=blue && !top;
                float base=y+(stair?2.003f:part.gallery?.198f:.267f);
                float h=stair?1.947f:fanlight?2.059f:corner?1.995f:blue?2.257f:brick?2.241f:2.29f;
                float w=stair?.469f:brick?.963f:corner?1.107f:blue?1.041f:.912f;
                if (brick && i) {
                    // Connected cream casing around each pair or triple.
                    float gap=spacing-w-2*.293f;
                    face(x-spacing*.5f,base-.089f,gap,h+.266f,far?.033f:.303f,cream);
                }
                constexpr int rooms[]{0,-1,1,-1,0,1,-1,1,-1,0,-1};
                int room=stair?-1:rooms[(i+row*7+int(style)+part.lights+int(part.gallery))%11];
                light(x,base,w,h,room,brick,stair);
                if (fanlight || stair || corner) {
                    fan(x,base+h+(stair?0:.11f),w*.5f,stair?.282f:.583f,stair || corner);
                } else if (!blue && !brick) hood(x,base+h+.119f,row);
                if (!part.gallery && !brick && !stair) {
                    // The close pairs at the canal turn share one long sill.
                    bool pair=style==Style::Fan && part.lights==2;
                    if (pair && i) continue;
                    float centre=pair?0:x, sill=w+.478f+(pair?spacing:0);
                    relief(centre,base-.145f,sill,.111f,.349f,cream);
                    if (near) relief(centre,base-.076f,sill+.054f,.059f,.399f,chalk);
                }
            }
            if (stair) relief(0,y+1.864f,1.67f,.146f,.326f,chalk);
            if (part.gallery) slab(y+deckLevel,row);
            else if (brick) {
                float w=part.lights==1?1.823f:3.629f;
                relief(0,y+.077f,w,.132f,.386f,cream);
                if (!far && row) {
                    int n=part.lights*3+1;
                    for (int i=0;i<n;++i) {
                        float x=w*((i+.5f)/n-.5f);
                        g.box({x,y+.002f,.15f},{.139f,.16f,.305f},ivory);
                    }
                }
            }
        }
        return std::move(g);
    }
};

enum class Front { None, Carnaval, Canal, Gondola, Terrace, Side, Back, Upper, Red, Blank };
enum class Finish { Yellow, Sky, Powder, Pear, Rose, Red };
struct BayFit {
    float end;
    Part part;
    Finish finish;
    bool planter=false;
};

// Along-wall pixels at the breaks between groups, read from the top halves
// of streetFront20. Fit between the visible ends, not the blurred gallery
// noses. The map's porch line, storey datums and terrace joint stay fixed.
struct Layout {
    float start;
    std::span<const BayFit> bays;
};
inline Layout layout(Front front) {
    using enum Style;
    using enum Finish;
    static constexpr BayFit carnaval[]{
        {229,{Hood,3,true},Yellow},{312,{Hood},Yellow},{420,{Hood,2,true},Yellow},
        {588,{Spaced,2},Sky},{694,{Fan,2,true},Sky},{892,{Spaced,2},Sky},
        {1075,{Spaced,2},Sky},{1181,{Fan,2,true},Sky,true},{1278,{Fan},Sky},
        {1377,{Fan},Sky},{1443,{Stair,2},Sky},{1601,{Fan,3},Sky},
        {1751,{Fan,3,true},Sky,true},{1994,{Corner,2},Pear}};
    static constexpr BayFit canal[]{
        {501,{Spaced,2},Powder},{668,{Fan,3,true},Powder},{773,{Fan},Powder},
        {872,{Fan},Powder},{963,{Fan},Powder},{1126,{Fan,3,true},Powder,true}};
    static constexpr BayFit gondola[]{
        {266,{Fan,2},Powder},{395,{Fan,2,true},Powder},{510,{Fan,2},Powder},
        {662,{Fan,3,true},Powder,true},{748,{Hood},Rose},{838,{Hood},Rose},
        {954,{Hood,2,true},Rose},{1042,{Hood},Rose},{1136,{Hood},Rose},
        {1243,{Hood},Rose},{1378,{Hood},Rose}};
    // A single five-door loggia on the low wing. The two unobserved
    // returns use equal divisions of the surveyed courtyard edges.
    static constexpr BayFit terrace[]{{1,{Hood,5,true},Rose}};
    static constexpr BayFit side[]{{1,{Hood,3,true},Rose},{2,{Hood,2},Rose},{3,{Hood,3,true},Rose}};
    static constexpr BayFit back[]{{1,{Hood,2},Rose},{2,{Hood,2},Rose}};
    static constexpr BayFit upper[]{{1,{Hood,2},Rose},{2,{Hood,2},Rose},{3,{Hood,2},Rose}};
    static constexpr BayFit red[]{
        {260,{Brick,2},Red},{420,{Brick,3,true},Red},{510,{Brick},Red},{615,{Brick,2},Red},
        {760,{Brick,3,true},Red,true},{877,{Brick,2},Red},{963,{Brick},Red},{1074,{Brick,2,true},Red}};
    static constexpr BayFit blank[]{{1,{Brick,0},Red}};
    switch (front) {
        case Front::Carnaval:return {80,carnaval};
        case Front::Canal:   return {360,canal};
        case Front::Gondola: return {135,gondola};
        case Front::Terrace: return {0,terrace};
        case Front::Side:    return {0,side};
        case Front::Back:    return {0,back};
        case Front::Upper:   return {0,upper};
        case Front::Red:     return {165,red};
        case Front::Blank:   return {0,blank};
        default:             return {};
    }
}

// One continuous swept soffit per colour run, with a common moulding
// position at each join. The roof lip stays on the shell at every distance.
inline void eave(Geo& shell,Geo& detail,Vec3 a,Vec3 b,Vec3 left,Vec3 right,
                 Finish paint,bool terrace) {
    Vec3 axis=unit(b-a), up{0,1,0}, out=cross(axis,up);
    bool red=paint==Finish::Red, panel=paint==Finish::Pear || paint==Finish::Rose;
    float low=red?-.697f:panel?-.19f:-.32f;
    Vec3 start=a+up*low,end=b+up*low;
    bool capLeft=length(left-out)<.001f,capRight=length(right-out)<.001f;
    auto to=[&](float d,float h,Color c,Material material=Stucco) {
        Vec3 p=a+left*d+up*h,q=b+right*d+up*h;
        shell.quad(start,end,q,p,c,material);
        // Close square stops at changes of profile. Mitred returns share
        // the actual edge, so they need no cap across the soffit.
        if (h>low) {
            if (capLeft) {
                shell.tri(a+up*low,start,p,ivory);
                if (d>0) shell.tri(a+up*low,p,a+up*h,ivory);
            }
            if (capRight) {
                shell.tri(b+up*low,q,end,ivory);
                if (d>0) shell.tri(b+up*low,b+up*h,q,ivory);
            }
        }
        low=h;
        start=p; end=q;
    };
    if (red) {
        to(.235f,low,ivory); to(.318f,-.566f,chalk); to(.532f,-.566f,cream);
        to(1.016f,-.178f,ivory); to(1.154f,-.178f,chalk); to(1.154f,-.04f,cream);
        to(1.258f,.036f,chalk); to(1.258f,.147f,ivory);
        to(1.267f,.222f,clay,Tile); to(0,.247f,clay,Tile);
    } else if (panel) {
        float h=terrace?.052f:.789f;
        to(.273f,low,cream); to(.497f,-.13f,ivory); to(.695f,-.13f,chalk);
        to(.695f,.031f,ivory); to(.34f,.031f,chalk);
        if (!terrace) {
            to(.34f,h-.117f,cream); to(.416f,h-.117f,ivory);
            to(.416f,h,chalk);
        }
        to(0,h,ivory);
    } else {
        to(.211f,low,ivory); to(.874f,-.257f,ivory); to(.874f,-.119f,cream);
        to(.962f,-.08f,chalk); to(.962f,.107f,chalk);
        to(.992f,.161f,umber,Tile); to(0,.233f,clay,Tile);
    }
    shell.quad(b,a,start,end,ivory);
    float run=length(b-a);
    if (panel && !terrace) {
        int count=std::max(1,int(std::round(run/3.74f)));
        for (int k=0;k<count;++k) {
            Vec3 p=a+axis*(run*(k+.5f)/count);
            detail.box(p+up*.424f+out*.324f,{.488f,.79f,.239f},chalk,Stucco,std::atan2(axis.z,axis.x));
        }
    }
}

// One reusable course of curved modillions underneath the overhang.
// The long runs can extend across several ground bays.
constexpr float courseLength=13.5f;
inline Geo dentils() {
    Geo g;
    constexpr Vec3 side{.092f,0,0};
    for (int k=0;k<27;++k) {
        float x=(k-13)*.5f;
        Vec3 curve[]{{x,-.795f,0},{x,-.795f,.209f},{x,-.704f,.322f},{x,-.509f,.439f},
                     {x,-.411f,.59f},{x,-.389f,.771f},{x,-.253f,.771f}};
        for (int i=0;i<6;++i)
            g.quad(curve[i]-side,curve[i]+side,curve[i+1]+side,curve[i+1]-side,i==5?chalk:cream);
        for (float sign:{-1.f,1.f}) {
            Vec3 d=side*sign,n{sign,0,0};
            uint32_t root=g.vtx(Vec3{x,-.304f,0}+d,n,0,-.304f,ivory,Stucco);
            for (Vec3 p:curve) {
                auto j=g.vtx(p+d,n,p.z,p.y,ivory,Stucco);
                if (j>root+1) {
                    if (sign<0) g.tri3(root,j-1,j);
                    else g.tri3(root,j,j-1);
                }
            }
        }
    }
    return g;
}
} // namespace pearl::districts::canal
