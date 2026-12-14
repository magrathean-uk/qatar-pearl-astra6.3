#include "Map.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include "World.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <numbers>
#include <set>
#include <stdexcept>

namespace {
using namespace pearl;
namespace r=pearl::render;
constexpr float deg=std::numbers::pi_v<float>/180;
void require(bool ok,const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}

struct Model {
    Scene scene;
    std::vector<r::Bounds> bounds;
    explicit Model(const MapData& map) {
        buildDistricts(scene,map);
        for (auto& mesh:scene.meshes) {
            bounds.push_back(r::bounds(mesh));
            // CPU preview has no texture atlas.
            for (auto& v:mesh.v) if (v.mat==Facade) v.c={.43f,.51f,.49f};
        }
    }
    vehview::Image draw(Camera c,int width,int height) const {
        Frame frame;
        frame.camera=c;
        r::View view(frame,width,height);
        vehview::Image image(width,height);
        image.sky({});
        for (const auto& o:scene.objects) {
            auto p=r::place(o,bounds[o.mesh]);
            Vec3 d=p.world.centre-c.p;
            if (dot(d,d)<p.start2 || dot(d,d)>=p.end2 || !view.inCamera(d,p.world.radius)) continue;
            vehview::draw(image,scene.meshes[o.mesh],o,c,float(width)/height,o.mesh);
        }
        return image;
    }
};

void save(const vehview::Image& image,const std::string& name) {
    if (const char* dir=std::getenv("LOGGIA_VIEW_DIR"); dir && *dir)
        require(image.save(std::string(dir)+"/"+name+".ppm"),"writing "+name);
}

// Locate the actual five bays in the middle of the fitted shaft. The
// orientation of the crown identifies the basin side even on the split plot.
struct Front {Vec3 centre; float yaw,width;};
Front frontage(const Model& model,bool reverse) {
    float yaw=0;
    for (const auto& o:model.scene.objects) if (o.nearD==318) yaw=o.yaw;
    if (reverse) yaw+=std::numbers::pi_v<float>;
    Vec3 centre{};
    float width=0;
    int count=0;
    for (const auto& o:model.scene.objects) {
        if (o.nearD!=215 || o.p.y<51 || o.p.y>61 || std::cos(o.yaw-yaw)<.9999f) continue;
        centre+=o.p*o.scale.x;
        width+=o.scale.x;
        ++count;
    }
    require(count==5,"five shaft bays");
    centre=centre/width;
    centre.y=63;
    return {centre,yaw,width*10};
}

// Render the same 40 m of shaft normal to the wall at each range. Count
// first hits on the lights, including their mullions, but exclude the stone
// balusters and rails. The deep sliding doors sit behind the punched lights.
void measure(const Model& model,int tower,float range,bool reverse) {
    auto [centre,yaw,width]=frontage(model,reverse);
    Camera camera{centre-forward(yaw)*range,yaw,0,0,2*std::atan(20.f/range)};
    auto image=model.draw(camera,960,800);
    std::string label="t"+std::to_string(tower)+(reverse?"-street-":"-basin-")+std::to_string(int(range));
    if (range==390 || (range==32 && tower==2)) save(image,label);
    int half=int(width*10), total=0,open=0,missing=0;
    require(half>0 && half<=image.w/2,label+" invalid width");
    std::vector<int> deep;
    for (int y=0;y<image.h;++y) {
        int row=0;
        for (int x=image.w/2-half;x<image.w/2+half;++x) {
            size_t i=y*image.w+x;
            ++total;
            missing+=image.obj[i]<0;
            if (image.mat[i]!=Glass && image.mat[i]!=Facade && image.mat[i]!=Metal) continue;
            ++open;
            row+=image.depth[i]>range-.4f;
        }
        deep.push_back(row);
    }
    std::sort(deep.begin(),deep.end());
    float recess=float(open)/total,slots=deep[deep.size()*4/5]/(2.f*half);
    std::cout<<label<<" wall "<<1-recess<<", recess "<<recess<<", paired slots "<<slots<<'\n';
    require(!missing,label+" gaps");
    // Foreshortening high and low in the 32 m view exposes the tops and
    // undersides of slabs. At range compare to the film's elevation ratios.
    require(recess>(range<46?.21f:.27f) && recess<.34f,label+" wall/opening balance");
    require(std::abs(slots-(tower%2?.304f:.289f))<.019f,label+" clear gallery width");
}

using Tint=std::array<int,3>;

// The surveyed end of Tower 12 has separate glazing, piers, spandrels,
// decks and rails. Work in metres across and out from its inset street
// wall. The two 2.13 m mitres on the slightly skew plot leave 34.8843 m
// between corners and shift the midpoint 4.25 mm towards the east.
struct Corso {
    static constexpr float fit=34.8843f/35, pitch=(110-13.2f-5.27f)/24, base=5.27f+3*pitch;
    struct Face { Vec3 a,b,c; Color tint; uint32_t mat; };
    std::vector<Face> faces;
    int glazed=0,blank=0,triangles=0;
    double area=0;

