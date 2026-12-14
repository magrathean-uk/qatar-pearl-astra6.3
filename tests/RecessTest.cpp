#include "io.hpp"
#include <cassert>
#include <cstdio>
#include <iterator>

using namespace pearl;
using namespace pearl::recess;

static void quad(Mesh& m, Vec3 p, Vec3 a, Vec3 b, Material mat) {
    uint32_t i = uint32_t(m.v.size());
    for (auto q : {p, p+a, p+a+b, p+b}) m.v.push_back({q, unit(cross(a,b)), 0,0, {}, mat});
    m.i.insert(m.i.end(), {i,i+1,i+2,i,i+2,i+3});
}

static Mesh plate(float size = .4f) {
    Mesh m;
    quad(m, {}, {0,0,size}, {size,0,0}, Stucco);
    return m;
}
static Mesh corner(float size) {
    auto m = plate(size);
    quad(m, {}, {0,2,0}, {0,0,2}, Stone);
    quad(m, {}, {2,0,0}, {0,2,0}, Concrete);
    return m;
}
static Mesh lintel(float height) {
    auto m = plate();
    quad(m, {-3,height,-3}, {6,0,0}, {0,0,6}, Wood);
    return m;
}

static std::vector<Mesh> examples() {
    auto flat = plate();
    quad(flat, {}, {0,0,.4f}, {.4f,0,0}, Tile);
    quad(flat, {0,.007f,0}, {.4f,0,0}, {0,0,.4f}, Stone);
    auto seam = corner(.4f);
    quad(seam, {}, {0,0,.12f}, {.7f,0,0}, Metal);
    seam.v[12].u = 1;
    auto ignored = plate();
    for (auto mat : {Leaves, Bark, Lamp, Sign, Glass, Facade, Pavers, Asphalt, Water, Paint})
        quad(ignored, {-1,.1f,-1}, {2,0,0}, {0,0,2}, mat);
    auto moved = corner(.4f);
    for (auto& v : moved.v) v.p += Vec3{1375,8,-1200};
    auto smooth = plate();
    for (auto& v : smooth.v) v.n = unit({-.5f,.86f,0});
    return {flat, corner(.4f), corner(30), lintel(.09f), lintel(1.1f), lintel(2.3f),
            seam, ignored, moved, smooth};
}

static void fixture(const std::string& dir) {
    const auto meshes = examples();
    Selection selected;
    for (auto& m : meshes) select(selected,m);
    auto copy = meshes[0];
    copy.v[0].u = 3; copy.v[1].c = {1,0,1};
    select(selected,copy);
    Mesh leaf;
    quad(leaf, {}, {1,0,0}, {0,1,0}, Leaves);
    select(selected,leaf);
    assert(selected.size() == meshes.size());
    writeDump(dir+"/sample.mesh",selected);
}

static std::string contents(const std::string& file) {
    std::ifstream in(file, std::ios::binary);
    assert(in);
    return {std::istreambuf_iterator<char>(in), {}};
}

static void invalid(const std::string& dir) {
    auto path = dir+"/bad";
    auto asset = contents(dir+"/a.pao");
    auto dump = contents(dir+"/sample.mesh");
    auto checkBad = [&](const std::string& data, bool isAsset) {
        auto f = output(path);
        put(f, data.data(), data.size());
        f.close();
        if (isAsset) {
            Recess ao;
            assert(ao.load(dir+"/a.pao"));
            assert(!ao.load(path) && !ao.size() && !ao.lookup(corner(.4f)));
        } else {
            bool failed = false;
            try { (void)readDump(path); } catch (const std::runtime_error&) { failed = true; }
            assert(failed);
        }
    };
    for (bool isAsset : {true,false}) {
        auto& good = isAsset ? asset : dump;
        checkBad(good.substr(0,4), isAsset);
        checkBad(good.substr(0,good.size()-1), isAsset);
        checkBad(good+"x", isAsset);
        size_t keyOffset = isAsset ? sizeof(Header) : sizeof(DumpHeader);
        for (size_t at : {size_t(0),size_t(7),size_t(8),size_t(12),
                          keyOffset,keyOffset+8,good.size()-1}) {
            auto bad = good;
            bad[at] ^= 0x40;
            checkBad(bad, isAsset);
        }
    }
    // A matching checksum cannot legitimise duplicate records.
    Key first{};
    std::memcpy(&first, asset.data()+sizeof(Header), sizeof first);
    auto item = asset.substr(sizeof(Header), sizeof(Key)+first.vertices);
    auto payload = item+item;
    Header h{};
    std::memcpy(&h, asset.data(), sizeof h);
    h.count = 2; h.bytes = first.vertices*2;
    h.checksum = checksum(seed, payload.data(), payload.size());
    checkBad(std::string(reinterpret_cast<const char*>(&h), sizeof h)+payload, true);
    for (size_t at : {size_t(0), sizeof(Vec3), 2*sizeof(Vec3)}) {
        auto bad = dump;
        std::memset(bad.data()+sizeof(DumpHeader)+sizeof(Key)+at, 0xff, 4);
        checkBad(bad, false);
    }
    auto bad = dump;
    bad.back() = char(0xff);
    checkBad(bad, false);
}

