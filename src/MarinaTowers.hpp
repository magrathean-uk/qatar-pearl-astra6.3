#pragma once
// Private to Districts.cpp. The local frontage looks along +z towards the marina.
#include "DistrictsRoofs.hpp"

namespace pearl::districts::marina {

enum class Crest { Lantern, Hip, Lookout, Twin, Gable, Battlement, Dome };
struct Residence {
    int64_t id;
    Crest crest;
    Color tint;
};
constexpr Color roseSand{.91f,.755f,.671f}, honey{.988f,.873f,.748f}, shell{.99f,.965f,.91f},
                earth{.885f,.633f,.548f}, biscuit{.948f,.816f,.702f};
// Clockwise from the harbour mouth. Keep assignments independent of extraction
// order and leave unnamed apartments and the waterfront townhouses alone.
constexpr Residence residences[]{
    {14065630,Crest::Lantern,roseSand}, {155286881,Crest::Hip,honey},
    {155286885,Crest::Lookout,roseSand}, {496237254,Crest::Hip,honey},
    {202776019,Crest::Lookout,roseSand}, {496237255,Crest::Twin,shell},
    {489871443,Crest::Gable,biscuit}, {548166244,Crest::Lantern,roseSand},
    {548166243,Crest::Twin,shell}, {324810764,Crest::Battlement,earth},
    {548166245,Crest::Lookout,roseSand}, {548166246,Crest::Lantern,roseSand},
    {548166247,Crest::Hip,honey}, {548166248,Crest::Lookout,roseSand},
    {548166255,Crest::Hip,honey}, {548166256,Crest::Lantern,biscuit},
    {548166254,Crest::Battlement,earth}, {548166253,Crest::Lantern,roseSand},
    {548166252,Crest::Hip,honey}, {548166251,Crest::Dome,shell},
    {548166250,Crest::Battlement,earth}, {548166257,Crest::Lookout,biscuit},
    {548166260,Crest::Hip,honey}, {548166261,Crest::Lantern,roseSand},
    {548166262,Crest::Twin,shell}, {548166263,Crest::Gable,biscuit},
    {548166264,Crest::Lookout,roseSand}, {548166265,Crest::Hip,honey},
    {548166266,Crest::Lantern,biscuit}, {548166239,Crest::Twin,shell},
    {1053404362,Crest::Dome,honey}
};
inline const Residence* find(int64_t id) {
    for (const auto& r:residences) if (r.id==id) return &r;
    return nullptr;
}

constexpr float height(Crest c) {
    switch (c) {
        case Crest::Lantern: return 13.2f;
        case Crest::Hip: return 6.5f;
        case Crest::Lookout: return 10.8f;
        case Crest::Twin: return 5.9f;
        case Crest::Gable: return 8.3f;
        case Crest::Battlement: return 9.8f;
        case Crest::Dome: return 11.6f;
    }
    return 0;
}

enum class Stack { Entrance, Light, Pair, Three, LeftWing, RightWing, Terrace, Balustrade,
                   Arcade, DoubleArch, Salon, Frieze, Pavilion };
constexpr Color ashlar{.935f,.908f,.859f}, reveal{.65f,.587f,.528f}, shadow{.207f,.225f,.227f};
constexpr float module=10.f;

// Grid in ten-metre bays. The surveyed shell behind the openings is in shade.
// Masonry occupies the spaces between lights, never a sheet just behind the
// panes. A dark recess and a continuous nosing survive the last LOD change.
struct Panel : Elevation {
    Stack kind;
    bool distant, waterside;
    float high;

    Panel(Stack k,int n,Lod l,bool last=false,bool quay=false)
        : Elevation(Bay::Porto,n,l),kind(k),distant(last),waterside(quay),high(n*floorPitch) {}

    void pier(float x,float w,float z,Color c=ashlar) {
        float a=x-w*.5f, b=x+w*.5f;
        face(x,0,w,high,z,c,Stone);
        if (distant) return;
        g.quad({a,0,0},{a,0,z},{a,high,z},{a,high,0},c*.79f,Stone);
        g.quad({b,0,z},{b,0,0},{b,high,0},{b,high,z},c*.79f,Stone);
    }