    bool add(const Model& model,const Instance& o,int band) {
        constexpr Vec3 east{-623.69f,0,-459.82f}, west{-662.34f,0,-453.62f};
        const Vec3 along=unit(west-east), out=cross(along,{0,1,0});
        const auto& mesh=model.scene.meshes[o.mesh];
        auto m=r::place(o,model.bounds[o.mesh]).data;
        auto point=[&](Vec3 v) {
            Vec3 p=o.p+r::xyz(m.x)*v.x+r::xyz(m.y)*v.y+r::xyz(m.z)*v.z-(west+east)*.5f;
            return Vec3{dot(p,along)+.00425f,p.y,dot(p,out)+2.13f};
        };
        // Classify the whole indexed piece, never its authoring origin.
        // Include the two upper floors whose placements are above 81 m.
        for (auto i:mesh.i) {
            auto p=point(mesh.v[i].p);
            if (std::abs(p.x)>18 || p.z<-.4f || p.z>2.1f ||
                p.y<base-.001f || p.y>base+19*pitch+.6f) return false;
        }
        constexpr float cuts[]{0,46,215,938,16000};
        require(o.nearD==cuts[band] && o.farD==cuts[band+1],"Corso Venezia band");
        bool glass=false;
        for (size_t j=0;j<mesh.i.size();j+=3) {
            const auto &a=mesh.v[mesh.i[j]], &b=mesh.v[mesh.i[j+1]], &c=mesh.v[mesh.i[j+2]];
            Vec3 p=point(a.p),q=point(b.p),s=point(c.p);
            Color t=(a.c+b.c+c.c)/3;
            faces.push_back({p,q,s,{t.x*o.tint.x,t.y*o.tint.y,t.z*o.tint.z},a.mat});
            if (a.mat==Stone || a.mat==Metal) continue;
            require(a.mat==Glass,"Corso Venezia unexpected material");
            require(std::max({p.y,q.y,s.y})-std::min({p.y,q.y,s.y})<4.2f,"tower 12 multi-floor pane");
            require(std::max({p.x,q.x,s.x})-std::min({p.x,q.x,s.x})<4,"tower 12 unbroken gallery glazing");
            glass=true;
            ++triangles;
            area+=.5*length(cross(q-p,s-p));
        }
        if (glass) ++glazed;
        else ++blank;
        return true;
    }

