#include "DistrictsPalazzi.hpp"
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::districts;

void require(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}

// Compare the ordered, indexed triangles. A reordered corner, different UV,
// signed zero in a normal, or a change to the diagonal fails this comparison.
void compare(const Geo& full,const Geo& cut,const std::vector<size_t>& omitted) {
    require(full.m.v.size()==cut.m.v.size()+4*omitted.size() &&
            full.m.i.size()==cut.m.i.size()+6*omitted.size(),"quad savings");
    require(Geo::validate(cut.m).empty(),"invalid mesh");
    Vec3 a,b,c,d;
    Geo::bounds(full.m,a,b);
    Geo::bounds(cut.m,c,d);
    require(!std::memcmp(&a,&c,sizeof a) && !std::memcmp(&b,&d,sizeof b),"bounds changed");
    size_t j=0;
    for (size_t i=0;i<full.m.i.size();++i) {
        if (std::find(omitted.begin(),omitted.end(),i/6)!=omitted.end()) continue;
        const Vertex& x=full.m.v.at(full.m.i[i]);
        const Vertex& y=cut.m.v.at(cut.m.i.at(j++));
        require(!std::memcmp(&x,&y,sizeof x),"retained triangle changed");
    }
}

// All corners strictly behind every face of one convex enclosure implies
// coverage of the whole quad, from either side. A relief has five faces plus
// either the plaster at zero or the metal backing plate of the window.
void enclosed(const Geo& full,size_t quad,const Geo& cover,size_t first,int faces=6,float back=0) {
    if (faces==5) {
        for (size_t j=1;j<5;++j) {
            int reached=0;
            for (size_t k:{0,1,2,5})
                reached+=cover.m.v.at(cover.m.i.at(first+j*6+k)).p.z<=back;
            require(reached==2,"return stops short of backing");
        }
    }
    for (size_t i=0;i<6;++i) {
        Vec3 p=full.m.v.at(full.m.i.at(quad*6+i)).p;
        for (int j=0;j<faces;++j) {
            const auto& plane=cover.m.v.at(cover.m.i.at(first+6*j));
            require(dot(p-plane.p,plane.n)<-.0005f,"exposed cap");
        }
        if (faces==5) require(p.z>back+.0005f,"open back");
    }
}

void window(Bay type,float w,float h,int swatch) {
    for (Lod lod:{Lod::Near,Lod::Middle,Lod::Far}) {
        Elevation full(type,5,lod), cut(type,5,lod);
        full.window(-.71f,13.97f,w,h,swatch,chalk);
        cut.window(-.71f,13.97f,w,h,swatch,chalk,Elevation::Plaster);
        if (lod!=Lod::Near) {compare(full.g,cut.g,{}); continue;}
        // Two flat panels, then four five-face bars and an optional handle.
        size_t jamb=22+(full.fitted() && swatch>=0 ? 5 : 0);
        size_t head=jamb+20, sill=jamb+25;
        for (size_t q:{3,8,18}) enclosed(full.g,q,full.g,sill*6,5);
        for (size_t q:{4,9,19}) enclosed(full.g,q,full.g,head*6,5);
        enclosed(full.g,5,full.g,jamb*6,5);
        enclosed(full.g,11,full.g,(jamb+10)*6,5);
        auto& v=full.g.m.v;
        for (size_t q:{2,7}) for (size_t i=0;i<4;++i) {
            auto p=v.at(4*q+i).p;
            require(v[0].p.x<p.x && p.x<v[2].p.x && v[0].p.y<p.y && p.y<v[2].p.y,
                    "backing plate too small");
        }
        enclosed(full.g,15,full.g,2*6,5,v[0].p.z);
        enclosed(full.g,16,full.g,7*6,5,v[0].p.z);
        compare(full.g,cut.g,{3,4,5,8,9,11,15,16,18,19});
    }
}

