#pragma once
// Host side only. Optional per-mesh ambient visibility, in original vertex order.
#include "Pearl.hpp"
#include <algorithm>
#include <bit>
#include <compare>
#include <cstring>
#include <fstream>
#include <limits>
#include <utility>

namespace pearl {
namespace recess {
static_assert(std::endian::native == std::endian::little && std::numeric_limits<float>::is_iec559);
constexpr uint32_t maxMeshes = 65536, maxVertices = 1u << 24;
inline bool validShape(size_t vertices, size_t indices) {
    return vertices >= 3 && vertices <= (1u << 20) &&
           indices >= 3 && indices <= (1u << 22) && indices % 3 == 0;
}
struct Key {
    uint32_t vertices, indices;
    uint64_t hash;
    auto operator<=>(const Key&) const = default;
    bool valid() const { return validShape(vertices,indices); }
};
struct Header {
    char magic[8];
    uint32_t count, bytes;
    uint64_t checksum;
};
static_assert(sizeof(Key) == 16 && sizeof(Header) == 24);

// Hash the ordered binary32 and uint32 words directly. No padding, UVs, tint,
// scene IDs or instance state. The dump and the unmodified host Mesh share this.
inline Key key(const auto& mesh) {
    uint64_t h = 0x243f6a8885a308d3ull;
    auto word = [&](uint32_t x) {
        h = std::rotl(h ^ x, 27) * 0x9e3779b185ebca87ull;
    };
    auto vector = [&](Vec3 v) {
        word(std::bit_cast<uint32_t>(v.x));
        word(std::bit_cast<uint32_t>(v.y));
        word(std::bit_cast<uint32_t>(v.z));
    };
    for (const auto& v : mesh.v) { vector(v.p); vector(v.n); word(v.mat); }
    for (uint32_t i : mesh.i) word(i);
    return {uint32_t(mesh.v.size()), uint32_t(mesh.i.size()), h};
}

constexpr uint64_t seed = 14695981039346656037ull;
inline uint64_t checksum(uint64_t h, const void* data, size_t bytes) {
    auto p = static_cast<const unsigned char*>(data);
    for (size_t i = 0; i < bytes; ++i) h = (h ^ p[i]) * 1099511628211ull;
    return h;
}
} // namespace recess

class Recess {
    struct Entry { recess::Key key; uint32_t offset; };
    std::vector<Entry> entries;
    std::vector<uint8_t> visibility;

    bool read(const std::string& path) {
        using namespace recess;
        std::ifstream in(path, std::ios::binary | std::ios::ate);
        const std::streamoff bytes = in.tellg();
        Header h{};
        if (bytes < std::streamoff(sizeof h) || !in.seekg(0) ||
            !in.read(reinterpret_cast<char*>(&h), sizeof h) ||
            std::memcmp(h.magic, "PRECAO01", 8) || !h.count || h.count > maxMeshes ||
            h.bytes < 3 * h.count || h.bytes > maxVertices ||
            uint64_t(bytes) != sizeof h + sizeof(Key) * h.count + h.bytes) return false;
        entries.reserve(h.count);
        visibility.resize(h.bytes);
        uint32_t offset = 0;
        uint64_t sum = seed;
        for (uint32_t i = 0; i < h.count; ++i) {
            Key k{};
            if (!in.read(reinterpret_cast<char*>(&k), sizeof k) || !k.valid() ||
                (i && k <= entries.back().key) || k.vertices > h.bytes - offset) return false;
            auto p = visibility.data() + offset;
            if (!in.read(reinterpret_cast<char*>(p), k.vertices)) return false;
            sum = checksum(checksum(sum, &k, sizeof k), p, k.vertices);
            entries.push_back({k, offset});
            offset += k.vertices;
        }
        return offset == h.bytes && sum == h.checksum;
    }

public:
    // A failed reload clears previous data too. No allocations during upload.
    bool load(const std::string& path) noexcept {
        *this = {};
        try {
            Recess file;
            if (!file.read(path)) return false;
            *this = std::move(file);
            return true;
        } catch (...) { return false; }
    }
    size_t size() const { return entries.size(); }
    // Returns mesh.v.size() bytes owned by this file, or nullptr for neutral.
    const uint8_t* lookup(const Mesh& mesh) const {
        if (entries.empty() || !recess::validShape(mesh.v.size(),mesh.i.size())) return nullptr;
        // Most non-architectural meshes miss on counts alone.
        auto less = [](const Entry& e, recess::Key k) { return e.key < k; };
        recess::Key shape{uint32_t(mesh.v.size()), uint32_t(mesh.i.size()), 0};
        auto it = std::lower_bound(entries.begin(), entries.end(), shape, less);
        if (it == entries.end() || it->key.vertices != shape.vertices ||
            it->key.indices != shape.indices) return nullptr;
        auto k = recess::key(mesh);
        it = std::lower_bound(it, entries.end(), k, less);
        return it != entries.end() && it->key == k ? visibility.data() + it->offset : nullptr;
    }
};
} // namespace pearl
