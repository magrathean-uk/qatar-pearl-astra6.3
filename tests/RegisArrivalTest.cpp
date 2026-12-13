#include "LandmarksHotels.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;
using namespace pearl::landmarks;
using namespace pearl::render;

void require(bool ok,const std::string& error) {
    if(!ok) throw std::runtime_error(error);
}

// Video 01, Q_5142 to Q_5343, inclusive at 3 Hz. World X,Z in mm from
// marsa-court18/arrivalCourt18.txt. Check the swept path between samples,
// without depending on an external survey file or matching the future road mesh.
struct Sample {int x,z;};
constexpr Sample drive[]{
    {-840816,2655},{-839423,3084},{-837983,3548},{-836577,3992},{-835142,4450},
    {-833729,4902},{-832182,5410},{-830587,5917},{-829120,6387},{-827565,6881},
    {-825866,7428},{-824247,7950},{-822636,8478},{-821058,8995},{-819361,9560},
    {-817623,10134},{-815827,10739},{-814065,11328},{-812130,11977},{-810405,12558},
    {-808548,13181},{-806706,13799},{-804797,14440},{-803082,15017},{-801258,15623},
    {-799444,16230},{-797546,16862},{-795743,17462},{-793882,18079},{-792099,18673},
    {-790427,19228},{-788589,19842},{-786924,20378},{-785110,20980},{-783520,21494},
    {-781780,22070},{-780054,22635},{-778206,23237},{-776604,23768},{-774905,24322},
    {-773175,24894},{-771482,25439},{-769747,25998},{-768082,26548},{-766437,27086},
    {-764881,27601},{-763304,28118},{-761869,28610},{-760437,29081},{-759069,29541},
    {-757723,30029},{-756450,30518},{-755236,31033},{-754029,31582},{-752957,32101},
    {-751856,32667},{-750727,33280},{-749607,33942},{-748573,34587},{-747481,35315},
    {-746331,36142},{-745277,36934},{-744104,37860},{-743051,38719},{-741892,39652},
    {-740770,40562},{-739549,41542},{-738281,42554},{-736919,43629},{-735541,44680},
    {-734118,45716},{-732692,46700},{-731259,47670},{-729780,48617},{-728453,49441},
    {-726903,50408},{-725380,51326},{-723759,52363},{-722242,53284},{-720591,54313},
    {-719139,55237},{-717591,56267},{-716047,57275},{-714742,58145},{-713159,59163},
    {-711683,60138},{-710092,61125},{-708501,62057},{-706869,62966},{-705098,63879},
    {-703433,64684},{-701595,65492},{-699863,66193},{-697979,66878},{-696161,67439},
    {-694310,67921},{-692423,68328},{-690444,68645},{-688573,68844},{-686612,68958},
    {-684789,68960},{-682778,68871},{-680785,68653},{-678806,68331},{-676837,67872},
    {-674902,67292},{-672906,66541},{-671021,65689},{-669174,64711},{-667395,63637},
    {-665787,62533},{-664104,61272},{-662478,59955},{-660904,58566},{-659360,57189},
    {-657793,55826},{-656264,54547},{-654460,53184},{-652765,52070},{-650919,51099},
    {-649254,50468},{-647536,50040},{-645834,49833},{-644276,49864},{-642936,50067},
    {-641679,50437},{-640572,50855},{-639592,51276},{-638652,51733},{-637863,52160},
    {-637129,52579},{-636471,52956},{-635804,53340},{-635118,53735},{-634406,54145},
    {-633709,54558},{-632962,54989},{-632237,55397},{-631399,55882},{-630495,56393},
    {-629600,56903},{-628723,57401},{-627830,57915},{-626889,58460},{-625950,59021},
    {-625022,59611},{-624060,60246},{-623126,60906},{-622228,61593},{-621402,62288},
    {-620584,63073},{-619916,63825},{-619253,64687},{-618647,65611},{-618094,66598},
    {-617563,67690},{-617076,68795},{-616640,69853},{-616175,71052},{-615685,72303},
    {-615194,73514},{-614682,74664},{-614138,75787},{-613614,76737},{-612893,77873},
    {-612221,78714},{-611373,79582},{-610459,80319},{-609508,80901},{-608445,81408},
    {-607387,81747},{-606412,81912},{-605339,81951},{-604287,81813},{-603292,81510},
    {-602345,81069},{-601446,80543},{-600520,79919},{-599732,79245},{-598968,78452},
    {-598257,77530},{-597675,76618},{-597137,75593},{-596648,74478},{-596222,73280},
    {-595822,72045},{-595480,70811},{-595219,69601},{-595013,68329},{-594931,67029},
    {-594951,65752},{-595127,64485},{-595465,63306},{-595955,62172},{-596614,61164},
    {-597437,60217},{-598290,59501},{-599326,58845},{-600381,58367},{-601440,58044},
    {-602579,57842},{-603723,57755},
};
static_assert(std::size(drive)==202);