// Two divisions leave a single upright. Use Geo::beam as the independent
// full-cap reference, including a diagonal run and two unseated controls.
void upright(Vec3 span,bool seated) {
    Vec3 a{-.7f,16.02f,.85f}, b=a+span, foot=a+(b-a)*.5f;
    Elevation cut(Bay::Apricot,5,Lod::Near);
    cut.rail(a,b,true);
    Geo full;
    full.beam(a+up*.852f,b+up*.852f,.048f*1.2f,.048f*.72f,iron);
    full.beam(a+up*.724f,b+up*.724f,.024f,.028f,iron);
    full.beam(a+up*.092f,b+up*.092f,.048f,.048f*.86f,iron);
    full.beam(foot+up*.08f,foot+up*.85f,.027f,.027f,iron);
    if (!seated) {compare(full,cut.g,{}); return;}
    enclosed(full,20,full,12*6);
    enclosed(full,21,full,0);
    compare(full,cut.g,{20,21});
}

void corners(bool black,Lod lod) {
    // Compare each section with its free-standing form. The last two boxes
    // of the actual balcony are the corner posts, in left-to-right order.
    constexpr float y=3.6f,w=5.621f,d=1.595f,px=w*.5f-.117f,pz=d-.119f;
    Elevation deck(Bay::Gallery,6,lod);
    deck.balcony(y,w,d,black);
    size_t left=deck.g.m.i.size()-72, right=left+36;
    size_t end=left;
    auto section=[&](Vec3 a,Vec3 b,Elevation::Sockets posts) {
        Elevation full(Bay::Gallery,6,lod), cut(Bay::Gallery,6,lod);
        full.rail(a,b,black);
        cut.rail(a,b,black,posts);
        std::vector<size_t> omitted;
        int runs=black ? (lod==Lod::Near ? 2 : 0) : 1;
        for (int j=0;j<runs;++j) {
            size_t cap=8+j*6;
            if (posts!=Elevation::AtB) {
                enclosed(full.g,cap,deck.g,posts==Elevation::Both ? left : right);
                omitted.push_back(cap);
            }
            if (posts!=Elevation::AtA) {
                enclosed(full.g,cap+1,deck.g,posts==Elevation::Both ? right : left);
                omitted.push_back(cap+1);
            }
        }
        compare(full.g,cut.g,omitted);
        end-=cut.g.m.i.size();
        for (size_t i=0;i<cut.g.m.i.size();++i) {
            const auto& v=deck.g.m.v.at(deck.g.m.i.at(end+i));
            require(!std::memcmp(&v,&cut.g.m.v.at(cut.g.m.i[i]),sizeof v),"wrong balcony end");
        }
    };
    // Walk the assembled balcony backwards from its two posts.
    section({px,y,pz},{px,y,.17f},Elevation::AtA);
    section({-px,y,.17f},{-px,y,pz},Elevation::AtB);
    section({-px,y,pz},{px,y,pz},Elevation::Both);
}
} // namespace

int main() try {
    window(Bay::Stair,.505f,2.019f,1);
    window(Bay::Gallery,1.102f,2.46f,-3);
    window(Bay::Loggia,1.804f,2.535f,0);
    upright({.336f,0,0},true);
    upright({.24f,0,.24f},true);
    upright({0,0,-.036f},false);
    upright({.31f,.08f,0},false);
    for (bool black:{true,false}) for (Lod lod:{Lod::Near,Lod::Middle}) corners(black,lod);

    // Stock six-storey near bays before adding the two unindexed LOD anchors.
    auto gallery=Quarter(Bay::Gallery,6,Lod::Near).build();
    auto fan=Quarter(Bay::Fan,6,Lod::Near).build();
    require(gallery.triangles()==20816-596 && gallery.m.v.size()==26420-1192,"gallery savings");
    require(fan.triangles()==4320-240 && fan.m.v.size()==8904-480,"fan savings");
    constexpr size_t quadBytes=4*sizeof(Vertex)+6*sizeof(uint32_t);
    std::cout<<"District trim passed, gallery "<<gallery.triangles()<<", fan "<<fan.triangles()
             <<" triangles, "<<(596+240)/2*quadBytes<<" bytes saved across the two bays\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"District trim failed: "<<e.what()<<'\n';
    return 1;
}
