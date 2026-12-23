// Compares the shipped assets/ambient/recess.pao with the buildings of this build (docs/Recess.md). Mac only: the keys
// are hashes of the exact geometry, which depends on the compiler, so this links the app's own objects.
// Usage: native-recessfile pearl.map recess.pao
#include "scene.hpp"
#include <cstdio>

using namespace pearl;
using namespace pearl::recess;

// Differences that the shipped file is known to have: selected meshes without an entry in each layer, and entries that
// no mesh uses. Zero until the first run on the Mac. Set them from the line that run prints, never higher afterwards,
// and back to zero with the next bake.
constexpr std::array<size_t,3> acceptedMissing{0,0,0}; // canal crossings, districts, landmarks
constexpr size_t acceptedUnused = 0;
constexpr size_t listed = 12; // missing meshes named for each layer

int main(int argc, char** argv) try {
    if (argc != 3) {
        std::fprintf(stderr,"usage: native-recessfile pearl.map recess.pao\n");
        return 2;
    }
    auto map = loadMap(argv[1]);
    require(!map.ways.empty(),"empty map");
    Recess file;
    require(file.load(argv[2]),"recess.pao is missing or invalid");
    Scene scene;
    const auto found = buildCandidates(scene,map);

    // Equal meshes share one entry, so everything is counted once for each key.
    Selection selected;
    std::array<size_t,3> missing{};
    size_t matched = 0;
    for (size_t layer = 0; layer < found.meshes.size(); ++layer) {
        size_t count = 0, vertices = 0, bare = 0;
        for (uint32_t index : found.meshes[layer]) {
            const Mesh& mesh = scene.meshes.at(index);
            const size_t before = selected.size();
            select(selected,mesh);
            if (selected.size() == before) continue;
            ++count;
            vertices += mesh.v.size();
            if (file.lookup(mesh)) continue;
            bare += mesh.v.size();
            if (++missing[layer] > listed) continue;
            const Vec3 p = mesh.v[0].p;
            std::printf("  no entry: %s mesh %u, %zu vertices, %zu indices, first vertex %.3f %.3f %.3f\n",
                        Candidates::names[layer],index,mesh.v.size(),mesh.i.size(),p.x,p.y,p.z);
        }
        require(count,"a layer without selected meshes");
        matched += count-missing[layer];
        std::printf("%s: %zu selected, %zu matched, %zu without an entry (%zu of %zu vertices)\n",
                    Candidates::names[layer],count,count-missing[layer],missing[layer],bare,vertices);
    }
    const size_t unused = file.size()-matched;
    std::printf("recess.pao: %zu entries, %zu matched, %zu unused\n",file.size(),matched,unused);
    if (missing == acceptedMissing && unused == acceptedUnused) {
        std::puts("Shipped recess file passed");
        return 0;
    }
    const bool worse = missing[0] > acceptedMissing[0] || missing[1] > acceptedMissing[1] ||
                       missing[2] > acceptedMissing[2] || unused > acceptedUnused;
    std::fprintf(stderr,"FAIL found acceptedMissing{%zu,%zu,%zu} acceptedUnused = %zu, accepted {%zu,%zu,%zu} and %zu\n",
                 missing[0],missing[1],missing[2],unused,
                 acceptedMissing[0],acceptedMissing[1],acceptedMissing[2],acceptedUnused);
    std::fputs(worse ? "Buildings changed after the bake and lost their corner shading. Bake recess.pao again.\n"
                     : "The file fits better than before. Lower the accepted numbers in tests/native-recessfile.cpp.\n",stderr);
    return 1;
} catch (const std::exception& e) {
    std::fprintf(stderr,"FAIL recess file: %s\n",e.what());
    return 1;
}
