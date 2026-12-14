#include "Map.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::render;

void require(bool ok,const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

// Inspect indexed faces after the renderer's placement, in metres along a
// surveyed wall. Ignore the two unreferenced bounds anchors on each LOD.
struct Wall {
    Vec3 origin,axis,out;
    float width;
    Wall(const Way& w,int j):origin(w.pts[j]),axis(unit(w.pts[j+1]-origin)),out(cross(axis,{0,1,0})),
                             width(length(w.pts[j+1]-origin)) {}
    template<class Inspect>
    void visit(const Scene& s,float range,Inspect inspect) const {
        for (const auto& o:s.objects) {
            if (range<o.nearD || range>=o.farD) continue;
            const auto& m=s.meshes[o.mesh];
            auto t=place(o,bounds(m)).data;
            auto local=[&](uint32_t i) {
                Vec3 v=m.v[i].p;
                Vec3 d=o.p-origin+xyz(t.x)*v.x+xyz(t.y)*v.y+xyz(t.z)*v.z;
                return Vec3{dot(d,axis),d.y,dot(d,out)};
            };
            for (size_t i=0;i<m.i.size();i+=3) {
                Vec3 a=local(m.i[i]),b=local(m.i[i+1]),c=local(m.i[i+2]);
                if (std::max({a.z,b.z,c.z})<-.36f || std::min({a.z,b.z,c.z})>3) continue;
                inspect(o,m.v[m.i[i]],a,b,c);
            }
        }
    }
};

struct Stack { float centre; int rows; bool ironTop=false; };
struct Survey {
    int edge,rows,groundBays;
    float ground,top,begin,step;
    int lights,arches;
    std::vector<Stack> stacks;
};
struct Course {
    std::vector<std::pair<float,float>> spans;
    void cover(float from,float to,const std::string& what) {
        std::sort(spans.begin(),spans.end());
        for (auto [a,b]:spans) if (a<=from+.01f) from=std::max(from,b);
        require(from>=to-.01f,what+" interrupted at "+std::to_string(from));
    }
};

struct Tier {
    struct Deck { float depth,width; };
    std::map<int,Deck> slabs;
    std::map<int,Material> rails;
    std::set<int> lights,arches,balusters;
    int interiors=0;
};

struct Clearance {
    MapData roads;
    float lateral=1e6f, height=1e6f;
    int samples=0,fronts=0;
    explicit Clearance(const MapData& map) {
        for (auto& w:map.ways) if (w.get("pearl")=="road" &&
                (w.get("name:en")=="Street 201" || w.get("name:en")=="Corso Venezia"))
            roads.ways.push_back(w);
    }
    void sample(const Wall& wall,float centre,float width,float depth) {
        ++fronts;
        int n=int(std::ceil(width/.25f));
        for (int j=0;j<=n;++j) {
            Vec3 point=wall.origin+wall.axis*(centre+width*(float(j)/n-.5f))+wall.out*depth;
            auto hit=nearestWay(roads,point.x,point.z,"road");
            require(hit.way>=0,"missing road at fitted gallery");
            lateral=std::min(lateral,hit.dist-surveyedRoadWidth(roads.ways[hit.way])*.5f);
            ++samples;
        }
    }
};

void checkWall(const Way& w,const Scene& s,const Survey& survey,float distance,Clearance& clearance) {
    Wall wall(w,survey.edge);
    const std::string label=std::to_string(w.id)+"_"+std::to_string(survey.edge)+" at "+
                            std::to_string(int(distance))+" m ";
    float pitch=(survey.top-survey.ground)/survey.rows;
    bool stepped=survey.step>0, red=w.id==614021971, carnival=w.id==10711129;
    float low=survey.ground+3*pitch;
    std::vector<Tier> tiers(survey.rows);
    int doors=0;
    for (const auto& o:s.objects) if (o.nearD==0 && o.p.y==0 && length(right(o.yaw)-wall.axis)<.001f &&
            std::abs(dot(o.p-wall.origin,wall.out))<.01f) ++doors;
    require(doors==survey.groundBays,label+"changed podium bay count");

    Course crown,terrace,parapet,basePaint,upperPaint;
    int dentils=0,cornerArches=0,reveals=0,supports=0;
    wall.visit(s,distance,[&](const Instance& o,const Vertex& v,Vec3 a,Vec3 b,Vec3 c) {
        float l=std::min({a.x,b.x,c.x}),r=std::max({a.x,b.x,c.x}),mid=(l+r)*.5f;
        float y=std::min({a.y,b.y,c.y}),h=std::max({a.y,b.y,c.y});
        float d=std::max({a.z,b.z,c.z});
        Vec3 n=unit(cross(b-a,c-a));
        if (mid<survey.begin-.005f || mid>wall.width+.01f) return;
        if (o.farD>15000) {
            if (v.mat!=Stucco || n.z<.98f) return;
            auto crosses=[&](float t){return y<=t && h>=t;};
            if (d>.56f && crosses(survey.top-.06f)) crown.spans.emplace_back(l,r);
            if (d>.56f && stepped && crosses(low-.06f)) terrace.spans.emplace_back(l,r);
            if (std::abs(d)>.002f || r-l<1.f) return;
            bool blue=!red && (carnival ? mid>14 && mid<69 : !stepped || mid<21);
            Color expected=red ? Color{.783f,.453f,.443f} :
                           blue ? (carnival ? Color{.472f,.646f,.749f}:Color{.536f,.700f,.775f}) :
                           !carnival ? Color{.812f,.684f,.659f} :
                           mid>69 ? Color{.627f,.732f,.525f}:Color{.97f,.857f,.595f};
            if (crosses(survey.ground+1)) {
                require(length(v.c-expected)<.061f,label+"lower paint");
                basePaint.spans.emplace_back(l,r);
            }
            if (crosses(survey.top-1)) {
                if (blue) expected={.749f,.441f,.436f};
                require(length(v.c-expected)<.061f,label+"attic paint");
                upperPaint.spans.emplace_back(l,r);
            }
            return;
        }
        if (d>.69f && y>survey.top-.85f && y<survey.top-.4f && n.y<-.5f && r-l<.32f)
            ++dentils;
        if (length(right(o.yaw)-wall.axis)>.001f || !o.p.y) return;
        if (stepped && d<0 && mid>survey.step && y>low+.65f && r-l>1)
            parapet.spans.emplace_back(l,r);
        if (d>.65f) {
            clearance.height=std::min(clearance.height,y);
            require(y>2.55f && d<2.4f,label+"projection outside clearance envelope");
        }
        if (v.mat==Stucco && d>.68f && y<survey.ground+.05f && n.y<-.6f && r-l<.5f) ++supports;
        int row=int(std::floor(((y+h)*.5f-survey.ground+.06f)/pitch));
        if (row<0 || row>=survey.rows) return;
        Tier& t=tiers[row];
        int key=int(std::round(mid*100));
        if (h-y>1.6f && n.z>.02f && n.z<.6f && d>.15f && d<.33f && v.mat==Stucco) ++reveals;
        float waist=survey.ground+(row+.18f)*pitch;
        if (y<waist && h>waist && v.mat==Stucco && d>.84f && n.z>.4f) {
            require(r-l<.46f,label+"filled stone rail");
            t.balusters.insert(int(std::round(mid*10)));
        }
        if (n.z<.99f) return;
        if ((v.mat==Glass || v.mat==Facade) && h-y>1.6f && d<.14f) {
            // The stair half-landing belongs to the tier below its head.
            int floor=int((y-survey.ground)/pitch);
            require(floor>=0 && floor<survey.rows && h-y>1.67f && r-l<1.34f,label+"casement proportions");
            tiers[floor].lights.insert(key);
            if (v.mat==Facade) ++tiers[floor].interiors;
        }
        if (v.mat==Stucco && length(v.c-Color{.749f,.441f,.436f})<.001f && d>.04f && d<.12f)
            t.arches.insert(int(std::round(a.x*100)));
        if (carnival && v.mat==Glass && mid>69 && h-y<1 && d>.07f) ++cornerArches;
        if (r-l<3.f || d<.85f) return;
        float level=((h+y)*.5f-survey.ground)/pitch-row;
        if (level<.08f && h-y>.21f && v.mat==Stucco) t.slabs[key]={d,r-l};
        // Sample the proud stone lip, once per front quad, not the
        // shorter structural slab underneath it.
        if (distance<52 && level<.08f && h-y>.085f && h-y<.12f && a.y==b.y && v.mat==Stucco)
            clearance.sample(wall,mid,r-l,d);
        if (level>.26f && level<.34f) t.rails[key]=Material(v.mat);
    });
    auto stop=stepped?survey.step:wall.width;
    crown.cover(survey.begin,stop,label+"cornice");
    basePaint.cover(survey.begin,wall.width,label+"plaster");
    upperPaint.cover(survey.begin,stop,label+"upper plaster");
    if (stepped) {
        terrace.cover(stop,wall.width,label+"terrace return");
        parapet.cover(stop,wall.width,label+"inset stone parapet");
    }
    if (!red) require(dentils>65,label+"dentilled soffit");
    if (carnival) require(cornerArches>=25,label+"missing glazed arch at lime end");
    if (distance<204) {
        require(reveals>50,label+"jamb returns");
        require(supports>0,label+"slab brackets");
    }
    for (int k=0;k<survey.rows;++k) {
        const auto& t=tiers[k];
        bool top=k+1==survey.rows;
        std::string floor=label+"tier "+std::to_string(k)+" ";
        int count=survey.lights-(carnival && top?2:0)-(stepped && k>=3?5:0);
        require(int(t.lights.size())==count,floor+"lights "+std::to_string(t.lights.size()));
        require((t.interiors>0)==(distance<204),floor+"interior atlas LOD");
        require(int(t.arches.size())==(top?0:survey.arches),floor+"coral arches "+std::to_string(t.arches.size()));
        if (stepped && !top) {
            for (int x:{1600,1775,1950}) {
                auto it=t.arches.lower_bound(x-20);
                require(it!=t.arches.end() && *it<x+20,floor+"fourth group must have three arches");
            }
        }
        int expected=0;
        for (auto stack:survey.stacks) if (k<stack.rows) {
            ++expected;
            auto slab=t.slabs.lower_bound(int(stack.centre*100)-35);
            require(slab!=t.slabs.end() && std::abs(slab->first*.01f-stack.centre)<.35f,floor+"stack centre");
            auto [x,deck]=*slab;
            require(deck.depth>=(k?1.85f:.95f) && deck.depth<=2.34f,floor+"cantilever");
            if (stepped && stack.rows==3) require(deck.width>8.f,floor+"short rose gallery");
            auto rail=t.rails.lower_bound(x-1);
            auto face=red || (top && stack.ironTop)?Metal:Stucco;
            require(rail!=t.rails.end() && std::abs(rail->first-x)<=1 && rail->second==face,
                    floor+"rail material or alignment");
            if (face==Stucco) {
                auto pierced=std::count_if(t.balusters.begin(),t.balusters.end(),[&](int u) {
                    return std::abs(u*.1f-x*.01f)<deck.width*.5f;
                });
                require(pierced>=10,floor+"missing pierced stone balustrade");
            }
        }
        require(int(t.slabs.size())==expected && int(t.rails.size())==expected,floor+"stack count");
    }
}

void checkSites(const MapData& map) {
    Clearance clearance(map);
    int done=0;
    for (const Way& w:map.ways) {
        if (w.id!=10711129 && w.id!=614021971 && w.id!=614021972) continue;
        Scene scene;
        buildDistricts(scene,{{w}});
        for (float distance:{25.f,90.f,270.f}) {
            if (w.id==10711129) {
                checkWall(w,scene,{1,5,14,2.914f,22,0,0,28,18,
                          {{3.1f,5},{11.8f,5},{23.1f,5},{43.2f,5},{65.8f,5}}},distance,clearance);
            } else if (w.id==614021972) {
                checkWall(w,scene,{0,5,7,2.914f,22.4f,11.71f,0,11,11,
                          {{20.9f,5,true},{39.8f,5,true}}},distance,clearance);
                checkWall(w,scene,{1,5,10,2.914f,22.4f,0,48.96f,22,9,
                          {{7.7f,5,true},{17.8f,5,true},{30.f,5},{53.4f,3}}},distance,clearance);
            } else {
                checkWall(w,scene,{5,4,6,3.46f,18.45f,0,0,16,0,
                          {{7.8f,4},{23.2f,4},{37.9f,4}}},distance,clearance);
            }
        }
        if (w.id==614021971) {
            // The next edge runs down Corso Venezia and retains its own
            // apricot recipe. The new red must stop at the corner.
            bool oldPaint=false;
            Wall(w,6).visit(scene,25,[&](const Instance& o,const Vertex& v,Vec3 a,Vec3 b,Vec3 c) {
                if (o.farD<15000 || v.mat!=Stucco || std::abs(a.z)>.01f ||
                    std::abs(b.z)>.01f || std::abs(c.z)>.01f || a.y<3.4f) return;
                oldPaint|=length(v.c-Color{.91f,.565f,.457f}*.968f)<.002f;
                require(length(v.c-Color{.783f,.453f,.443f})>.07f,"Corso repaint past the turn");
            });
            require(oldPaint,"missing unaltered Corso bays");
        }
        Way tiny=w;
        tiny.pts={{0,0,0},{14,0,0},{14,0,-12},{0,0,-12}};
        Scene fallback;
        buildDistricts(fallback,{{tiny}});
        require(!fallback.objects.empty(),"empty tiny-map fallback");
        for (const auto& m:fallback.meshes) for (const auto& v:m.v)
            require(v.mat!=Stucco || (length(v.c-Color{.749f,.441f,.436f})>.001f &&
                    length(v.c-Color{.783f,.453f,.443f}*.968f)>.001f),
                    "survey finish leaked into tiny map");
        ++done;
    }
    require(done==3,"missing registered building");
    require(clearance.fronts==65,"missing outer gallery lip");
    require(clearance.samples>1000 && clearance.lateral>.25f,"gallery over carriageway");
    std::cout<<clearance.samples<<" nosing samples, "<<clearance.lateral
             <<" m minimum to Street 201 or Corso, lowest projecting support "<<clearance.height<<" m\n";
}
}

int main() try {
    checkSites(pearl::loadMap("assets/pearl.map"));
    std::cout<<"Street 201, four elevations, three LODs, 65 fitted street and canal balconies\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"CanalColours failed: "<<e.what()<<'\n';
    return 1;
}
