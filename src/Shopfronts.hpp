#pragma once
// Private to Districts.cpp. A tenant can only attach to an existing ground bay.
#include "DistrictsFacades.hpp"
#include "SignsAtlas.hpp"
#include <map>
#include <string_view>

namespace pearl::districts::shops {

// Surveyed streets, fictional tenants. Coordinates identify a bay to the
// nearest metre, never the position of floating artwork. Local X points
// right as seen from the pavement. An arch number selects one of the pair.
struct Address {
    int64_t way;
    int x,z;
    std::string_view art;
    int arch=0; // -1 left, +1 right, 0 full bay
};
inline constexpr Address addresses[]{
    // Medina Centrale. The small east corner turns from silk to restaurant.
    {771591887,97,220,"layan",1},       {771591886,98,232,"shiraa"},
    {771591886,99,239,"shiraa_disc"},   {771591886,100,245,"dallah"},
    {10697762,77,199,"nawwar"},         {10697762,78,206,"louz_disc"},
    {10697762,78,213,"mawj"},           {10697762,79,227,"sadaf"},
    {10697762,79,234,"layl_disc"},      {10697762,82,253,"louz"},
    {10697762,83,258,"mawj_disc"},      {10697762,87,264,"waraq"},
    {10697762,95,274,"sunbul"},         {10697762,94,292,"dallah",1},
    {10697763,121,279,"simsim"},        {10697763,115,296,"layl",1},

    // Canal-facing runs in Qanat. Leave stretches of uninterrupted awnings,
    // including at the bridges, the screened service doors and the lifts.
    {613834501,-496,-863,"mawj_disc"},  {613834501,-502,-864,"dallah"},
    {613834501,-514,-866,"nawwar"},     {12386191,-547,-901,"sunbul"},
    {613834497,-592,-881,"shiraa"},     {613834497,-600,-890,"louz_disc"},
    {10711130,-490,-718,"layl"},        {10711130,-487,-738,"mawj"},
    {10711130,-485,-758,"waraq"},       {10711130,-493,-780,"samar_disc"},
    {10711131,-560,-773,"dallah"},      {10711131,-573,-769,"nawwar_disc"},
    {10711131,-592,-762,"shiraa"},      {10711131,-610,-755,"layan"},
    {772106076,-683,-793,"samar"},      {613834508,-662,-721,"dallah_disc"},
    {913521078,-569,-698,"sunbul_disc"},{913521078,-536,-697,"louz"},
    {912649426,-671,-667,"sadaf_disc"}, {912649426,-685,-666,"mawj"},
    {912649425,-729,-662,"dallah"},

    // Porto's low waterfront galleries. Keep the tower portals clear.
    {1054156847,-955,-193,"louz"},      {1054156847,-927,-220,"dallah"},
    {1054156847,-904,-243,"shiraa"},    {1054156847,-883,-260,"layl"},
    {1054156847,-862,-276,"simsim"},    {1054156847,-836,-297,"samar"},
    {489870263,-938,-65,"mawj",-1},     {489870263,-936,-95,"layl",-1},
    {489870262,-950,-22,"sadaf",1},     {489870262,-942,-20,"dallah",-1},
    {489870261,-1003,27,"shiraa",1},    {489870261,-975,22,"sunbul",-1},
    {489870255,-1054,26,"sunbul_disc"}
};

constexpr Color brass{.84f,.655f,.372f}, enamelBack{.129f,.105f,.083f};
constexpr float boardWidth=4.4f;
constexpr Vec3 vertical{0,1,0};

// Back of the case at Z=0. Make the jamb, lip and shadowed return from
// adjoining rings. No second coplanar surface behind the lettering.
inline Geo fascia(const signs::AtlasPanel& tile) {
    Geo g;
    constexpr float inset=8, x=boardWidth*.5f;
    float y=x*(tile.h-2*inset)/(tile.w-2*inset);
    auto corners=[&](float margin,float depth) {
        float a=x+margin,b=y+margin;
        return std::array<Vec3,4>{{{-a,-b,depth},{a,-b,depth},{a,b,depth},{-a,b,depth}}};
    };
    auto back=corners(.027f,0), rim=corners(.027f,.188f), front=corners(0,.167f);
    g.quad(back[3],back[2],back[1],back[0],enamelBack,Metal);
    for (int i=0;i<4;++i) {
        int j=(i+1)%4;
        g.quad(back[i],back[j],rim[j],rim[i],enamelBack,Metal);
        g.quad(rim[i],rim[j],front[j],front[i],brass,Metal);
    }
    constexpr float size=signs::kAtlasSize;
    g.quadUV(front[0],front[1],front[2],front[3],{1,1,1},Sign,
             2+(tile.x+inset)/size,(tile.y+tile.h-inset)/size,
             2+(tile.x+tile.w-inset)/size,(tile.y+inset)/size);
    return g;
}

// Wrought arm and paired brass drops. Face both ways along the pavement.
// Each side has its own outward winding and its own right vector, so the
// lettering reads correctly even in a two-sided pass.
inline Geo blade(const signs::AtlasPanel& tile) {
    Geo g;
    g.box({0,-.113f,.042f},{.128f,.402f,.115f},bronze,Metal);
    g.box({0,0,.941f},{.064f,.061f,1.73f},iron,Metal);
    g.beam({0,-.292f,.083f},{0,0,.687f},.039f,.048f,iron);
    g.box({0,0,1.795f},{.089f,.095f,.054f},brass,Metal);
    for (float z:{1.16f,1.46f}) g.box({0,-.12f,z},{.029f,.242f,.036f},brass,Metal);

    constexpr Vec3 centre{0,-.592f,1.31f};
    constexpr int sides=24;
    constexpr float radius=.407f, face=.035f;
    g.lathe(centre,{1,0,0},{{radius,-face},{.432f,-.049f},{.432f,.049f},{radius,face}},brass,Metal,sides);
    constexpr float size=signs::kAtlasSize;
    for (float side:{-1.f,1.f}) {
        Vec3 n{side,0,0}, across=cross(vertical,n);
        auto point=[&](float x,float y) {
            Vec3 p=centre+n*face+(across*x+vertical*y)*radius;
            return g.vtx(p,n,2+(tile.x+tile.w*.5f+x*(tile.w*.5f-8))/size,
                          (tile.y+tile.h*.5f-y*(tile.h*.5f-8))/size,{1,1,1},Sign);
        };
        uint32_t origin=point(0,0), first=point(1,0), last=first;
        for (int i=1;i<=sides;++i) {
            float angle=2*pi*i/sides;
            uint32_t next=i==sides ? first : point(std::cos(angle),std::sin(angle));
            g.tri3(origin,last,next);
            last=next;
        }
    }
    return g;
}

struct Fittings {
    std::map<std::string_view,uint32_t> models;

