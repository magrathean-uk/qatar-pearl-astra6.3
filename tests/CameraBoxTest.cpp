#include "RenderScene.hpp"
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <numbers>
#include <random>
#ifdef CAMERA_BOX_MAP
#include "Map.hpp"
#include "World.hpp"
#endif
#ifdef CAMERA_BOX_CITY
#include "MedinaHeads.hpp"
#include "Motion.hpp"
#endif

namespace {
using namespace pearl;
using namespace pearl::render;

static_assert(sizeof(Bounds)==20 && sizeof(Placement)==96 && sizeof(ObjectData)==64);
static_assert(offsetof(Placement,world)==64 && offsetof(Placement,start2)==84 && offsetof(Placement,mesh)==92);

// Project the original vertices with the actual eye-relative GPU rows. A
// common negative clip distance proves the entire mesh misses the camera,
// even if a triangle crosses the eye, or encloses the screen with no vertex
// inside. Check both endpoints of the shader's [0,1] jitter coverage.
void proveMiss(const View& view, const Mesh& mesh, const ObjectData& o) {
    assert(o.tint.w==1 && !mesh.v.empty());
    const auto& v=view.data;
    unsigned common=31;
    for (const Vertex& a:mesh.v) {
        assert(a.mat!=Water && a.mat!=Leaves && a.mat!=Paint && a.mat!=RoadMark && a.mat!=Asphalt);
        Vec3 p=xyz(o.x)*a.p.x+xyz(o.y)*a.p.y+xyz(o.z)*a.p.z+Vec3{o.x.w,o.y.w,o.z.w};
        float w=dot(p,xyz(v.forward));
        for (float coverage:{0.f,1.f}) {
            float x=dot(p,xyz(v.right))/v.right.w+2*v.jitter.x*v.viewport.z*w*coverage;
            float y=dot(p,xyz(v.up))/v.up.w-2*v.jitter.y*v.viewport.w*w*coverage;
            common &= (w<v.forward.w) | ((x < -w)<<1) | ((x>w)<<2) | ((y < -w)<<3) | ((y>w)<<4);
        }
        assert(common);
    }
}

bool same(const ObjectData& a, const ObjectData& b) { return !std::memcmp(&a,&b,sizeof(a)); }
void unchanged(const DrawList& a, const DrawList& b) {
    assert(a.batches.size()==b.batches.size() && a.instances.size()==b.instances.size());
    for (size_t i=0;i<a.batches.size();++i) {
        const auto x=a.batches[i], y=b.batches[i];
        assert(x.mesh==y.mesh && x.first==y.first && x.count==y.count);
    }
    for (size_t i=0;i<a.instances.size();++i) assert(same(a.instances[i],b.instances[i]));
}

struct Comparison {
    const Scene& scene;
    std::vector<Bounds> models;
    std::vector<Placement> fixed, spheres;
    Visibility before, after;
    size_t removed=0, vertices=0;