    // A floor slab seen from the basin exposes its soffit. The front edge and
    // upper rail remain separate even when the balusters become subpixel.
    void course(float y,float w,float h,float z,Color c,float back=0) {
        face(0,y,w,h,z,c,Stone);
        if (distant) return;
        float a=-.5f*w,b=-a;
        g.quad({a,y,back},{b,y,back},{b,y,z},{a,y,z},c*.69f,Stone);
        if (!far) g.quad({a,y+h,z},{b,y+h,z},{b,y+h,back},{a,y+h,back},c,Stone);
    }

    void windows(int count) {
        // On the wings a line of small punched lights runs down the inner
        // edge, beside the balcony. Keep it on the correct side of the bay.
        bool wing=kind==Stack::LeftWing || kind==Stack::RightWing;
        float step=module/count, cursor=-5;
        for (int j=0;j<count;++j) {
            bool slit=wing && j==int(kind==Stack::LeftWing);
            float x=wing ? (slit?3.31f:1.03f)*(j?1:-1) : (j-(count-1)*.5f)*step;
            float w=slit?1.02f:wing || count==1?3.13f:count==2?2.15f:1.68f;
            // Tower 3 has a paired central light between two narrow reveals.
            if (waterside && count==3) w=j==1?2.68f:1.13f;
            float sill=slit?1.14f:.52f, lintel=slit?2.16f:2.84f;
            float left=x-w*.5f;
            pier((cursor+left)*.5f,left-cursor,.91f);
            cursor=x+w*.5f;
            // A strip of glass behind separate stone spandrels saves a quad
            // per light at range, without changing the opening or reveal.
            if (far) {
                if (waterside && !slit) {
                    face(x,0,w,high,.61f,{.394f,.490f,.468f},Glass);
                    if (w>2 && !distant) face(x,0,.186f,high,.725f,reveal,Metal);
                } else glass(x,0,w,high,-1,.61f);
            }
            face(x,0,w,sill,.91f,ashlar,Stone);
            for (int i=0;i<rows;++i) {
                float y=i*floorPitch;
                face(x,y+lintel,w,floorPitch-lintel+(i+1==rows?0:sill),.91f,ashlar,Stone);
                if (far) {
                    if (waterside && !distant && !slit) {
                        face(x,y+.389f,w+.31f,.151f,1.05f,ashlar,Stone);
                        face(x,y+lintel-.139f,w,.143f,.74f,shadow,Stone);
                    }
                    continue;
                }
                if (slit) {
                    glass(x,y+sill,w,lintel-sill,-1,.61f);
                    continue;
                }
                glass(x,y+.52f,w,2.32f,(i+j)%4==0?1:-1,.61f);
                face(x,y+.52f,.091f,2.32f,.67f,bronze,Metal);
                if (near) {
                    relief(x,y+2.24f,w,.069f,.695f,bronze,Metal,.616f);
                    relief(x,y+2.77f,w+.35f,.154f,1.06f,limestone,Stone,.613f);
                    relief(x,y+.382f,w+.36f,.143f,1.1f,ivory,Stone,.61f);
                } else face(x,y+.44f,w+.29f,.142f,1.02f,ivory,Stone);
            }
        }
        pier((cursor+5)*.5f,5-cursor,.91f);
    }