    // Only a complementary pair of triangles filling this exact opening
    // counts. Two copies of a half-pane have the right area but leave a hole.
    Tint leaf(float l,float r,float y,float top,float z,const std::string& label) const {
        int first=0,count=0;
        Color sum{};
        auto corner=[&](Vec3 p) {
            if (std::abs(p.z-z)>.001f) return 0;
            bool bottom=std::abs(p.y-y)<.001f;
            if (!bottom && std::abs(p.y-top)>.001f) return 0;
            if (std::abs(p.x-l)<.001f) return bottom?1:8;
            if (std::abs(p.x-r)<.001f) return bottom?2:4;
            return 0;
        };
        for (auto& f:faces) if (f.mat==Glass) {
            int a=corner(f.a), b=corner(f.b), c=corner(f.c);
            if (!a || !b || !c) continue;
            int mask=a|b|c;
            require(cross(f.b-f.a,f.c-f.a).z>0,label+" reversed glass");
            if (count) require((mask|first)==15 && ((mask&first)==5 || (mask&first)==10),
                               label+" overlapping leaves");
            first=mask;
            ++count;
            sum+=f.tint;
        }
        require(count==2,label+" missing or displaced pane");
        Color mean=sum*.5f;
        require(mean.z>mean.x+.28f,label+" lost blue reflection");
        return {int(mean.x*100),int(mean.y*100),int(mean.z*100)};
    }

    // First surface on a normal ray through the assembled elevation.
    struct Hit { float z=-10; uint32_t mat=Count; };
    Hit hit(float x,float y,float start=3) const {
        Hit result;
        for (auto& f:faces) {
            Vec3 u=f.b-f.a,v=f.c-f.a,w=Vec3{x,y,0}-f.a;
            float d=cross(u,v).z;
            if (std::abs(d)<1e-8f) continue;
            float a=cross(w,v).z/d,b=cross(u,w).z/d;
            if (a<0 || b<0 || a+b>1) continue;
            float z=f.a.z+a*u.z+b*v.z;
            if (z<=start && z>result.z) result={z,f.mat};
        }
        return result;
    }

