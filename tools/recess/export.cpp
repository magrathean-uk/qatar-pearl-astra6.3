// Link the app's world objects. Rebuilding procedural geometry with a different
// compiler or maths library can change the least significant bits of a mesh.
#include "io.hpp"
#include "CanalArch.hpp"
#include "World.hpp"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <set>

using namespace pearl;
using namespace pearl::recess;
namespace canal = pearl::terrain_detail::canal;

int main(int argc, char** argv) try {
    if (argc != 3) {
        std::fprintf(stderr, "usage: export pearl.map recess.mesh\n");
        return 2;
    }
    auto start = std::chrono::steady_clock::now();
    auto map = loadMap(argv[1]);
    require(!map.ways.empty(), "empty map");
    Scene scene;
    buildTerrain(scene, map);
    // CanalArch::Kit places exactly one deck and two pairs of faces at
    // the mapped midpoint. Never select a terrain chunk by material alone.
    std::set<uint32_t> ids;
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
            ids.insert(o.mesh);
        }
        require(deck == 1 && close == 2 && far == 2, "unrecognised canal crossing layout");
    }
    size_t bridges = ids.size();
    buildRoads(scene, map);
    size_t first = scene.objects.size();
    buildDistricts(scene, map);
    buildLandmarks(scene, map);
    for (size_t i = first; i < scene.objects.size(); ++i) ids.insert(scene.objects[i].mesh);

    Selection selected;
    for (auto index : ids) select(selected, scene.meshes.at(index));
    auto h = writeDump(argv[2], selected);
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::printf("%zu canal templates, %zu static candidates, %u distinct meshes, %u vertices, "
                "%u triangles, %ju bytes in %.3f s\n", bridges, ids.size(), h.count, h.vertices,
                h.indices / 3, std::filesystem::file_size(argv[2]), secs);
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "recess export: %s\n", e.what());
    return 1;
}