    void gallery(bool turned) {
        float span=turned?7.66f:8.71f;
        float side=(module-span)*.5f;
        for (float s:{-1.f,1.f}) {
            pier(s*(5-side*.5f),side,1.47f);
            if (!distant) face(s*(span*.5f+.095f),0,.19f,high,1.515f,ivory,Stone);
        }
        if (far) {
            face(0,0,span,high,.18f,waterside?Color{.325f,.445f,.418f}:pane,Glass);
            if (!distant && waterside) {
                for (int k=-2;k<=2;++k)
                    face(k*span/6,0,.129f,high,.32f,k%2?bronze:reveal,Metal);
            } else if (!distant) face(0,0,.153f,high,.32f,bronze,Metal);
        }
        for (int i=0;i<rows;++i) {
            float y=i*floorPitch;
            if (!far) {
                for (int j=-1;j<=1;++j) {
                    float x=span*j/3;
                    glass(x,y+.17f,span/3-.104f,3.08f,(i+j+4)%3==0?0:-1,.17f);
                    face(x,y+.2f,.068f,3.f,.24f,iron,Metal);
                    if (near) face(x,y+2.55f,span/3,.085f,.25f,bronze,Metal);
                }
                face(0,y+3.22f,span,.23f,.27f,reveal,Stone);
            }
            course(y,span+.24f,turned?.47f:waterside?.436f:.354f,1.68f,ivory);
            float rail=turned?1.26f:1.185f;
            if (distant) {
                face(0,y+rail-.12f,span,.24f,1.53f,ivory,Stone);
                continue;
            }
            face(0,y+rail-.12f,span+.08f,.245f,1.59f,ivory,Stone);
            if (turned) face(0,y+.46f,span,.21f,1.53f,ashlar,Stone);
            if (waterside) {
                // Retain the shadow of the slab and the rhythm of the stone
                // balustrade when the near model's individual posts disappear.
                face(0,y+floorPitch-.37f,span,.37f,.42f,shadow,Stone);
                if (far) {
                    int n=turned?8:5;
                    for (int k=1;k<n;++k)
                        face(span*(float(k)/n-.5f),y+.42f,turned?.192f:.13f,rail-.42f,1.51f,
                             turned?ashlar:reveal,turned?Stone:Metal);
                }
            }
            if (far) continue;
            relief(0,y+rail+.09f,span+.16f,.064f,1.64f,bronze,Metal,1.46f);
            int n=near?22:turned?10:6;
            for (int k=1;k<n;++k) {
                float x=span*(float(k)/n-.5f);
                float post=turned?.142f:k%(near?5:3)==0?.099f:.046f;
                if (near) g.box({x,y+.75f,1.514f},{post,.91f,.124f},
                                turned?ivory:bronze,turned?Stone:Metal);
                else face(x,y+.34f,post,.8f,1.51f,turned?ashlar:iron,turned?Stone:Metal);
            }
            face(0,y+.21f,span+.22f,.058f,1.693f,reveal,Stone);
        }
    }

    // Between the large corner fanlights the penthouse has a deep square
    // porch and flat, panelled spandrels with slots below the upper moulding.
    void attic() {
        if (kind==Stack::Frieze) {
            if (waterside) {
                // Deep paired side lights either side of the central porch.
                for (float s:{-1.f,1.f}) {
                    pier(s*3.58f,2.84f,.97f);
                    face(s*1.17f,2.27f,1.98f,3.54f,.56f,pane,Glass);
                }
                pier(0,.36f,.97f);
                course(0,module,2.27f,1.01f,ashlar);
                course(5.81f,module,high-5.81f,1.01f,ashlar);
                course(2.09f,5.17f,.29f,1.37f,ivory,.56f);
                if (!distant) face(0,4.55f,4.33f,.173f,.67f,reveal,Metal);
            } else {
                relief(0,0,module,high,.97f,ashlar,Stone);
                face(0,2.18f,7.76f,3.79f,1.03f,ashlar*.91f,Stone);
            }
            for (float s:{-1.f,1.f}) {
                face(s*2.03f,.8f,3.12f,.85f,1.24f,shadow,Metal);
                if (!distant) relief(s*4.49f,0,.54f,high,1.42f,ivory,Stone,.93f);
                if (!far) for (int k=0;k<3;++k)
                    face(s*2.03f,.89f+.24f*k,3.19f,.078f,1.29f,limestone,Metal);
            }
        } else {
            face(0,.27f,9.4f,high-.68f,.29f,pane,Glass);
            for (float x:{-4.43f,0.f,4.43f}) pier(x,x==0?.86f:1.14f,1.69f);
            course(0,module,1.32f,1.73f,ashlar);
            course(high-1.47f,module,1.47f,1.76f,ashlar);
            if (!distant) {
                course(1.89f,module,.21f,1.78f,ivory,1.48f);
                for (float s:{-1.f,1.f}) {
                    face(s*2.14f,1.29f,.14f,4.36f,.41f,bronze,Metal);
                    relief(s*4.43f,high-1.75f,1.41f,.36f,1.89f,ivory,Stone,1.46f);
                }
            }
        }
        course(.13f,module,.38f,1.76f,ivory);
    }

