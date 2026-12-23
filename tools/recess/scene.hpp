#pragma once
// The meshes that carry baked visibility, for the exporter and for the check of the shipped file.
#include "CanalArch.hpp"
#include "World.hpp"
#include "io.hpp"
#include <array>
#include <set>

namespace pearl::recess {
struct Candidates {
    static constexpr std::array<const char*,3> names{"canal crossings","districts","landmarks"};
    std::array<std::set<uint32_t>,3> meshes; // indices into Scene::meshes; a shared mesh counts for the first layer
    std::set<uint32_t> all;
    void add(size_t layer, uint32_t mesh) { if (all.insert(mesh).second) meshes[layer].insert(mesh); }
};

// Runs the scene builders in app order and stops before Landscape, which only adds meshes that are not selected.
inline Candidates buildCandidates(Scene& scene, const MapData& map) {
    namespace canal = pearl::terrain_detail::canal;
    Candidates found;
    buildTerrain(scene, map);
    // CanalArch::Kit places exactly one deck and two pairs of faces at
    // the mapped midpoint. Never select a terrain chunk by material alone.
    for (const Way& w : map.ways) {
        if (!canal::crossing(w.id) || w.pts.size() < 2) continue;
        Vec3 mid = (w.pts.front() + w.pts.back()) * .5f;
        unsigned deck = 0, close = 0, far = 0;
        for (const auto& o : scene.objects) {
            if (length(o.p - mid) >= .001f) continue;
            if (o.nearD == 0 && o.farD == canal::detailRange) ++close;
            else if (o.nearD == canal::detailRange && o.farD > canal::detailRange) ++far;
            else if (o.nearD == 0 && o.farD > canal::detailRange) ++deck;
            else continue;
            found.add(0, o.mesh);
        }
        require(deck == 1 && close == 2 && far == 2, "unrecognised canal crossing layout");
    }
    buildRoads(scene, map);
    size_t first = scene.objects.size();
    buildDistricts(scene, map);
    for (size_t i = first; i < scene.objects.size(); ++i) found.add(1, scene.objects[i].mesh);
    first = scene.objects.size();
    buildLandmarks(scene, map);
    for (size_t i = first; i < scene.objects.size(); ++i) found.add(2, scene.objects[i].mesh);
    return found;
}
} // namespace pearl::recess
