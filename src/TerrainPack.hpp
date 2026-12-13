#pragma once
// Private exact vertex packing for finished terrain ground chunks. See docs/TerrainPack.md.
#include "Pearl.hpp"
#include <cstring>
#include <span>
#include <type_traits>
#include <vector>

namespace pearl::terrain_pack {

struct Result { size_t meshes = 0, packed = 0, removed = 0; };

namespace detail {
inline uint64_t hash(const Vertex& v) {
  uint32_t w[12];
  std::memcpy(w, &v, sizeof w);
  uint64_t h = 0x9E3779B97F4A7C15ull;
  for (uint32_t x : w) h = (h ^ x) * 0x100000001B3ull, h ^= h >> 29;
  return h;
}
inline bool same(const Vertex& a, const Vertex& b) { return std::memcmp(&a, &b, sizeof(Vertex)) == 0; }
}  // namespace detail

// Maps every vertex to the first earlier vertex with the identical 48 bytes and
// drops the later copies. Signed zeros, NaN payloads, UV and colour seams stay
// distinct. Unique unreferenced vertices remain. Triangle order and winding are
// untouched: each index position still selects a byte-identical vertex.
// Meshes with Water or Lamp vertices, or with any out-of-range index, are left
// alone. Returns the number of vertices removed.
inline size_t compact(Mesh& mesh, std::vector<uint32_t>& table, std::vector<uint32_t>& remap) {
  static_assert(std::is_trivially_copyable_v<Vertex> && sizeof(Vertex) == 12 * sizeof(uint32_t));
  const size_t n = mesh.v.size();
  if (n < 2 || n >= UINT32_MAX) return 0;
  for (const Vertex& v : mesh.v) if (v.mat == Water || v.mat == Lamp) return 0;
  for (uint32_t i : mesh.i) if (i >= n) return 0;
  size_t cap = 16;
  while (cap < 2 * n) cap <<= 1;
  table.assign(cap, UINT32_MAX);
  remap.resize(n);
  uint32_t kept = 0;
  for (size_t i = 0; i < n; ++i) {
    const Vertex& v = mesh.v[i];
    for (size_t s = detail::hash(v) & (cap - 1);; s = (s + 1) & (cap - 1)) {
      if (table[s] == UINT32_MAX) {  // first occurrence: its new slot is kept, in storage order
        table[s] = uint32_t(i);
        remap[i] = kept++;
        break;
      }
      if (detail::same(mesh.v[table[s]], v)) { remap[i] = remap[table[s]]; break; }
    }
  }
  if (kept == n) return 0;
  // remap of a first occurrence is increasing, so copying down never overwrites an unread one.
  for (size_t i = 0, dst = 0; i < n; ++i)
    if (remap[i] == dst) {
      if (dst != i) std::memcpy(&mesh.v[dst], &mesh.v[i], sizeof(Vertex));
      ++dst;
    }
  mesh.v.resize(kept);
  for (uint32_t& i : mesh.i) i = remap[i];
  // Geo::finish's spare-capacity rule.
  if (mesh.v.capacity() > mesh.v.size() + mesh.v.size() / 8) mesh.v.shrink_to_fit();
  return n - kept;
}

// Packs a contiguous run of freshly flushed ground chunks. Mesh IDs, order,
// instances and the index arrays' lengths do not change.
inline Result pack(std::span<Mesh> meshes) {
  Result r;
  std::vector<uint32_t> table, remap;
  for (Mesh& m : meshes) {
    ++r.meshes;
    if (size_t k = compact(m, table, remap)) { ++r.packed; r.removed += k; }
  }
  return r;
}

}  // namespace pearl::terrain_pack