static void verify(const std::string& dir) {
    Recess ao;
    auto m = examples();
    assert(!ao.load(dir+"/absent") && !ao.lookup(m[0]));
    assert(ao.load(dir+"/a.pao") && ao.size() == m.size());
    auto value = [&](size_t i, size_t v = 0) {
        auto p = ao.lookup(m[i]);
        assert(p && v < m[i].v.size());
        return int(p[v]);
    };
    for (auto i : {0,7,9}) for (size_t j = 0; j < m[i].v.size(); ++j) assert(value(i,j) == 255);
    std::printf("flat %d, corner %d, large %d, lintel near/mid/beyond %d/%d/%d\n",
                value(0),value(1),value(2),value(3),value(4),value(5));
    assert(value(1) < 100 && value(1,2) > value(1)+50);
    assert(value(2) > 245);
    assert(value(3) < 25 && value(4) > 100 && value(4) < 250 && value(5) == 255);
    assert(value(6) == value(6,12) && value(6) < 130);
    assert(std::abs(value(8)-value(1)) <= 2);
    auto changed = m[1];
    changed.v[0].v = 42; changed.v[2].c = {1,0,0};
    assert(ao.lookup(changed) == ao.lookup(m[1]));
    changed.v[0].p.x = -0.f;
    assert(!ao.lookup(changed));
    changed = m[1]; changed.v[1].n.y = std::nextafter(1.f, 0.f);
    assert(!ao.lookup(changed));
    changed = m[1]; changed.v[1].mat = Metal;
    assert(!ao.lookup(changed));
    changed = m[1]; std::swap(changed.i[0],changed.i[1]);
    assert(!ao.lookup(changed));
    assert(!ao.lookup(Mesh{}));
    invalid(dir);
}

// Optional end-to-end check for a real stage made on the same host.
static void checkMap(const std::string& dir) {
    auto records = readDump(dir+"/recess.mesh");
    Recess ao;
    assert(ao.load(dir+"/smoke.pao") && ao.size() == records.size());
    size_t protectedVertices = 0, shaded = 0;
    for (auto& record : records) {
        Mesh m;
        m.i = std::move(record.mesh.i);
        for (auto& v : record.mesh.v) m.v.push_back({v.p,v.n,0,0,{},v.mat});
        auto values = ao.lookup(m);
        assert(values);
        for (size_t i = 0; i < m.v.size(); ++i) {
            if (!opaque(m.v[i].mat)) {
                assert(values[i] == 255);
                ++protectedVertices;
            }
            shaded += values[i] < 255;
        }
    }
    assert(shaded && protectedVertices);
    std::printf("Matched %zu map meshes, %zu excluded vertices neutral, %zu shaded\n",
                ao.size(),protectedVertices,shaded);
}

int main(int argc, char** argv) {
    assert(argc == 3);
    std::string mode = argv[1];
    if (mode == "fixture") fixture(argv[2]);
    else if (mode == "verify") verify(argv[2]);
    else if (mode == "map") checkMap(argv[2]);
    else return 2;
}
