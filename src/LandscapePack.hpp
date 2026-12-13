#pragma once
// Private finalisation of a completed landscape layer. See docs/LandscapePack.md.
#include "Landscape.hpp"
#include <algorithm>
#include <cstring>
#include <span>
#include <string_view>
#include <type_traits>
#include <unordered_map>

namespace pearl::landscape::pack {

inline void compact(Mesh& mesh) {
  // All 48 bytes are initialised fields. Keep signed zero, normal, tint,
  // material and UV seams distinct, even when positions coincide.
  static_assert(std::is_trivially_copyable_v<Vertex> && sizeof(Vertex) == 11 * sizeof(float) + sizeof(uint32_t));
  const size_t n = mesh.v.size();
  if (n < 2 || n > UINT32_MAX) return;
  std::vector<uint32_t> remap(n);
  uint32_t kept = 0;
  {
    // Views refer to the original storage only until the table is destroyed.
    std::unordered_map<std::string_view, uint32_t> first;
    first.reserve(n);
    for (size_t i = 0; i < n; ++i) {
      const Vertex& v = mesh.v[i];
      // NightLights averages distinct used bulb vertices. Preserve their multiplicity.
      if (v.mat == Lamp) { remap[i] = kept++; continue; }
      std::string_view bytes(reinterpret_cast<const char*>(&v), sizeof v);
      auto [it, inserted] = first.try_emplace(bytes, kept);
      remap[i] = it->second;
      if (inserted) ++kept;
    }
  }
  if (kept == n || std::any_of(mesh.i.begin(), mesh.i.end(), [n](uint32_t i) { return i >= n; })) return;
  // First occurrences in storage order, including unindexed bound witnesses.
  size_t dst = 0;
  for (size_t i = 0; i < n; ++i) if (remap[i] == dst) {
    if (dst != i) std::memcpy(&mesh.v[dst], &mesh.v[i], sizeof(Vertex));
    ++dst;
  }
  mesh.v.resize(kept);
  for (uint32_t& i : mesh.i) i = remap[i];
}

struct Layer {
  size_t firstMesh;
  LandscapeStats stats;
  std::vector<uint32_t> poles;

  void pack(Scene& scene) const {
    // Only gateway poles yielded repeats without a parallel layout contract.
    // Avoid hashing the much larger, already shared plant and far meshes.
    auto added = std::span(scene.meshes).subspan(firstMesh, stats.meshes);
    for (uint32_t id : poles) compact(added[id - firstMesh]);
    // The builders move vectors straight into Scene. Apply Geo::finish's
    // spare-capacity policy here, independently of the upload byte count.
    for (Mesh& m : added) {
      if (m.v.capacity() > m.v.size() + m.v.size() / 8) m.v.shrink_to_fit();
      if (m.i.capacity() > m.i.size() + m.i.size() / 8) m.i.shrink_to_fit();
    }
  }
};

Layer populate(Scene&, const MapData&);
}  // namespace pearl::landscape::pack