    // The tall centre arcade crosses several floors. A single set of jambs
    // stands in front of the gallery rails. Salon windows span both attic rows.
    void arcade() {
        bool door=kind==Stack::Entrance, salon=kind==Stack::Salon;
        int count=door || salon?1:kind==Stack::Arcade?3:2;
        float step=module/count, gap=step*(door?.73f:salon?.579f:.77f);
        float front=door?1.f:1.58f;
        float rise=door?1.07f:salon?1.58f:1.18f;
        float spring=high-rise-(salon?.81f:.41f);
        if (door || salon) {
            for (int j=0;j<count;++j) {
                float x=(j-(count-1)*.5f)*step;
                glass(x,.13f,step-.18f,high-.28f,door?2:-1,.139f);
                face(x,.12f,.124f,high-.38f,.26f,bronze,Metal);
                if (!far || (salon && !distant)) {
                    face(x,spring-.1f,step-.18f,.112f,.274f,bronze,Metal);
                    for (float s:{-1.f,1.f})
                        face(x+s*gap*.27f,.14f,.079f,spring-.14f,.272f,iron,Metal);
                }
                if (waterside && salon && !distant)
                    face(x,2.62f,gap,.18f,.31f,reveal,Metal);
            }
        } else {
            face(0,0,module,high,.15f,pane,Glass);
            if (waterside && !distant) for (int j=0;j<count;++j)
                face((j-(count-1)*.5f)*step,0,.11f,high,.27f,bronze,Metal);
            for (int j=0;j<rows;++j) {
                float y=j*floorPitch;
                course(y,module-.32f,waterside?.445f:.29f,1.17f,limestone);
                if (j+1<rows) face(0,y+1.f,module-.32f,waterside?.26f:.17f,1.14f,ivory,Stone);
                if (waterside && !distant)
                    face(0,y+floorPitch-.34f,module-.32f,.34f,.44f,shadow,Stone);
            }
        }
        if (!far) {
            g.arcade({-5,0,front*.56f},{5,0,front*.56f},count,step-gap,high,spring,
                     front*.88f,ashlar,Stone,ArchShape::Round,near?12:7,rise);
        } else {
            for (int j=0;j<=count;++j) {
                float edge=j==0?.25f:j==count?-.25f:0;
                pier(-5+j*step+edge*(step-gap),(step-gap)*(edge?.5f:1),front);
            }
            // Model the negative space of the arches in the long views too.
            auto arc=Geo::archCurve(gap*.5f,rise,ArchShape::Round,distant?3:door?4:5);
            for (int j=0;j<count;++j) {
                float x=(j-(count-1)*.5f)*step;
                for (size_t k=1;k<arc.size();++k) {
                    Vec3 a{x+arc[k-1].x,spring+arc[k-1].y,front}, b{x+arc[k].x,spring+arc[k].y,front};
                    g.quad(a,b,{b.x,high,front},{a.x,high,front},ashlar,Stone);
                    if (!distant && !door) g.quad(a,a-Vec3{0,0,.65f},b-Vec3{0,0,.65f},b,limestone*.78f,Stone);
                }
            }
        }
        if (!distant) for (int j=0;j<=count;++j) {
            float w=step-gap, x=-5+j*step;
            if (j==0 || j==count) {w*=.5f; x+=(j==0?1:-1)*w*.5f;}
            face(x,spring-.16f,w+.19f,.22f,front+.048f,ivory,Stone);
            if (!far) relief(x,.09f,w+.12f,.23f,front+.06f,ivory,Stone,front-.13f);
        }
        if (salon) {
            course(0,module,1.32f,1.63f,ashlar);
            course(1.24f,6.81f,.23f,1.82f,ivory,1.4f);
        }
    }

