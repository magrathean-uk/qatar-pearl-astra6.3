#include "GeometryPack.hpp"
#ifdef PEARL_TEST_GEOMETRY_SCENE
#include "World.hpp"
#include "WorldObstacles.hpp"
#endif
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>

using namespace pearl;
namespace {
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"line %d failed: %s\n",__LINE__,#expr); std::exit(1); } } while (0)

struct Upload {
    geometry::Layout layout;
    std::vector<geometry::Range> ranges;
    std::vector<geometry::PackedVertex> vertices;
    std::vector<geometry::Attribute> attributes;
    std::vector<std::byte> indices;

    explicit Upload(const Scene& scene) {
        ranges.resize(scene.meshes.size());
        for (size_t i=0;i<ranges.size();++i)
            CHECK(layout.append(scene.meshes[i],ranges[i]));
        vertices.resize(layout.vertices);
        indices.resize(layout.indexBytes);
        encode(scene);
    }

    void encode(const Scene& scene) {
        const bool ok=layout.encode(scene,ranges,vertices.data(),indices.data(),[&](size_t n) {
            CHECK(n && (attributes.empty() || attributes.size()==n));
            attributes.resize(n);
            return attributes.data();
        });
        CHECK(ok);
    }

    // Reconstruct the shader input, including unreferenced vertices, and
    // check the exact draw stream independently of the encoder's table.
    void verify(const Scene& scene) const {
        size_t base=0, next=0, end=0;
        for (size_t i=0;i<ranges.size();++i) {
            const auto& r=ranges[i];
            const auto& m=scene.meshes[i];
            CHECK(r.base==base && r.offset%4==0);
            bool valid=!m.i.empty() && m.i.size()%3==0;
            bool wide=false;
            for (uint32_t index:m.i) {
                valid &= index<m.v.size();
                wide |= index>=65535;
            }
            if (!valid) { CHECK(!r.count); continue; }
            CHECK(r.count==m.i.size() && r.wide==wide);
            CHECK(r.offset>=end && r.offset-end<4);
            CHECK(r.offset+r.count*(wide ? 4 : 2)<=indices.size());
            end=r.offset;
            for (uint32_t index:m.i) {
                if (wide) {
                    uint32_t value;
                    std::memcpy(&value,indices.data()+end,4);
                    CHECK(index==value);
                    end+=4;
                } else {
                    uint16_t value;
                    std::memcpy(&value,indices.data()+end,2);
                    CHECK(index==value);
                    end+=2;
                }
            }
            const size_t first=next;
            for (const Vertex& v:m.v) {
                const auto& p=vertices.at(base++);
                CHECK(p.attribute>=first && p.attribute<=next);
                if (p.attribute==next) ++next;
                const auto& a=attributes.at(p.attribute);
                const Vertex decoded{p.p,a.n,p.u,p.v,a.c,a.mat};
                CHECK(std::memcmp(&v,&decoded,sizeof v)==0);
            }
        }
        CHECK(end==indices.size() && base==vertices.size() && next==attributes.size());
    }
};

void seams() {
    const Vertex a{{-0.f,1,2},{0,0,0},-0.f,-65536.f,{0,0,0},Leaves};
    Mesh m{{a,a,a},{2,1,0}};
    m.v[1].p.y=std::bit_cast<float>(0x7fc12345u);
    m.v[1].u=std::bit_cast<float>(1u);
    m.v[2].v=0.f;
    // Each individual attribute word matters. Include distinct NaN payloads,
    // signed zero, an unknown material and non-adjacent repeats.
    for (int word:{3,4,5,8,9,10,11}) {
        auto bits=std::bit_cast<std::array<uint32_t,12>>(a);
        bits[word]=word==11 ? UINT32_MAX : 0x80000000u;
        m.v.push_back(std::bit_cast<Vertex>(bits));
    }
    for (uint32_t payload:{0x7fc00123u,0x7fc00124u,0x7fc00123u}) {
        Vertex b=a;
        b.c.y=std::bit_cast<float>(payload);
        m.v.push_back(b);
    }
    m.v.push_back(a);
    Scene s;
    s.add({});
    s.add({{a},{}});
    s.add({{}, {0,0,0}});
    s.add({{a},{0,0}});
    s.add({{a},{0,1,0}});
    s.add({{a},{0,0,UINT32_MAX}});
    for (const Scene& empty:{Scene{},s}) {
        Upload none(empty);
        none.verify(empty);
        CHECK(none.indices.empty() && none.attributes.empty() && none.vertices.empty());
    }
    s.add(m);
    s.add({{a},{0,0,0,0}});
    s.add(m);
    Upload u(s);
    u.verify(s);
    CHECK(u.attributes.size()==20 && u.indices.size()==14);
    CHECK(u.vertices[0].attribute==u.vertices[1].attribute && u.vertices[2].attribute==0);
    CHECK(u.vertices[10].attribute==u.vertices[12].attribute && u.vertices[13].attribute==0);
    CHECK(u.vertices[14].attribute==10);
    CHECK(!u.layout.encode(s,u.ranges,u.vertices.data(),u.indices.data(),
                            [](size_t) -> geometry::Attribute* { return nullptr; }));
    geometry::Layout limit{UINT32_MAX-1,0};
    geometry::Range r{};
    CHECK(!limit.append(m,r) && !r.count && !limit.indexBytes);
}

void boundaries() {
    Scene s;
    Mesh m;
    m.v.resize(65537);
    for (uint32_t k=0;k<m.v.size();++k) m.v[k].n.x=float(k);
    for (uint32_t last:{65534u,65535u,65536u,2u}) {
        m.i={last,1,0};
        s.add(m);
    }
    Upload u(s);
    u.verify(s);
    CHECK(u.attributes.size()==4*65537 && u.vertices.back().attribute==4*65537-1);
    CHECK(!u.ranges[0].wide && u.ranges[1].wide && u.ranges[2].wide && !u.ranges[3].wide);
    CHECK(u.ranges[1].offset==8 && u.ranges[2].offset==20 && u.ranges[3].offset==32);
    CHECK(u.indices.size()==38);
}

#ifdef PEARL_TEST_GEOMETRY_SCENE
void city() {
    const auto map=loadMap("assets/pearl.map");
    CHECK(!map.ways.empty());
    Scene s;
    buildTerrain(s,map);
    buildRoads(s,map);
    buildDistricts(s,map);
    buildLandmarks(s,map);
    buildLandscape(s,map);
    buildStreetLife(s,map);
    Fleet fleet;
    buildVehicles(s,fleet);
    const size_t beforeParking=s.meshes.size();
    Motion motion;
    motion.init(map);
    motion.setRoadBarriers(s.barriers);
    applyWorldFixtures(motion,map);
    buildParked(s,fleet,motion.parked());

    using Clock=std::chrono::steady_clock;
    const auto start=Clock::now();
    Upload u(s);
    const auto elapsed=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    u.verify(s);
    const auto again=Clock::now();
    u.encode(s);
    const auto reuse=std::chrono::duration<double,std::milli>(Clock::now()-again).count();
    u.verify(s);
    size_t narrow=0,wide=0,largest=0,valid=0;
    for (size_t i=0;i<u.ranges.size();++i) if (u.ranges[i].count) {
        const auto& r=u.ranges[i];
        if (i==beforeParking) std::printf("Before parking: %u vertices, %zu indices, %zu raw bytes\n",
                                          r.base,narrow+wide,r.base*sizeof(Vertex)+(narrow+wide)*4);
        (r.wide ? wide : narrow)+=r.count;
        largest=std::max(largest,s.meshes[i].v.size());
        ++valid;
    }
    const size_t vb=u.vertices.size()*sizeof(u.vertices[0]), ab=u.attributes.size()*sizeof(u.attributes[0]);
    const size_t raw=u.vertices.size()*sizeof(Vertex)+(narrow+wide)*sizeof(uint32_t);
    const size_t total=vb+ab+u.indices.size();
    std::printf("%zu/%zu meshes, largest %zu vertices, %zu vertices, %zu attributes, %zu short + %zu wide indices\n"
                "%zu vertex + %zu attribute + %zu index bytes (%zu padding) = %zu vs %zu, saved %.2f%%\n"
                "CPU %.2f ms including layout and allocation, %.2f ms reusing output buffers\n",
                valid,s.meshes.size(),largest,u.vertices.size(),u.attributes.size(),narrow,wide,
                vb,ab,u.indices.size(),u.indices.size()-2*narrow-4*wide,total,raw,100.*(1.-double(total)/raw),elapsed,reuse);
    CHECK(valid==s.meshes.size() && total<raw && total<300000000);
}
#endif
} // namespace

int main() {
    seams();
    boundaries();
#ifdef PEARL_TEST_GEOMETRY_SCENE
    city();
#endif
    std::puts("Geometry pack passed: bitwise vertex and index round trip, ranges, alignment and mixed widths");
}
