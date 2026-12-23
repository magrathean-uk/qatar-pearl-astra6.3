// Link the app's world objects. Rebuilding procedural geometry with a different
// compiler or maths library can change the least significant bits of a mesh.
#include "scene.hpp"
#include <chrono>
#include <cstdio>
#include <filesystem>

using namespace pearl;
using namespace pearl::recess;

int main(int argc, char** argv) try {
    if (argc != 3) {
        std::fprintf(stderr, "usage: export pearl.map recess.mesh\n");
        return 2;
    }
    auto start = std::chrono::steady_clock::now();
    auto map = loadMap(argv[1]);
    require(!map.ways.empty(), "empty map");
    Scene scene;
    const auto found = buildCandidates(scene, map);

    Selection selected;
    for (auto index : found.all) select(selected, scene.meshes.at(index));
    auto h = writeDump(argv[2], selected);
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::printf("%zu canal templates, %zu static candidates, %u distinct meshes, %u vertices, "
                "%u triangles, %ju bytes in %.3f s\n", found.meshes[0].size(), found.all.size(), h.count, h.vertices,
                h.indices / 3, std::filesystem::file_size(argv[2]), secs);
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "recess export: %s\n", e.what());
    return 1;
}
