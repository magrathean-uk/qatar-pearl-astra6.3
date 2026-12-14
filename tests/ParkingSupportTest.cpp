// Ray and box audit against the near meshes, independent of Motion's map tests.
#include "Map.hpp"
#include "ParkingSupport.hpp"
#include "RenderScene.hpp"
#include "Vehicles.hpp"
#include <array>
#include <cmath>
#include <cstdio>
#include <map>

namespace {
using namespace pearl;

struct Tyre {
    Vec3 p;
    float top = -1e6f;
    void sample(Vec3 a, Vec3 ab, Vec3 ac, float det) {
        float u = cross(p - a, ac).y / det, v = cross(ab, p - a).y / det;
        if (u < -.00001f || v < -.00001f || u + v > 1.00001f) return;
        float y = a.y + ab.y * u + ac.y * v;
        if (y < p.y + .55f) top = std::max(top, y);
    }
};

// Separating axes of a triangle and a box in car space. An edge can
// enter a sill or cabin even if every triangle vertex is outside the car.
struct Box {
    Vec3 centre, half;
    bool hit = false;
    bool enters(Vec3 a, Vec3 b, Vec3 c) const {
        a -= centre; b -= centre; c -= centre;
        auto separate = [&](Vec3 axis) {
            float r = std::fabs(axis.x)*half.x + std::fabs(axis.y)*half.y + std::fabs(axis.z)*half.z;
            float u = dot(a,axis), v = dot(b,axis), w = dot(c,axis);
            return std::min({u,v,w}) > r || std::max({u,v,w}) < -r;
        };
        if (separate({0,1,0}) || separate({1,0,0}) || separate({0,0,1}) || separate(cross(b-a,c-a))) return false;
        for (Vec3 e : {b-a,c-b,a-c})
            if (separate({0,e.z,-e.y}) || separate({-e.z,0,e.x}) || separate({e.y,-e.x,0})) return false;
        return true;
    }
};

struct Car {
    Vec3 centre;
    render::Basis axes;
    std::array<Tyre,4> tyres;
    std::array<Box,2> boxes;
    explicit Car(const TrafficCar& car) {
        const auto& pose = car.pose;
        const auto& s = vehicles::spec(car.style);
        centre = pose.p;
        axes = render::rotation(pose.yaw, pose.pitch, pose.roll);
        for (int i = 0; i < 4; ++i)
            tyres[i].p = vehicles::carToWorld(pose, vehicles::wheelCentre(s,i) - Vec3{0,s.wr,0});
        boxes[0] = {{0,.55f,0}, {s.W*.5f-.1f,.24f,s.L*.5f-.18f}};
        boxes[1] = {{0,(s.H+.72f)*.5f,.1f}, {s.W*.5f-.205f,(s.H-.97f)*.5f,s.L*.24f}};
    }
    Vec3 local(Vec3 v) const {
        v -= centre;
        return {dot(v,axes.x), dot(v,axes.y), dot(v,axes.z)};
    }
};

struct Survey {
    std::vector<Car> cars;
    std::map<std::pair<int,int>,std::vector<size_t>> grid;
    static int cell(float x) { return int(std::floor(x / 10.f)); }