float distance2(Vec3 p,Vec3 a,Vec3 b) {
    Vec3 d=b-a;
    float t=std::clamp(dot(p-a,d)/std::max(dot(d,d),1.e-9f),0.f,1.f);
    Vec3 delta=p-a-d*t;
    return dot(delta,delta);
}

// Project the whole face into plan. Several columns have thin, vertical
// triangles that project to a single edge. Keep those edges in the check.
struct Face2D {
    Vec3 a,b,c;
    bool inside(Vec3 p) const {
        float x=cross(b-a,p-a).y,y=cross(c-b,p-b).y,z=cross(a-c,p-c).y;
        return (x>0 && y>0 && z>0) || (x<0 && y<0 && z<0);
    }
    float separation2(Vec3 p,Vec3 q) const {
        if(inside(p) || inside(q)) return 0;
        auto edge=[&](Vec3 u,Vec3 v) {
            if(cross(v-u,p-u).y*cross(v-u,q-u).y<0 &&
               cross(q-p,u-p).y*cross(q-p,v-p).y<0) return 0.f;
            return std::min({distance2(u,p,q),distance2(v,p,q),distance2(p,u,v),distance2(q,u,v)});
        };
        return std::min({edge(a,b),edge(b,c),edge(c,a)});
    }
};

struct Corridor {
    std::vector<Vec3> line;
    float radius;
    float best=1.e8f;
    size_t nearest=0;
    void check(const Face2D& f) {
        float x0=std::min({f.a.x,f.b.x,f.c.x}),x1=std::max({f.a.x,f.b.x,f.c.x});
        float z0=std::min({f.a.z,f.b.z,f.c.z}),z1=std::max({f.a.z,f.b.z,f.c.z});
        float margin=std::sqrt(best);
        for(size_t j=1;j<line.size();++j) {
            Vec3 p=line[j-1],q=line[j];
            if(std::min(p.x,q.x)>x1+margin || std::max(p.x,q.x)<x0-margin ||
               std::min(p.z,q.z)>z1+margin || std::max(p.z,q.z)<z0-margin) continue;
            float d=f.separation2(p,q);
            if(d<best) {best=d;nearest=j-1;}
        }
    }
    bool report(const char* name) const {
        std::cout<<name<<" nearest "<<std::sqrt(best)<<" m (segment "<<nearest<<", reserve "
                 <<radius<<" m)"<<std::endl;
        return best>=radius*radius;
    }
};