    void fit(Scene& scene,int64_t way,Bay bay,Vec3 foot,float yaw,float width,float height) {
        if (foot.y!=0 || width<4 || height<3.5f ||
            (bay!=Bay::Shop && bay!=Bay::Cafe && bay!=Bay::Arcade && bay!=Bay::Lobby)) return;
        for (const auto& a:addresses) {
            if (way!=a.way || std::abs(foot.x-a.x)>.6f || std::abs(foot.z-a.z)>.6f) continue;
            const auto* tile=std::find_if(std::begin(signs::kAtlas),std::end(signs::kAtlas),
                                           [&](const auto& panel){return panel.name==a.art;});
            if (tile==std::end(signs::kAtlas)) return;
            bool round=std::string_view(tile->kind)=="enamel";
            float sy=height/basePitch, dx=0, y=0, z=0, scale=1;
            if (round) {
                // The central stone strip clears both awnings and the lantern.
                if (bay==Bay::Arcade || height<4.1f) return;
                y=std::clamp(3.68f*sy,3.56f,4.83f);
                // The deep straight canopies need an arm on the cornice
                // itself to bring both faces out beyond the valance.
                if (bay==Bay::Shop) { y=4.06f*sy; z=.36f; }
            } else if (a.arch) {
                // Bridge just one pair of capitals at the spring line.
                if (bay!=Bay::Arcade || height<4.3f) return;
                dx=a.arch*width*.25f;
                y=2.56f*sy;
                z=1.198f;
                scale=width*.462f/boardWidth;
            } else if (bay==Bay::Lobby) {
                // Bare shop glass has a bronze rail at 0.79 of the door.
                y=2.73f*sy;
                z=.112f;
                scale=std::min(width*.825f,5.45f)/boardWidth;
            } else {
                // Above the canvas, seated on the projecting string course.
                y=4.04f*sy;
                z=bay==Bay::Arcade ? 1.325f : .363f;
                scale=std::min({width*.815f,4.55f*sy,5.48f})/boardWidth;
            }
            auto [it,first]=models.try_emplace(a.art);
            if (first) it->second=(round ? blade(*tile) : fascia(*tile)).finish(scene);
            Vec3 p=foot+right(yaw)*dx+vertical*y-forward(yaw)*z;
            scene.objects.push_back({it->second,p,yaw,{scale,scale,1},{1,1,1},0,round?72.f:106.f});
            return;
        }
    }
};
} // namespace pearl::districts::shops