    explicit Comparison(const Scene& s):scene(s) {
        for (const auto& m:s.meshes) models.push_back(bounds(m));
        for (const auto& i:s.objects) fixed.push_back(place(i,models.at(i.mesh)));
        Visibility::sortByMesh(fixed);
        spheres=fixed;
        for (auto& p:spheres) p.world={p.world.centre,p.world.radius,p.world.water};
    }
    void compare(const View& view, const std::vector<Instance>& dynamic={}) {
        before.collect(view,spheres,dynamic,models);
        after.collect(view,fixed,dynamic,models);
        assert(before.seesWater==after.seesWater);
        unchanged(before.reflection,after.reflection);
        for (int i=0;i<ShadowCount;++i) unchanged(before.shadows[i],after.shadows[i]);
        const auto& old=before.opaque;
        const auto& now=after.opaque;
        size_t batch=0, kept=0;
        for (const Batch& b:old.batches) {
            unsigned count=0;
            if (batch<now.batches.size() && now.batches[batch].mesh==b.mesh) {
                assert(now.batches[batch].first==kept);
                count=now.batches[batch++].count;
            }
            for (unsigned i=0;i<b.count;++i) {
                const auto& o=old.instances[b.first+i];
                if (count && same(o,now.instances.at(kept))) {
                    --count;
                    ++kept;
                } else {
                    proveMiss(view,scene.meshes.at(b.mesh),o);
                    ++removed;
                    vertices+=scene.meshes[b.mesh].v.size();
                }
            }
            assert(!count);
        }
        assert(batch==now.batches.size() && kept==now.instances.size());
    }
};

Mesh panel() {
    Mesh m;
    for (Vec3 p:{Vec3{0,-5,0},Vec3{0,5,0},Vec3{0,0,.02f}}) {
        Vertex a;
        a.p=p;
        m.v.push_back(a);
    }
    m.i={0,1,2};
    return m;
}

void boundaries() {
    Frame frame;
    frame.camera.fov=std::numbers::pi_v<float>/2;
    View view(frame,100,100);
    Scene scene;
    scene.add(panel());
    Instance off{0,{10.05f,0,-10}};
    scene.objects.push_back(off);
    Comparison check(scene);
    check.compare(view,{off});
    assert(check.removed==1 && check.after.opaque.instances.size()==1);
    assert(check.after.opaque.instances[0].tint.w==0);
    // Jitter arrives after construction. A visible sliver moves into frame.
    view.data.jitter.x=-.4f;
    check.compare(view);
    assert(check.after.opaque.instances.size()==1);
    view.data.jitter.x=0;
    Visibility manual;
    manual.collect(view,{place(off,Bounds{{},5})},{},{});
    assert(manual.opaque.instances.size()==1);
    Bounds empty{};
    assert(bounds({}).radius==0 && empty.radius==0 && !empty.water);
    std::vector<Placement> moving;
    std::array<DrawList,3> rear;
    collectRear({nullptr,&view,nullptr},check.fixed,{},check.models,-1,-1,moving,rear);
    assert(rear[0].instances.empty() && rear[1].instances.size()==1 && rear[2].instances.empty());

    for (Material mat:{Water,Leaves,Paint,RoadMark,Asphalt}) {
        auto m=panel();
        m.v.back().mat=mat;
        scene.objects.push_back({scene.add(std::move(m)),off.p});
    }
    scene.objects.push_back({0,{10,0,-10}}); // tangent
    scene.objects.push_back({0,{0,0,-nearPlane}}); // near contact
    scene.objects.push_back({0,{0,0,1}}); // sphere crosses eye, box behind it
    Comparison mixed(scene);
    mixed.compare(view,{off,{2,off.p},{6,off.p}});
    assert(mixed.removed==2 && mixed.after.seesWater);
    assert(!mixed.after.reflection.instances.empty() && !mixed.after.shadows[Overhead].instances.empty());
}

void transformed() {
    Scene s;
    Mesh m=panel();
    // Unindexed LOD anchors and a local origin far from the box centre.
    for (auto& a:m.v) a.p+=Vec3{2300,8,-1970};
    m.v.push_back(m.v[0]); m.v.back().p+=Vec3{-.15f,-2,-.2f};
    m.v.push_back(m.v[1]); m.v.back().p+=Vec3{.15f,2,.2f};
    s.add(m);
    std::mt19937 random(51);
    auto pick=[&](float a,float b){ return std::uniform_real_distribution<float>(a,b)(random); };
    const Vec3 anchor{2300,8,-1970};
    for (int k=0;k<2500;++k) {
        Instance i;
        i.yaw=pick(-4,4); i.pitch=pick(-1,1); i.roll=pick(-2,2);
        i.scale={pick(-4,4),pick(-3,3),pick(-4,4)};
        i.p=anchor+Vec3{pick(-30,30),pick(-16,16),pick(-30,30)}-place(i,bounds(m)).world.centre;
        s.objects.push_back(i);
    }
    Comparison check(s);
    for (int k=0;k<32;++k) {
        Frame f;
        f.camera={anchor,pick(-6,6),pick(-1,1),pick(-1,1),pick(.08f,3.04f)};
        View v(f,k%2 ? 3840 : 240,k%2 ? 2160 : 420);
        v.data.jitter={pick(-.5f,.5f),pick(-.5f,.5f),0,0};
        check.compare(v);
    }
    assert(check.removed>1000);
    std::printf("Transformed panels: %zu removals, %zu vertices checked\n",check.removed,check.vertices);
}

#ifdef CAMERA_BOX_MAP
size_t triangles(const Scene& s, const DrawList& list) {
    size_t total=0;
    for (auto b:list.batches) total+=b.count*(s.meshes[b.mesh].i.size()/3);
    return total;
}
std::vector<View> starts() {
    std::vector<View> views;
    std::ifstream input("assets/spawns.txt");
    std::string name;
    std::getline(input,name);
    float x,z,degrees;
    constexpr float rad=std::numbers::pi_v<float>/180;
    while (input>>x>>z>>degrees && std::getline(input,name)) {
        for (int i=0;i<8;++i) {
            Frame f;
            float a=(degrees+i*45.f)*rad;
            f.camera={Vec3{x,1.635f,z}-right(a)*.365f-forward(a)*.08f,a,0,0,54*rad};
            views.emplace_back(f,3840,2160);
        }
    }
    assert(views.size()==80);
    return views;
}

void measure(bool timingOnly) {
    const auto map=loadMap("assets/pearl.map");
    Scene s;
#ifdef CAMERA_BOX_CITY
    buildTerrain(s,map);
    buildRoads(s,map);
#endif
    buildDistricts(s,map);
#ifdef CAMERA_BOX_CITY
    buildLandmarks(s,map);
    buildLandscape(s,map);
    buildStreetLife(s,map);
    medinaheads::build(s,map);
    Fleet fleet;
    buildVehicles(s,fleet);
    Motion motion;
    motion.init(map);
    buildParked(s,fleet,motion.parked());
#endif
    Comparison c(s);
    auto views=starts();
    using Clock=std::chrono::steady_clock;
    std::array<double,7> times;
    size_t checksum=0;
    for (int pass=-1;pass<int(times.size());++pass) {
        auto start=Clock::now();
        for (const auto& v:views) {
            c.after.collect(v,c.fixed,{},c.models);
            checksum+=c.after.opaque.instances.size();
        }
        if (pass>=0) times[pass]=std::chrono::duration<double,std::milli>(Clock::now()-start).count()/views.size();
    }
    std::sort(times.begin(),times.end());
    std::printf("%zu placements, 80 views, collect ms/view min %.3f median %.3f max %.3f, checksum %zu\n",
                c.fixed.size(),times.front(),times[times.size()/2],times.back(),checksum);
    if (timingOnly) return;
    size_t oldPeak=0, peak=0, saved=0, largest=0;
    Batch dominant{};
    unsigned surviving=0;
    for (auto& v:views) {
        c.compare(v);
        size_t before=triangles(s,c.before.opaque), after=triangles(s,c.after.opaque);
        if (before>oldPeak) {
            oldPeak=before;
            saved=before-after;
            largest=0;
            for (Batch b:c.before.opaque.batches) {
                size_t cost=b.count*(s.meshes[b.mesh].i.size()/3);
                if (cost>largest) { largest=cost; dominant=b; }
            }
            surviving=0;
            for (Batch b:c.after.opaque.batches) if (b.mesh==dominant.mesh) surviving=b.count;
        }
        peak=std::max(peak,after);
    }
    std::printf("4K peak %zu -> %zu, saved %zu at previous peak, %zu removals, %zu vertices checked\n",
                oldPeak,peak,saved,c.removed,c.vertices);
    std::printf("Largest batch at previous peak: mesh %u, %u -> %u placements (%zu triangles each)\n",
                dominant.mesh,dominant.count,surviving,s.meshes[dominant.mesh].i.size()/3);
    assert(c.removed && peak<oldPeak);
}
#endif
} // namespace

int main(int argc, char** argv) {
#ifdef CAMERA_BOX_MAP
    bool timingOnly=argc==2 && std::strcmp(argv[1],"--timing-only")==0;
    measure(timingOnly);
    if (timingOnly) return 0;
#else
    (void)argc; (void)argv;
#endif
    boundaries();
    transformed();
}
