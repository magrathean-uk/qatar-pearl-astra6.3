#!/bin/bash
# Linux. Disable only the nine surveyed surfaces and compare the entire road output.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-alhambrastone.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Isrc src/Roads.cpp src/Map.cpp -x c++ - -o "$out/check" <<'CPP'
#include "Roads.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace pearl;
bool stone(const Vertex& v) {
    return v.mat==Asphalt && v.c.x==.50f && v.c.y==.495f && std::abs(v.c.z-.485f)<.014f;
}
int main() {
    auto map=loadMap("assets/pearl.map");
    Scene laid,plain;
    buildRoads(laid,map);
    struct Site { long long id; float x,z; unsigned seen=0; };
    Site sites[]={{251387765,140,56},{251387767,141,79},{251387768,108.4f,63},
                  {489627505,178.9f,74},{1027464934,170,82},{1027464935,180,80.4f},
                  {251387773,159,170},{251387774,85,202},{1027464936,160,94},
                  {0,140,60},{0,77,57},{0,206,80},{0,99,329},{0,187,201},{0,63,180}};
    int found=0;
    for (auto& w:map.ways) for (auto& s:sites)
        if (s.id && w.id==s.id && w.get("pearl")=="road") {
            assert(w.get("surface")=="paving_stones");
            w.tags["surface"]="asphalt";
            ++found;
        }
    assert(found==9);
    buildRoads(plain,map);
    assert(laid.objects.size()==plain.objects.size() && laid.meshes.size()==plain.meshes.size());
    unsigned changed=0,patches=0,splits=0;
    for (size_t j=0;j<laid.objects.size();++j) {
        auto& o=laid.objects[j];
        auto& old=plain.objects[j];
        assert(o.mesh==old.mesh && length(o.p-old.p)==0 && o.nearD==old.nearD && o.farD==old.farD);
        const auto& a=laid.meshes[o.mesh];
        const auto& b=plain.meshes[o.mesh];
        // A corner shared by two different finishes needs two tint values.
        // Compare the submitted triangles in order, independently of indexing.
        assert(a.i.size()==b.i.size() && a.v.size()>=b.v.size());
        splits+=a.v.size()-b.v.size();
        for (size_t k=0;k<a.i.size();++k) {
            Vertex v=a.v[a.i[k]];
            auto& before=b.v[b.i[k]];
            assert(!stone(before));
            if (stone(v)) {
                auto p=v.p+o.p;
                assert(p.x>75 && p.x<200 && p.z>45 && p.z<290 && std::abs(p.y)<.004f);
                assert(std::abs(4*v.u-p.x)<.001f && std::abs(4*v.v-p.z)<.001f);
                ++changed;
                patches+=p.y>.002f;
                v.c=before.c;
            }
            assert(std::memcmp(&v,&before,sizeof v)==0);
        }
        for (size_t k=0;k<a.i.size();k+=3) {
            auto& v=a.v[a.i[k]];
            auto& w=a.v[a.i[k+1]];
            auto& u=a.v[a.i[k+2]];
            assert(stone(v)==stone(w) && stone(v)==stone(u));
            if (!stone(v) || (v.p+o.p).y>.002f) continue;
            for (auto& s:sites) {
                auto p=Vec3{s.x,0,s.z}-o.p;
                auto side=[&](Vec3 x,Vec3 y) { return cross(y-x,p-x).y; };
                if (std::min({side(v.p,w.p),side(w.p,u.p),side(u.p,v.p)})>=-.0001f)
                    s.seen|=o.nearD>0 ? 2u : 1u;
            }
        }
    }
    for (auto s:sites) if (s.seen!=(s.id ? 3u : 0u)) {
        std::fprintf(stderr,"unexpected stone coverage %u at %.2f,%.2f (way %lld)\n",s.seen,s.x,s.z,s.id);
        return 1;
    }
    assert(splits<=10 && patches>0);
    std::printf("Nine ways at both LODs, six exclusions, %u tinted corners (%u repairs), %u splits, all other submitted bytes identical\n",changed,patches,splits);
}
CPP
"$out/check"