void clearance(const Scene& s) {
    constexpr Vec3 topCentre{-607.50f,0,68.40f},bottomCentre{-725.30f,0,39.6f};
    Corridor trace{{},3},upper{{topCentre,topCentre},16.50f},lower{{bottomCentre,bottomCentre},15.6f};
    for(auto p:drive) trace.line.push_back({p.x*.001f,0,p.z*.001f});
    // Independent grade-plan centrelines, including the route under the
    // north gallery and the full 12 m drive to the new roundabout mouths.
    Corridor main{{{-697.94f,0,63.81f},{-691.8f,0,65.92f},{-680.45f,0,65.07f},
                   {-668.94f,0,62.9f},{-656.7f,0,55.84f},{-649.43f,0,49.97f},
                   {-643.73f,0,45.28f},{-637.63f,0,45.03f},{-617.892f,0,62.4f}},6},
             north{{{-694.35f,0,-15.45f},{-604.43f,0,38.86f},{-601.5f,0,58.008f}},3.1f},
             branch{{{-641.13f,0,31.74f},{-613.5f,0,58.008f}},3.1f},
             merge{{{-637.25f,0,41.99f},{-613.5f,0,58.008f}},3.1f};
    // The paved fan is wider than either centreline. Use its north kerb
    // from the grade plan (8 px/m, origin -761,-18) with two pixels spare.
    Corridor flare{{{-639,0,28.75f},{-637,0,30.5f},{-621,0,44.125f},{-611.5f,0,52}},.25f};
    float low=100,high=0;
    std::array<Vec3,4> feet{{{-606.95f,0,87.45f},{-617.40f,0,82.92f},
                              {-611.48f,0,97.90f},{-621.93f,0,93.37f}}};
    std::array<bool,4> base{},capital{};
    for(auto& i:s.objects) {
        const Mesh& m=s.meshes[i.mesh];
        auto model=place(i,bounds(m)).data;
        std::vector<Vec3> points;
        points.reserve(m.v.size());
        for(auto& v:m.v) {
            Vec3 p=Vec3{model.x.w,model.y.w,model.z.w}+
                   xyz(model.x)*v.p.x+xyz(model.y)*v.p.y+xyz(model.z)*v.p.z;
            low=std::min(low,p.y);
            high=std::max(high,p.y);
            points.push_back(p);
        }
        for(size_t j=0;j<m.i.size();j+=3) {
            Face2D f{points[m.i[j]],points[m.i[j+1]],points[m.i[j+2]]};
            float y=std::min({f.a.y,f.b.y,f.c.y}),top=std::max({f.a.y,f.b.y,f.c.y});
            f.a.y=f.b.y=f.c.y=0;
            trace.check(f);
            for(size_t k=0;k<feet.size();++k) {
                if(y>12.37f && top<12.455f && f.separation2(feet[k],feet[k])<.01f) base[k]=true;
                if(y>19.3f && top<19.92f && f.separation2(feet[k],feet[k])<.01f) capital[k]=true;
            }
            // Five metres clear even if the entire ramp rose to landing level.
            if(y>17.45f) continue;
            for(auto* route:{&upper,&lower,&main,&north,&branch,&merge,&flare}) route->check(f);
        }
    }
    std::cout<<"Elevation range "<<low<<" to "<<high<<" m\n";
    bool clear=trace.report("Q_5142+");
    clear&=upper.report("upper circle");
    clear&=lower.report("lower circle");
    clear&=main.report("main");
    clear&=north.report("north");
    clear&=branch.report("branch");
    clear&=merge.report("merge");
    clear&=flare.report("flared kerb");
    require(clear,"raised drive or recorded path obstructed");
    require(high>43 && high<46,"roof height is absolute, not relative to landing");
    for(size_t i=0;i<feet.size();++i)
        require(base[i] && capital[i],"canopy pier off datum "+std::to_string(i));
}

void viewBudget(const Scene& court) {
    std::vector<Bounds> models;
    std::vector<Placement> fixed;
    for(auto& m:court.meshes) models.push_back(bounds(m));
    for(auto& o:court.objects) fixed.push_back(place(o,models[o.mesh]));
    Visibility::sortByMesh(fixed);
    auto visible=[&](Vec3 eye,float yaw,float pitch) {
        Frame frame;
        frame.camera={eye,yaw*pi/180,pitch*pi/180,0,55*pi/180};
        Visibility v;
        v.collect(View(frame,3840,2160),fixed,{},models);
        size_t count=0;
        for(auto b:v.opaque.batches) count+=court.meshes[b.mesh].i.size()/3*b.count;
        return count;
    };
    auto far=visible({-827.565f,3.214f,6.881f},107.63f,1.049f);
    auto approach=visible({-640.572f,12.248f,50.855f},100.048f,10.931f);
    auto canopy=visible({-615.194f,13.699f,73.514f},156.285f,5.301f);
    std::cout<<"Court triangles at bridge, approach, canopy "<<far<<", "<<approach<<", "<<canopy<<std::endl;
    require(far>0 && far<approach && std::max(approach,canopy)<165000,"court detail range");
}