    void add(const TrafficCar& t) {
        Vec3 p = t.pose.p;
        grid[{cell(p.x),cell(p.z)}].push_back(cars.size());
        cars.emplace_back(t);
    }
    void triangle(Vec3 a, Vec3 b, Vec3 c, uint32_t mat) {
        if (mat == Water || mat == Leaves) return;
        float low = std::min({a.y,b.y,c.y}), high = std::max({a.y,b.y,c.y});
        if (high < -.7f || low > 15.2f) return;
        Vec3 ab = b-a, ac = c-a, n = cross(ab,ac);
        bool ground = mat != Glass && mat != Sign && mat != Bark &&
                      std::fabs(n.y) > .00001f && std::fabs(n.y) >= .42f * length(n);
        // Three metres covers every tyre and both inset boxes in plan.
        float x0 = std::min({a.x,b.x,c.x})-3, x1 = std::max({a.x,b.x,c.x})+3;
        float z0 = std::min({a.z,b.z,c.z})-3, z1 = std::max({a.z,b.z,c.z})+3;
        for (int x = cell(x0); x <= cell(x1); ++x) for (int z = cell(z0); z <= cell(z1); ++z) {
            auto it = grid.find({x,z});
            if (it == grid.end()) continue;
            for (size_t i : it->second) {
                auto& car = cars[i];
                Vec3 p = car.centre;
                if (p.x < x0 || p.x > x1 || p.z < z0 || p.z > z1 || p.y - .6f > high || p.y + 2 < low) continue;
                if (ground && low < p.y + .55f)
                    for (auto& tyre : car.tyres) tyre.sample(a,ab,ac,n.y);
                if (mat != Grass && high > p.y + .25f)
                    for (auto& box : car.boxes)
                        if (!box.hit && box.enters(car.local(a), car.local(b), car.local(c))) box.hit = true;
            }
        }
    }
    void scan(const Scene& scene) {
        for (auto& obj : scene.objects) {
            if (obj.nearD > 0) continue;
            const Mesh& mesh = scene.meshes[obj.mesh];
            auto axes = render::rotation(obj.yaw,obj.pitch,obj.roll);
            auto world = [&](Vec3 p) { return obj.p + axes * Vec3{p.x*obj.scale.x,p.y*obj.scale.y,p.z*obj.scale.z}; };
            for (size_t i = 0; i < mesh.i.size(); i += 3) {
                auto& a = mesh.v[mesh.i[i]];
                triangle(world(a.p), world(mesh.v[mesh.i[i+1]].p), world(mesh.v[mesh.i[i+2]].p), a.mat);
            }
        }
    }
};
}

int main() {
    for (uint32_t s = 0; s < kCarStyles; ++s) for (int i = 0; i < 4; ++i) {
        auto& spec = vehicles::spec(s);
        Vec3 patch = vehicles::wheelCentre(spec,i) - Vec3{0,spec.wr,0};
        if (length(parking::patch(s,i) - patch) > .00001f) {
            std::fprintf(stderr, "Motion tyre offsets differ from style %u, wheel %d\n", s, i);
            return 1;
        }
    }

    MapData map = loadMap("assets/pearl.map");
    Motion motion;
    motion.init(map);
    Survey survey;
    for (const auto& car : motion.parked()) survey.add(car);
    // A global count alone would allow the whole overlap or kerbside row to
    // disappear. Keep the inhabited tower interior and both garage floors.
    struct Site { int64_t id; int minimum; };
    for (Site site : {Site{1053404362,70}, {155286893,285}, {1044780487,138},
                      {1034551143,5}, {1035355875,120}, {1039491782,96}}) {
        int count = 0;
        for (const auto& w : map.ways) if (w.id == site.id && w.closed)
            for (auto& car : survey.cars) count += pointInRing(w.pts,car.centre.x,car.centre.z);
        if (count < site.minimum) {
            std::fprintf(stderr, "Plot %lld retained only %d bookings\n", static_cast<long long>(site.id), count);
            return 1;
        }
    }
    for (auto build : {buildTerrain, buildRoads, buildLandmarks, buildDistricts}) {
        Scene layer;
        build(layer, map);
        survey.scan(layer);
    }
    int unsupported = 0, gaps = 0, clips = 0;
    float worst = 0;
    for (auto& car : survey.cars) {
        for (auto& tyre : car.tyres) {
            float gap = tyre.p.y - tyre.top;
            if (tyre.top < -1e5f) ++unsupported;
            else worst = std::max(worst, std::fabs(gap));
            if (std::fabs(gap) > .02f && ++gaps <= 10)
                std::fprintf(stderr, "Tyre %.3f %.3f %.3f, surface %.3f\n", tyre.p.x,tyre.p.y,tyre.p.z,tyre.top);
        }
        for (auto& box : car.boxes) if (box.hit && ++clips <= 10)
            std::fprintf(stderr, "Body at %.3f %.3f %.3f, box height %.3f\n",
                         car.centre.x,car.centre.y,car.centre.z,box.centre.y);
    }
    std::printf("%zu parked, %zu tyres, %d unsupported, %d over 20 mm, worst %.3f mm, %zu boxes, %d clips\n",
                survey.cars.size(),4*survey.cars.size(),unsupported,gaps,1000*worst,2*survey.cars.size(),clips);
    return unsupported || gaps || clips || survey.cars.size()*100 < 3713*99;
}
