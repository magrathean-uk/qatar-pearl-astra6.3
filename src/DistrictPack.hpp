#pragma once
// Exact in-mesh vertex welding for one district generation. See docs/DistrictPack.md.
#include "Pearl.hpp"
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace pearl::districts {

struct PackStats { size_t meshes = 0, packed = 0, removed = 0, bytes = 0; };

namespace pack_detail {
inline uint64_t hash(const Vertex& v) {
  uint64_t w[6];
  std::memcpy(w, &v, sizeof w);
  uint64_t h = 0x9E3779B97F4A7C15ull;
  for (uint64_t x : w) h = (h ^ x) * 0xFF51AFD7ED558CCDull;
  return h ^ (h >> 31);
}
inline bool same(const Vertex& a, const Vertex& b) { return std::memcmp(&a, &b, sizeof(Vertex)) == 0; }
}  // namespace pack_detail

// Points every index at the first vertex in storage order with the identical
// 48 bytes and drops a later copy only when an index used it. Every vertex no
// index uses stays where it was relative to the others, duplicates included,
// so bounds points and LOD anchors survive. Signed zeros, NaN payloads, UV,
// colour and material seams stay distinct. Index count, order and winding are
// unchanged and every index position selects byte-identical data. Meshes with
// Water or Lamp vertices or any out-of-range index are left alone. Returns the
// number of vertices removed. table and remap are scratch reused across meshes.
inline size_t weld(Mesh& mesh, std::vector<uint32_t>& table, std::vector<uint32_t>& remap) {
  static_assert(std::is_trivially_copyable_v<Vertex> && sizeof(Vertex) == 6 * sizeof(uint64_t));
  const size_t n = mesh.v.size();
  if (n < 2 || n >= UINT32_MAX || mesh.i.empty()) return 0;
  for (const Vertex& v : mesh.v) if (v.mat == Water || v.mat == Lamp) return 0;
  remap.assign(n, 0);
  for (uint32_t i : mesh.i) {
    if (i >= n) return 0;
    remap[i] = 1;  // used; replaced by the new slot below
  }
  size_t cap = 16;
  while (cap < 2 * n) cap <<= 1;
  table.assign(cap, UINT32_MAX);
  uint32_t kept = 0;
  for (size_t i = 0; i < n; ++i) {
    const Vertex& v = mesh.v[i];
    const bool used = remap[i] != 0;
    for (size_t s = pack_detail::hash(v) & (cap - 1);; s = (s + 1) & (cap - 1)) {
      const uint32_t t = table[s];
      if (t == UINT32_MAX) { table[s] = uint32_t(i); remap[i] = kept++; break; }
      if (pack_detail::same(mesh.v[t], v)) { remap[i] = used ? remap[t] : kept++; break; }
    }
  }
  if (kept == n) return 0;
  // A kept vertex's slot equals the number kept before it; a dropped one points lower.
  for (size_t i = 0, dst = 0; i < n; ++i)
    if (remap[i] == dst) {
      if (dst != i) std::memcpy(&mesh.v[dst], &mesh.v[i], sizeof(Vertex));
      ++dst;
    }
  mesh.v.resize(kept);
  for (uint32_t& i : mesh.i) i = remap[i];
  if (mesh.v.capacity() > mesh.v.size() + mesh.v.size() / 8) mesh.v.shrink_to_fit();  // Geo::finish's rule
  return n - kept;
}

// Welds meshes [firstMesh, end) in place. Mesh IDs, mesh order, objects and
// barriers are untouched, so DistrictReuse sees the same identities. A
// firstMesh at or past the end does nothing. A second call is a no-op.
inline PackStats packMeshes(Scene& scene, size_t firstMesh) {
  PackStats r;
  std::vector<uint32_t> table, remap;
  for (size_t k = firstMesh; k < scene.meshes.size(); ++k) {
    ++r.meshes;
    if (const size_t gone = weld(scene.meshes[k], table, remap)) ++r.packed, r.removed += gone;
  }
  r.bytes = r.removed * sizeof(Vertex);
  return r;
}

}  // namespace pearl::districts