// Use the CPU depth buffer to catch a backing wall covering the front
// doors or the lettering. The solve has clockwise image roll.
void frontage(const Scene& full) {
    constexpr float rad=pi/180;
    Frame frame;
    frame.camera={{-624.06f,13.726f,60.246f},122.015f*rad,7.666f*rad,3.294f*rad,26.059f*rad};
    vehview::Image image(1280,720);
    View view(frame,image.w,image.h);
    std::vector<Bounds> models;
    for(auto& m:full.meshes) models.push_back(bounds(m));
    for(auto& i:full.objects) {
        auto p=place(i,models[i.mesh]);
        Vec3 v=p.world.centre-frame.camera.p;
        if(dot(v,v)<p.start2 || dot(v,v)>=p.end2 || !view.inCamera(v,p.world.radius)) continue;
        vehview::draw(image,full.meshes[i.mesh],i,frame.camera,1280.f/720,i.mesh);
    }
    auto coverage=[&](int x,int y,int w,int h,int material) {
        int count=0;
        for(int j=y;j<y+h;++j) for(int i=x;i<x+w;++i) {
            auto k=j*image.w+i;
            count+=image.mat[k]==material && image.depth[k]>40 && image.depth[k]<53;
        }
        return count;
    };
    int crest=coverage(529,236,72,76,Metal),name=coverage(473,322,186,34,Metal),
        address=coverage(478,359,175,21,Metal);
    std::cout<<"Q_5288 visible metal pixels "<<crest<<", "<<name<<", "<<address<<std::endl;
    require(crest>590 && name>630 && address>320,"crest or lettering missing from sign slab");
    for(int x:{430,532,628}) require(coverage(x,545,52,47,Glass)>1550,"lobby doors occluded");
    require(coverage(812,458,33,54,Stone)>1050,"first ochre alcove missing");
    for(int x:{930,1035}) require(coverage(x,458,33,54,Glass)>790,"glazed recess occluded");
}

} // namespace

int main() {
    auto map=loadMap("assets/pearl.map");
    auto it=std::find_if(map.ways.begin(),map.ways.end(),[](auto& w){return w.id==876258916;});
    require(it!=map.ways.end() && arrival::registered(*it),"hotel survey missing");
    Way shifted=*it;
    for(auto& p:shifted.pts) p.x+=1500;
    require(!arrival::registered(shifted),"allowed misplaced footprint");
    Scene fallback;
    regis(fallback,shifted);
    require(!fallback.objects.empty(),"generic fallback missing");
    for(auto& o:fallback.objects)
        require(place(o,bounds(fallback.meshes[o.mesh])).world.centre.x>0,"named placement at wrong site");
    Way other=*it;
    other.id=1;
    require(!arrival::registered(other),"allowed wrong hotel");
    Scene missing;
    regis(missing,{});
    require(missing.meshes.empty() && missing.objects.empty(),"empty map emitted hotel");
    Scene scene;
    arrival::build(scene);
    size_t bytes=0;
    for(auto& m:scene.meshes) {
        auto error=Geo::validate(m);
        require(error.empty(),error);
        bytes+=m.v.size()*sizeof(Vertex)+m.i.size()*sizeof(uint32_t);
    }
    std::cout<<scene.meshes.size()<<" meshes, "<<scene.objects.size()<<" instances, "<<bytes<<" bytes\n";
    require(bytes<4500000 && scene.meshes.size()<60 && scene.objects.size()<420,"court budget");
    viewBudget(scene);
    Scene full;
    BayLibrary library(full,false);
    require(regisMasonry(full,*it,library),"hotel masonry missing");
    clearance(full);
    frontage(full);
}
