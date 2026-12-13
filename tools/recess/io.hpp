#pragma once
#include "Recess.hpp"
#include <map>
#include <stdexcept>

namespace pearl::recess {
inline bool opaque(uint32_t mat) {
    return mat == Stucco || mat == Concrete || mat == Stone ||
           mat == Tile || mat == Wood || mat == Metal;
}

inline void require(bool ok, const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}

struct Point { Vec3 p, n; uint32_t mat; };
struct Packed { std::vector<Point> v; std::vector<uint32_t> i; };
struct DumpHeader { char magic[8]; uint32_t count, vertices, indices; };
static_assert(sizeof(Point) == 28 && sizeof(DumpHeader) == 20);
constexpr uint32_t maxIndices = 1u << 25;

// Retain *all* vertices and indices of each selected mesh. Filtering individual
// triangles before serialisation would break both the key and vertex offsets.
inline void validate(const auto& mesh) {
    require(validShape(mesh.v.size(), mesh.i.size()), "invalid mesh size");
    for (const auto& v : mesh.v)
        require(v.mat < Count && std::abs(v.p.x) <= 100000 && std::abs(v.p.y) <= 100000 &&
                std::abs(v.p.z) <= 100000 && std::abs(dot(v.n,v.n) - 1) < .01f,
                "invalid position, normal or material");
    for (auto i : mesh.i) require(i < mesh.v.size(), "index outside vertex array");
}

using Selection = std::map<Key, const Mesh*>;
inline void select(Selection& selected, const Mesh& m) {
    if (m.i.empty() || std::none_of(m.v.begin(), m.v.end(),
                                    [](const auto& v){ return opaque(v.mat); })) return;
    validate(m);
    selected.emplace(key(m), &m);
}

inline void put(std::ofstream& file, const void* data, size_t size) {
    file.write(static_cast<const char*>(data), size);
}
inline std::ofstream output(const std::string& path) {
    std::ofstream f;
    f.exceptions(std::ios::failbit | std::ios::badbit);
    f.open(path, std::ios::binary);
    return f;
}

inline DumpHeader writeDump(const std::string& path, const Selection& selected) {
    require(!selected.empty() && selected.size() <= maxMeshes, "invalid mesh count");
    DumpHeader h{{'P','R','M','E','S','H','0','1'}, uint32_t(selected.size()), 0, 0};
    for (auto [k, m] : selected) {
        require(k.valid() && k.vertices <= maxVertices - h.vertices &&
                k.indices <= maxIndices - h.indices, "mesh dump too large");
        h.vertices += k.vertices;
        h.indices += k.indices;
    }
    auto f = output(path);
    put(f, &h, sizeof h);
    std::vector<Point> points;
    for (auto [k, m] : selected) {
        points.clear();
        points.reserve(m->v.size());
        for (const auto& v : m->v) points.push_back({v.p, v.n, v.mat});
        put(f, &k, sizeof k);
        put(f, points.data(), points.size() * sizeof(Point));
        put(f, m->i.data(), m->i.size() * sizeof(uint32_t));
    }
    f.close();
    return h;
}

struct Record {
    Key k{};
    Packed mesh;
    std::vector<uint8_t> bytes;
    size_t probes = 0;
};

inline std::vector<Record> readDump(const std::string& path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    std::streamoff length = f.tellg();
    require(length >= std::streamoff(sizeof(DumpHeader)), "missing or short mesh dump");
    f.seekg(0);
    auto get = [&](void* p, size_t n) {
        require(bool(f.read(static_cast<char*>(p), n)), "truncated mesh dump");
    };
    DumpHeader h{};
    get(&h, sizeof h);
    require(!std::memcmp(h.magic, "PRMESH01", 8) && h.count && h.count <= maxMeshes &&
            h.vertices <= maxVertices && h.indices <= maxIndices &&
            uint64_t(length) == sizeof h + sizeof(Key)*h.count + sizeof(Point)*h.vertices +
                                sizeof(uint32_t)*h.indices, "invalid mesh header or file size");
    std::vector<Record> records(h.count);
    Key prev{};
    for (auto& r : records) {
        auto& k = r.k;
        get(&k, sizeof k);
        require(k.valid() && prev < k && k.vertices <= h.vertices && k.indices <= h.indices,
                "invalid or duplicate mesh key");
        prev = k;
        h.vertices -= k.vertices;
        h.indices -= k.indices;
        auto& m = r.mesh;
        m.v.resize(k.vertices);
        m.i.resize(k.indices);
        get(m.v.data(), sizeof(Point)*k.vertices);
        get(m.i.data(), sizeof(uint32_t)*k.indices);
        validate(m);
        require(key(m) == k, "mesh fingerprint mismatch");
    }
    require(!h.vertices && !h.indices, "mesh totals mismatch");
    return records;
}

inline void writeAsset(const std::string& path, const std::vector<Record>& records) {
    Header h{{'P','R','E','C','A','O','0','1'}, uint32_t(records.size()), 0, seed};
    for (const auto& r : records) {
        require(r.k.vertices == r.bytes.size(), "missing visibility");
        h.bytes += r.k.vertices;
        h.checksum = checksum(checksum(h.checksum, &r.k, sizeof r.k), r.bytes.data(), r.bytes.size());
    }
    auto f = output(path);
    put(f, &h, sizeof h);
    for (const auto& r : records) {
        put(f, &r.k, sizeof r.k);
        put(f, r.bytes.data(), r.bytes.size());
    }
    f.close();
}
} // namespace pearl::recess