    void check(int band) const {
        std::string label="tower 12 Corso Venezia band "+std::to_string(band);
        int doors=band<2?6:3;
        std::set<Tint> rooms;
        auto stack=[&](float centre,float width,int start,int end,bool gallery) {
            int n=gallery?doors:2;
            std::array<std::set<Tint>,6> colours;
            for (int k=start;k<end;++k) {
                float y=base+k*pitch,x=fit*centre;
                bool fan=k==18 && std::abs(centre)>14;
                float bottom=y+(gallery?.41f:.91f),top=y+(gallery?2.34f:fan?2.88f:2.69f);
                float z=gallery?.113f:.725f;
                std::string row=label+" at "+std::to_string(centre)+" floor "+std::to_string(k);
                float step=fit*width/n;
                // The left pavilion and twin arcade stand across three
                // ground openings. Start those rays inside the pavilion.
                bool covered=k==0 && (centre<-14 || (gallery && centre>0));
                float from=covered?z+.07f:3.f;
                for (int i=0;i<n;++i) {
                    float left=x+step*(i-.5f*n);
                    auto tint=leaf(left,left+step,bottom,top,z,row);
                    if (!covered) {
                        colours[i].insert(tint);
                        if (gallery) rooms.insert(tint);
                    }
                    auto light=hit(left+step*.5f,y+1.65f,from);
                    require(light.mat==Glass && std::abs(light.z-z)<.001f,row+" blocked glass");
                    if (i) require(hit(left,y+1.65f,from).mat==Metal,row+" missing mullion");
                }
                if (gallery) {
                    auto deck=hit(x,y+.32f,covered?1.7f:3.f),rim=hit(x,y+1.24f,covered?1.7f:3.f);
                    require(deck.mat==Stone && rim.mat==Stone && deck.z-z>1.35f && rim.z-z>1.35f &&
                            std::abs(deck.z-1.62f)<.001f && std::abs(rim.z-1.601f)<.001f,
                            row+" shallow porch or missing rail");
                } else {
                    auto jamb=hit(x+fit*.93f,y+1.6f,covered?1.06f:3.f),wall=hit(x,y+3.03f,covered?1.06f:3.f);
                    require(jamb.mat==Stone && jamb.z-z>.25f && wall.mat==Stone && wall.z-z>.25f,
                            row+" flush light or missing spandrel");
                }
            }
            for (int i=0;i<n;++i) require(colours[i].size()>=3,label+" repeated vertical glazing");
        };
        for (float s:{-1.f,1.f}) {
            stack(s*14.48f,1.64f,0,19,false);
            stack(s*1.92f,1.64f,4,19,false);
            stack(s*7.49f,5.26f,0,19,true);
            stack(s*2.09f,3.54f,0,4,true);
        }
        // 38 wide and 8 narrow balconies, 66 flat pairs and two fan pairs.
        // Solids comprise 46 rails, 64 spandrels, 38 tablets, four arches,
        // the piers and five separately placed podium parts.
        double expected=fit*((38*5.26+8*3.54)*1.93+(66*1.78+2*1.97)*1.64);
        std::cout<<label<<": "<<glazed<<" glazed pieces, "<<triangles/2<<" leaves, "<<area<<" m2 glass\n";
        require(glazed==114 && blank==158 && triangles==2*(46*doors+68*2) &&
                std::abs(area-expected)<.03,label+" assembly count or area");
        require(rooms.size()>=8,label+" gallery tints");
    }
};

// Check the meshes actually placed on each site, including the short stack
// under the attic. The crown, shops and two-storey salon are outside this cut.
void checkShaft(const Model& model,int tower,bool surveyed=false,const std::vector<bool>* fitted=nullptr) {
    std::string label="tower "+std::to_string(tower);
    std::array<int,4> counts{};
    std::array<Corso,4> street;
    std::set<Tint> rooms;
    bool soffit=false;
    for (const auto& o:model.scene.objects) {
        int band=o.nearD==0?0:o.nearD==46?1:o.nearD==215?2:3;
        if (surveyed && street[band].add(model,o,band)) continue;
        if (o.p.y<15 || o.p.y>81 || (o.farD==16000 && o.nearD!=938)) continue;
        if (fitted && (*fitted)[o.mesh]) continue;
        const auto& mesh=model.scene.meshes[o.mesh];
        float front=0,back=10,nearest=0;
        float left=10;
        std::set<Tint> stack;
        for (size_t k=0;k<mesh.i.size();k+=3) {
            auto& a=mesh.v[mesh.i[k]];
            auto& b=mesh.v[mesh.i[k+1]];
            auto& c=mesh.v[mesh.i[k+2]];
            if (a.mat==Stone && a.n.z>.99f) front=std::max(front,a.p.z);
            if (band==2 && a.mat==Stone && a.n.y<-.9f && std::abs(a.c.y-c.c.y)>.2f) soffit=true;
            if (a.mat==Leaves) require(a.u<=1 && b.u<=1 && c.u<=1,label+" foliage atlas");
            if (a.mat!=Glass && a.mat!=Facade) continue;
            float span=std::max({a.p.y,b.p.y,c.p.y})-std::min({a.p.y,b.p.y,c.p.y});
            require(span*o.scale.y<4.2f,label+" multi-floor pane");
            back=std::min({back,a.p.z,b.p.z,c.p.z});
            nearest=std::max({nearest,a.p.z,b.p.z,c.p.z});
            if (band==2 && a.p.z<.2f && a.mat==Glass && span>1.5f) {
                float width=std::max({a.p.x,b.p.x,c.p.x})-std::min({a.p.x,b.p.x,c.p.x});
                require(width<4,label+" unbroken gallery glazing");
                Tint tint{int(a.c.x*100),int(a.c.y*100),int(a.c.z*100)};
                rooms.insert(tint);
                // Sample the lower left corner of the first sliding leaf
                // on each floor, regardless of whether its curtain is drawn.
                if (a.p.x<left-.001f) {left=a.p.x; stack.clear();}
                if (std::abs(a.p.x-left)<.001f) stack.insert(tint);
            }
            ++counts[band];
        }
        require(back<10 && nearest+.25f<front,label+" missing or flush glazing");
        if (back<.2f) {
            require(front-back>1.35f,label+" shallow porch");
            if (band==2) require(stack.size()>=3,label+" repeated vertical glazing");
        }
    }
    require(*std::min_element(counts.begin(),counts.end())>0,label+" missing LOD");
    if (surveyed) for (int band=0;band<4;++band) street[band].check(band);
    require(soffit,label+" missing slab shade");
    require(rooms.size()>=8,label+" only "+std::to_string(rooms.size())+" glass tints");
}


// Towers 8 to 12 carry surveyed replacement frontages (MarinaEight.hpp to
// MarinaTwelve.hpp) which Districts.cpp registers by OSM way, name, levels,
// height and exact plot. A copy renamed "Unsurveyed" builds the original
// generic tower, which must still pass every generic check in full.
bool sameMesh(const Mesh& a,const Mesh& b) {
    if (a.v.size()!=b.v.size() || a.i!=b.i) return false;
    for (size_t k=0;k<a.v.size();++k) {
        const auto &x=a.v[k],&y=b.v[k];
        if (length(x.p-y.p)>1e-6f || length(x.n-y.n)>1e-6f || length(x.c-y.c)>1e-6f ||
            x.u!=y.u || x.v!=y.v || x.mat!=y.mat) return false;
    }
    return true;
}

// Mark each mesh of the surveyed build that the generic tower never makes.
// Those, and only those, are the registered replacement pieces.
struct Registration {
    std::vector<bool> fitted;
    std::vector<int> twin; // matching control mesh, or -1
    int pieces=0;
    Registration(const Model& model,const Model& control) {
        for (const auto& m:model.scene.meshes) {
            int match=-1;
            for (size_t k=0;k<control.scene.meshes.size() && match<0;++k)
                if (sameMesh(m,control.scene.meshes[k])) match=int(k);
            twin.push_back(match);
            fitted.push_back(match<0);
            pieces+=match<0;
        }
    }
};

bool shaft(const Instance& o) {return o.p.y>=15 && o.p.y<=81 && !(o.farD==16000 && o.nearD!=938);}

// Every original piece left on the surveyed tower is placed exactly as on
// the generic control, so the generic checks above cover it unchanged.
void checkKept(const Model& model,const Model& control,const Registration& reg,int tower) {
    std::string label="tower "+std::to_string(tower);
    int kept=0;
    for (const auto& o:model.scene.objects) {
        if (!shaft(o) || reg.fitted[o.mesh]) continue;
        bool found=false;
        for (const auto& c:control.scene.objects) {
            if (int(c.mesh)!=reg.twin[o.mesh] && !sameMesh(control.scene.meshes[c.mesh],model.scene.meshes[o.mesh])) continue;
            found=length(c.p-o.p)<1e-4f && std::abs(c.yaw-o.yaw)<1e-5f && length(c.scale-o.scale)<1e-5f &&
                  length(c.tint-o.tint)<1e-5f && c.nearD==o.nearD && c.farD==o.farD;
            if (found) break;
        }
        require(found,label+" original piece moved off the generic tower");
        ++kept;
    }
    require(kept>0,label+" lost every original shaft piece");
    std::cout<<label<<": "<<kept<<" original shaft placements match the generic control\n";
}

// The replacement pieces in each band: present on the four Marina ranges,
// glazed in every band, glass behind the masonry and storey-sized panes.
// Far panes may sit 3 cm proud of the stone in the flat 938 m shell.
// MarinaNineTest, MarinaTenTest and MarinaElevenTest check the elevations.
void checkSurvey(const Model& model,const Registration& reg,int tower) {
    std::string label="tower "+std::to_string(tower)+" surveyed";
    std::array<int,4> pieces{},glazed{};
    std::set<std::pair<float,float>> ranges;
    for (const auto& o:model.scene.objects) {
        if (!shaft(o) || !reg.fitted[o.mesh]) continue;
        int band=o.nearD==0?0:o.nearD==46?1:o.nearD==215?2:3;
        std::string where=label+" band "+std::to_string(band);
        require((band==3?o.nearD==938 || o.nearD==1100:true) && o.farD>o.nearD &&
                (o.farD==46 || o.farD==215 || o.farD==938 || o.farD==1100 || o.farD==16000),where+" range");
        ranges.insert({o.nearD,o.farD});
        const auto& mesh=model.scene.meshes[o.mesh];
        require(!mesh.i.empty() && mesh.i.size()%3==0,where+" empty piece");
        float front=-10,deepest=10,proud=-10;
        bool glass=false;
        for (size_t k=0;k<mesh.i.size();k+=3) {
            auto &a=mesh.v[mesh.i[k]],&b=mesh.v[mesh.i[k+1]],&c=mesh.v[mesh.i[k+2]];
            if (a.mat==Stone && a.n.z>.99f) front=std::max(front,a.p.z);
            if (a.mat==Leaves) require(a.u<=1 && b.u<=1 && c.u<=1,where+" foliage atlas");
            if (a.mat!=Glass && a.mat!=Facade) continue;
            glass=true;
            float span=std::max({a.p.y,b.p.y,c.p.y})-std::min({a.p.y,b.p.y,c.p.y});
            // From 215 m Tower 9 backs each four- or five-storey stack with
            // one dark pane behind its stone courses. Nearer, one per floor.
            if (band<2) require(span*o.scale.y<4.2f,where+" multi-floor pane");
            deepest=std::min({deepest,a.p.z,b.p.z,c.p.z});
            proud=std::max({proud,a.p.z,b.p.z,c.p.z});
        }
        ++pieces[band];
        if (!glass) continue;
        ++glazed[band];
        require(front>-10,where+" glass without a masonry front");
        require(proud<=front+(band==3?.03f:0.f),where+" glass proud of the stone");
        // As in the generic test, depth is measured in the piece's own units.
        if (band<3) require(front-deepest>.25f,where+" flush glazing");
    }
    for (int band=0;band<4;++band) {
        std::cout<<label<<" band "<<band<<": "<<pieces[band]<<" pieces, "<<glazed[band]<<" glazed\n";
        require(pieces[band]>0 && glazed[band]>0,label+" band "+std::to_string(band)+" missing");
    }
}

void preview(const MapData& map) {
    if (const char* dir=std::getenv("LOGGIA_VIEW_DIR"); !dir || !*dir) return;
    Model model(map);
    save(model.draw({{-718,2.1f,169},-117*deg,6.9f*deg,0,28*deg},2560,1440),"p3");
    save(model.draw({{-889,3.43f,210},-34.8f*deg,6*deg,0,31*deg},1920,1080),"westB");
    save(model.draw({{-884,59,429},-23*deg,-12*deg,0,38*deg},1920,1080),"basin");
}
}