    Geo build() {
        switch (kind) {
            case Stack::Light: windows(1); break;
            case Stack::LeftWing: case Stack::RightWing: case Stack::Pair: windows(2); break;
            case Stack::Three: windows(3); break;
            case Stack::Terrace: gallery(false); break;
            case Stack::Balustrade: gallery(true); break;
            case Stack::Pavilion: case Stack::Frieze: attic(); break;
            default: arcade(); break;
        }
        return std::move(g);
    }
};

// Forty-metre square plan scaled to the actual attic, with a fixed vertical
// datum. Closer versions add mouldings, capitals and clerestory glazing.
inline Geo crown(Crest kind,bool detail) {
    Geo g;
    const float h=height(kind);
    auto box=[&](float x,float z,float y,float w,float d,float tall,Color c,Material m=Stone) {
        g.box({x,y+.5f*tall,z},{w,tall,d},c,m);
    };
    auto tile=[&](float x,float z,float y,float w,float d,float rise) {
        Ring edges=rectangle(w*.5f,d*.5f);
        for (Vec3& v:edges) v+=Vec3{x,0,z};
        hip(g,edges,y,rise,umber);
    };
    auto hood=[&](float x,float z,float y,float w,float d) {
        box(x,z,y-.61f,w,d,.61f,ivory);
        if (detail) {
            box(x,z,y-.825f,w-.33f,d-.33f,.22f,reveal);
            box(x,z,y-.27f,w+.28f,d+.28f,.19f,chalk);
        }
    };

    if (kind==Crest::Hip || kind==Crest::Twin) {
        if (kind==Crest::Hip) {
            // A broad, level ridge stays visible from the water, where the
            // apex of a full-width pyramid would disappear behind the eave.
            Ring rim=rectangle(20,20), ridge=rectangle(8.7f,7.4f);
            for (int i=0;i<4;++i) {
                int j=(i+1)%4;
                g.quad(rim[i],rim[j],ridge[j]+up*h,ridge[i]+up*h,umber,Tile);
            }
            roofSlab(g,ridge,h,umber,Tile);
            // Short cross hips standing clear of the main sloping plane.
            for (float s:{-1.f,1.f}) {
                box(0,s*15.1f,0,12,9.5f,1.04f,ashlar);
                hood(0,s*15.1f,1.48f,13.1f,9.8f);
                tile(0,s*15.1f,1.48f,13.1f,9.8f,1.73f);
                for (float t:{-1.f,1.f}) {
                    box(t*15.24f,s*14.57f,0,6.86f,7.01f,1.95f,ashlar);
                    tile(t*15.24f,s*14.57f,1.95f,7.57f,7.81f,1.64f);
                }
            }
        } else {
            for (float s:{-1.f,1.f}) {
                box(s*10.32f,0,0,17.68f,37,2.39f,ashlar);
                hood(s*10.32f,0,2.85f,18.82f,38.85f);
                tile(s*10.32f,0,2.85f,18.82f,38.85f,h-2.85f);
            }
            box(0,0,0,3,32,1.25f,reveal);
        }
        return g;
    }
    if (kind==Crest::Battlement) {
        // Corner turrets with paired merlons above a scalloped central screen.
        box(0,0,0,37,37,5.74f,ashlar);
        for (int j=0;j<4;++j) {
            const float yaw=j*pi*.5f;
            const auto start=g.mark();
            for (int k=-2;k<=2;++k) {
                float x=k*4.25f;
                g.quad({x-1.63f,.22f,18.61f},{x+1.63f,.22f,18.61f},
                       {x+1.63f,5.48f,18.61f},{x-1.63f,5.48f,18.61f},shadow,Glass);
            }
            g.arcade({-10.625f,0,19.24f},{10.625f,0,19.24f},5,.996f,6.52f,3.48f,1.1f,
                     ashlar,Stone,ArchShape::Pointed,detail?8:4,2.41f);
            box(0,19.18f,6.42f,21.46f,1.4f,.41f,limestone);
            for (float x:{-8.5f,0.f,8.5f}) box(x,19.16f,6.82f,.77f,1.17f,1.06f,ashlar);
            box(14.95f,14.95f,0,8.58f,8.58f,7.79f,ashlar);
            hood(14.95f,14.95f,8.24f,9.11f,9.11f);
            for (float x:{11.61f,18.29f}) for (float z:{11.61f,18.29f})
                box(x,z,8.24f,1.19f,1.19f,h-8.24f,ivory);
            g.transform(start,{},yaw);
        }
        return g;
    }

    // Recessed roof pavilion. The main vertical accent sits at the front
    // parapet, so it is visible above the cornice from below across the bay.
    box(0,-1,0,19.44f,22.08f,3.12f,ashlar);
    hood(0,-1,3.69f,21.09f,23.54f);
    if (detail) for (int j=0;j<4;++j) {
        auto start=g.mark();
        float z=j%2?9.8f:11.12f;
        for (int k=-2;k<=2;++k) box(k*3.32f,z,.5f,2.15f,.18f,2.02f,pane,Glass);
        g.transform(start,{0,0,-1},j*pi*.5f);
    }
    if (kind==Crest::Dome) {
        g.tube(up*3.69f,up*5.22f,8.36f,ivory,Stone,16);
        g.dome(up*5.22f,{8.06f,h-5.22f,8.06f},chalk,Stone,detail?24:12,detail?7:4);
        for (float s:{-1.f,1.f}) for (float t:{-1.f,1.f}) {
            box(s*15,t*15,0,6.1f,6.1f,2.7f,ashlar);
            g.dome({s*15,2.7f,t*15},{3,2.54f,3},ivory,Stone,10,3);
        }
    } else if (kind==Crest::Lantern) {
        tile(0,-1,3.69f,21.09f,23.54f,1.92f);
        constexpr float z=15.93f;
        box(0,z,0,6.23f,6.6f,4.88f,ashlar);
        hood(0,z,5.17f,7.05f,7.16f);
        for (int j=0;j<8;++j) {
            Vec3 base=Vec3{0,5.17f,z}+right(j*pi*.25f)*2.76f;
            g.tube(base,base+up*4.16f,.263f,ivory,Stone,detail?8:4);
            if (detail) g.tube(base+up*3.67f,base+up*4.16f,.411f,ivory,Stone,8);
        }
        g.tube({0,9.31f,z},{0,9.72f,z},3.62f,ivory,Stone,12);
        g.dome({0,9.72f,z},{3.25f,2.17f,3.25f},umber,Metal,detail?20:10,4);
        g.cone({0,11.78f,z},{0,h,z},.155f,.031f,bronze,Metal,6);
    } else if (kind==Crest::Gable) {
        for (float s:{-1.f,1.f}) {
            box(0,s*15.45f,0,13.75f,8.14f,5.21f,ashlar);
            hood(0,s*15.45f,5.67f,14.5f,8.56f);
            tile(0,s*15.45f,5.67f,14.5f,8.56f,h-5.67f);
            for (float t:{-1.f,1.f}) box(t*10.96f,s*15.28f,0,6.72f,6.91f,2.6f,ashlar);
        }
    } else {
        constexpr float z=15.56f;
        box(0,z,0,5.67f,6.4f,6.11f,ashlar);
        for (float s:{-1.f,1.f}) box(s*2.74f,z,.03f,.53f,6.84f,6.06f,ivory);
        box(0,z+3.23f,.81f,1.35f,.14f,3.28f,reveal);
        hood(0,z,6.43f,6.14f,7.04f);
        for (int j=0;j<4;++j) {
            auto start=g.mark();
            g.arcade({-2.93f,6.43f,2.92f},{2.93f,6.43f,2.92f},3,.64f,2.87f,1.52f,.62f,
                     ashlar,Stone,ArchShape::Round,detail?8:4,.76f);
            g.transform(start,{0,0,z},j*pi*.5f);
        }
        box(0,z,9.27f,6.81f,6.81f,.95f,limestone);
        hood(0,z,h,7.83f,7.83f);
    }
    return g;
}
} // namespace pearl::districts::marina
