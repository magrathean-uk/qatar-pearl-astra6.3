#pragma once
#include "NightTypes.h"
#include "RenderScene.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <set>
#include <utility>
#include <vector>

namespace pearl::render {

namespace night_detail {

inline constexpr int cellMetres = 12;

struct Extent {
    Vec3 lo{INFINITY, INFINITY, INFINITY}, hi{-INFINITY, -INFINITY, -INFINITY};
    void add(Vec3 p) {
        lo = {std::min(lo.x,p.x), std::min(lo.y,p.y), std::min(lo.z,p.z)};
        hi = {std::max(hi.x,p.x), std::max(hi.y,p.y), std::max(hi.z,p.z)};
    }
    Vec3 centre() const { return (lo+hi)*.5f; }
};

// Only inspect a mesh on its first active near-band use. Keep just the
// luminous vertices so the post, brackets and flags cannot bias the centre.
struct Fixture {
    bool checked = false;
    Bounds model{};
    std::vector<Vec3> points;
    Color colour{};

    void inspect(const Mesh& m) {
        checked = true;
        if (m.i.empty() || m.i.size()%3 ||
            std::none_of(m.v.begin(), m.v.end(), [](const Vertex& v) { return v.mat == Lamp; })) return;

        // Match the renderer's indexed geometry. Stray, unreferenced vertices
        // and the number of triangles sharing a vertex must not affect tint.
        std::vector<unsigned char> used(m.v.size());
        for (size_t k=0; k<m.i.size(); k+=3) {
            const auto a=m.i[k], b=m.i[k+1], c=m.i[k+2];
            if (std::max({a,b,c}) >= m.v.size()) return;
            if (m.v[a].mat == Lamp && m.v[b].mat == Lamp && m.v[c].mat == Lamp)
                used[a] = used[b] = used[c] = 1;
        }
        Extent bulb;
        double r=0, g=0, b=0;
        for (size_t k=0; k<used.size(); ++k) if (used[k]) {
            const auto& v = m.v[k];
            bulb.add(v.p);
            points.push_back(v.p);
            r+=v.c.x; g+=v.c.y; b+=v.c.z;
        }
        // A whole landscape head (including a pair on one arm) spans
        // 0.13..2.66 m horizontally and 0.12..0.25 m vertically. Reject
        // flat signal lenses, glints, broad architectural panels and globes.
        if (points.empty()) return;
        const Vec3 d = bulb.hi-bulb.lo;
        if (d.x < .08f || d.z < .08f || d.y < .08f || d.y > .28f ||
            std::max(d.x,d.z) > 2.8f || std::min(d.x,d.z) > .55f || bulb.centre().y < 2.5f) {
            points.clear();
            return;
        }
        const double n = double(points.size());
        colour = {float(r/n), float(g/n), float(b/n)};
        model = bounds(m);
    }
};

inline float linear(float x) {
    return x <= .04045f ? x/12.92f : std::pow((x+.055f)/1.055f, 2.4f);
}

inline void collect(const Scene& scene, std::vector<NightEmitter>& out) {
    std::vector<Fixture> fixtures(scene.meshes.size());
    std::set<std::array<float,3>> seen;
    for (const auto& i : scene.objects) {
        if (!(i.nearD <= 0 && i.farD > 0) || i.mesh >= fixtures.size()) continue;
        auto& f = fixtures[i.mesh];
        if (!f.checked) f.inspect(scene.meshes[i.mesh]);
        if (f.points.empty()) continue;

        if (i.scale.x == 0 || i.scale.y == 0 || i.scale.z == 0) continue;
        const auto m = place(i, f.model).data;
        auto tint = [](float a, float b) { return std::clamp(a*b, 0.f, 1.f); };
        const float r=tint(f.colour.x,m.tint.x), g=tint(f.colour.y,m.tint.y), b=tint(f.colour.z,m.tint.z);
        if (!(r >= .70f && g >= .65f*r && b >= .4f*r && g <= r+.06f && b <= g+.06f)) continue;

        // Use the transformed material bounds, including eccentric pendants.
        // A twin head has one pool centred between its two bulbs. Retain the
        // vertical offset before adding ground elevation for raised decks.
        const Basis axes{xyz(m.x), xyz(m.y), xyz(m.z)};
        Extent head;
        for (Vec3 p : f.points) head.add(axes*p);
        const Vec3 offset = head.centre();
        const Vec3 p = Vec3{m.x.w, m.y.w, m.z.w} + offset;
        const float h = offset.y;
        // Stay within sub-metre float precision and safe signed cell arithmetic.
        constexpr float limit = float(1u<<23);
        if (!(h >= 2.1f && h <= 12.f && std::isfinite(p.y) &&
              std::abs(p.x) < limit && std::abs(p.z) < limit)) continue;
        if (!seen.insert({p.x,p.y,p.z}).second) continue;

        const Vec3 rgb{linear(r),linear(g),linear(b)};
        const float height = std::max(h, 2.8f);
        const float gain = height*height/std::max({rgb.x,rgb.y,rgb.z});
        out.push_back({row(p, std::clamp(h*4.35f,10.f,42.f)), row(rgb*gain,h)});
    }
}

// Closed discs include a cell even when a boundary is exactly tangent.
struct Cells { int x0,z0,x1,z1; };
inline Cells coverage(RenderRow p) {
    auto lower = [&](double a) { return int(std::ceil((a-p.w)/cellMetres))-1; };
    auto upper = [&](double a) { return int(std::floor((a+p.w)/cellMetres)); };
    return {lower(p.x),lower(p.z),upper(p.x),upper(p.z)};
}

} // namespace night_detail

struct NightLights {
    NightGrid grid{{0, 0, 1.f/night_detail::cellMetres, night_detail::cellMetres}, 0, 0, 0, 0};
    std::vector<NightEmitter> emitters;
    std::vector<NightRange> ranges;
    std::vector<RenderUInt> indices;
};

// Build once for the static scene. There is no per-frame or camera state.
inline NightLights indexNightLights(std::vector<NightEmitter> emitters) {
    using night_detail::cellMetres;
    NightLights result;
    result.emitters=std::move(emitters);
    if (result.emitters.empty()) return result;

    auto box = night_detail::coverage(result.emitters.front().centre);
    for (const auto& e : result.emitters) {
        const auto c = night_detail::coverage(e.centre);
        box = {std::min(box.x0,c.x0),std::min(box.z0,c.z0),
               std::max(box.x1,c.x1),std::max(box.z1,c.z1)};
    }
    auto& grid = result.grid;
    grid.origin.x = float(box.x0*cellMetres);
    grid.origin.y = float(box.z0*cellMetres);
    grid.width = RenderUInt(box.x1-box.x0+1);
    grid.height = RenderUInt(box.z1-box.z0+1);
    const auto cells = std::uint64_t(grid.width)*grid.height;
    constexpr auto maxCount = std::numeric_limits<RenderUInt>::max();
    // Bound dense allocation for malformed, widely separated positions.
    // The real map uses about 151k cells.
    if (cells > (1u<<24) || result.emitters.size() > maxCount) return {};
    grid.lightCount = RenderUInt(result.emitters.size());
    result.ranges.resize(size_t(cells));

    // Count, prefix sum, then fill the same cells in stable source order.
    // No per-cell heap allocation, sort or arbitrary limit on overlapping lamps.
    auto visit = [&](auto add) {
        for (RenderUInt id=0; id<grid.lightCount; ++id) {
            const auto p = result.emitters[id].centre;
            const auto c = night_detail::coverage(p);
            auto gap = [](double a, int cell) {
                constexpr double half = .5*cellMetres;
                return std::max(0., std::abs(a-(cell*cellMetres+half))-half);
            };
            for (int z=c.z0; z<=c.z1; ++z) {
                const double dz = gap(p.z,z);
                const auto base = RenderUInt(z-box.z0)*grid.width;
                for (int x=c.x0; x<=c.x1; ++x) {
                    const double dx = gap(p.x,x);
                    if (dx*dx + dz*dz <= double(p.w)*p.w)
                        add(result.ranges[base+RenderUInt(x-box.x0)],id);
                }
            }
        }
    };
    visit([](NightRange& range, RenderUInt) { ++range.count; });
    std::uint64_t total = 0;
    for (auto& range : result.ranges) {
        range.first = RenderUInt(total);
        total += range.count;
        range.count = 0;
    }
    if (total > maxCount) return {};
    grid.indexCount = RenderUInt(total);
    result.indices.resize(grid.indexCount);
    visit([&](NightRange& range, RenderUInt id) { result.indices[range.first+range.count++] = id; });
    return result;
}

inline NightLights collectNightLights(const Scene& scene) {
    std::vector<NightEmitter> emitters;
    night_detail::collect(scene, emitters);
    return indexNightLights(std::move(emitters));
}

} // namespace pearl::render