int main() try {
    auto map=pearl::loadMap("assets/pearl.map");
    std::array<pearl::MapData,32> sites;
    for (const auto& way:map.ways) {
        auto name=way.get("name");
        if (name.starts_with("Porto Arabia Tower ")) sites.at(std::stoi(name.substr(19))).ways.push_back(way);
    }
    for (int n=1;n<=31;++n) {
        Model model(sites[n]);
        // Without the survey the full original tower must still pass.
        auto fallback=sites[n];
        for (auto& way:fallback.ways) way.tags["name"]="Unsurveyed";
        Model control(fallback);
        Registration reg(model,control);
        bool registered=n>=8 && n<=12;
        require(registered==(reg.pieces>0),"tower "+std::to_string(n)+" unexpected surveyed registration");
        if (registered) {
            checkShaft(control,n);
            std::cout<<"tower "<<n<<" unsurveyed fallback passes, "<<reg.pieces<<" surveyed meshes\n";
        }
        if (n>=9 && n<=11) {
            // The slip and end frontages of Towers 9 to 11 have their own
            // geometry tests. Here the rest of the tower stays generic.
            checkShaft(model,n,false,&reg.fitted);
            checkKept(model,control,reg,n);
            checkSurvey(model,reg,n);
        } else {
            checkShaft(model,n,n==12);
        }
        if (n>4) continue;
        for (float d:{32.f,135.f,390.f,850.f,1200.f}) measure(model,n,d,false);
        measure(model,n,390,true);
    }
    std::cout<<"31 residential shafts in four bands, 24 projected elevations\n";
    preview(map);
} catch (const std::exception& e) {
    std::cerr<<"Loggias failed: "<<e.what()<<'\n';
    return 1;
}
