#pragma once
// Private to Terrain. The survey bake clips and triangulates once, retaining
// local indices and a three-bit exterior edge mask for each triangle.
#include "AlQassar.hpp"
#include "CoastData.hpp"
#include "Geo.hpp"

namespace pearl::farcoast {
inline constexpr Vec3 up{0, 1, 0};

// Fit the plant room inside one roof triangle's incircle. This keeps it
// within the walls on concave buildings and clear of open courtyards.
struct Roof {
    Vec3 centre{}, axis{};
    float radius = 0;

    void consider(Vec3 a, Vec3 b, Vec3 c) {
        float x = length(b - c), y = length(c - a), z = length(a - b);
        float perimeter = x + y + z;
        float r = cross(b - a, c - a).y / perimeter;
        if (r <= radius) return;
        radius = r;
        centre = (a * x + b * y + c * z) / perimeter;
        // Align with a shorter side, usually a facade rather than a diagonal.
        axis = unit(x > y && x > z ? c - a : b - c);
    }
};

inline void wall(Geo& g, Vec3 a, Vec3 b, float base, Color low, Color high, Material mat) {
    Vec3 n = unit(cross(b - a, up));
    float u = length(b - a) * .25f;
    auto i = g.vtx({a.x, base, a.z}, n, 0, base * .25f, low, mat);
    g.vtx({b.x, base, b.z}, n, u, base * .25f, low, mat);
    g.vtx(b, n, u, b.y * .25f, high, mat);
    g.vtx(a, n, 0, a.y * .25f, high, mat);
    g.quad4(i, i + 1, i + 2, i + 3);
}

inline void emit(Geo& g, Vec3 origin, const data::Patch& patch, const data::PointCm* points,
                 const data::Face* faces, float land, float drop, float sea) {
    const bool building = patch.heightDm != 0;
    if (building && alqassar::emit(g, origin, patch, points, faces, land - drop)) return;
    const float height = patch.heightDm * .1f;
    const unsigned seed = patch.seed;
    constexpr Color stone[]{{.77f,.69f,.56f}, {.81f,.76f,.66f}, {.72f,.64f,.57f},
                            {.84f,.78f,.69f}, {.67f,.64f,.58f}, {.75f,.71f,.63f}};
    Color body = stone[seed % 6];
    if (height > 24 && (seed & 2)) body = {.49f,.57f,.60f};
    Color roof = stone[(seed / 6) % 6] * (.93f + .025f * float(seed % 5));
    const auto start = uint32_t(g.m.v.size());
    for (unsigned i = 0; i < patch.points; ++i) {
        Vec3 p{points[i].x / 100.f, height, points[i].z / 100.f};
        Vec3 world = p + origin;
        Color tint = roof;
        if (!building) {
            // Same grade as the existing far land along the join. A dedicated
            // strip returns to normal grade before any distant tower.
            float d = std::max({data::west - world.x, world.x - data::east,
                                data::north - world.z, world.z - data::south});
            float f = std::clamp(d / data::transition, 0.f, 1.f);
            p.y = land - drop * (1.f - f);
            float sand = world.x > 0 && world.z > -5000 && world.z < 3600 ? .06f : 0.f;
            float variation = .021f * std::sin(.0021f * world.x + .0033f * world.z);
            tint = Color{.80f,.71f,.56f} * (1.f + (sand + variation) * f);
        }
        g.vtx(p, up, world.x * .25f, world.z * .25f, tint, building ? Concrete : Sand);
    }

    Roof plant;
    if (height >= 14 && seed % 3 != 0) {
        for (unsigned i = 0; i < patch.faces; ++i) {
            auto t = faces[i];
            plant.consider(g.m.v[start + t.a].p, g.m.v[start + t.b].p, g.m.v[start + t.c].p);
        }
    }
    if (plant.radius >= 3) {
        // The tagged height includes the roof. Lower the main cap, never
        // make an inferred crown taller than the real skyline around it.
        float rise = std::min(2.8f, height * .09f);
        for (unsigned i = 0; i < patch.points; ++i) g.m.v[start + i].p.y -= rise;
        float r = std::min(plant.radius, 11.f);
        g.boxAxes(plant.centre - up * (rise * .5f + .05f), plant.axis, up, cross(plant.axis, up),
                  {r * .74f, rise * .5f + .05f, r * .45f}, roof * .9f, Stone);
    }
    for (unsigned i = 0; i < patch.faces; ++i) {
        auto t = faces[i];
        g.tri3(start + t.a, start + t.b, start + t.c);
        const uint32_t ids[]{start + t.a, start + t.b, start + t.c};
        for (int e = 0; e < 3; ++e) {
            if (!(t.walls & (1 << e))) continue;
            Vec3 a = g.m.v[ids[e]].p, b = g.m.v[ids[(e + 1) % 3]].p;
            if (!building) {
                wall(g, a, b, sea - .25f, {.46f,.41f,.34f}, {.78f,.70f,.57f}, Sand);
                continue;
            }
            if (height >= 18) {
                float sill = a.y - std::min(1.5f, height * .04f);
                wall(g, a, b, sill, roof * .85f, roof, Stone);
                a.y = b.y = sill;
            }
            wall(g, a, b, land - drop, body * .69f, body, seed & 1 ? Stone : Stucco);
        }
    }
}

inline size_t append(Scene& scene, const std::vector<std::vector<Vec3>>& rings,
                     float land, float drop, float sea) {
    // Partial maps and small fixtures have no matching mainland to join.
    bool nw = false, sw = false;
    for (const auto& ring : rings) for (Vec3 p : ring) if (p.x == data::west) {
        nw |= p.z == data::north;
        sw |= p.z == data::south;
    }
    if (!nw || !sw) return 0;
    const auto* patch = data::patches;
    const auto* point = data::points;
    const auto* face = data::faces;
    const size_t before = scene.meshes.size();
    for (auto t : data::tiles) {
        Geo g;
        Vec3 centre{float(t.x), 0, float(t.z)};
        for (unsigned i = 0; i < t.patches; ++i, ++patch) {
            emit(g, centre, *patch, point, face, land, drop, sea);
            point += patch->points;
            face += patch->faces;
        }
        // No near cut. Katara and the two cropped sandy islands can be closer
        // than the chart's 1.2 km far LOD from an approach or aerial camera.
        Instance in;
        in.mesh = g.finish(scene);
        in.p = centre;
        in.farD = 27000.f;
        scene.objects.push_back(in);
    }
    return scene.meshes.size() - before;
}
}  // namespace pearl::farcoast
