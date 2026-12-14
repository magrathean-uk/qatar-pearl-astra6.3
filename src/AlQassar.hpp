#pragma once
// Private to FarCoast. Three real resorts on the far side of Al Qassar bay:
// The St. Regis Doha (OSM way 490138681) and the two Al Gassar Resort blocks
// (ways 490138675 and 490138668). Seen from The Pearl at 1 to 3 km, so the
// shapes are large tonal patterns and silhouettes: recessed window columns,
// string courses, dark ground floor arches, broken parapets, the St. Regis
// domed wing heads and the hipped corner pavilions. Everything stays inside
// the surveyed footprint (heads overhang it by 0.6 m) and below the coast
// tile bound. See docs/AlQassar.md.
#include "CoastData.hpp"
#include "Geo.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <vector>

namespace pearl::alqassar {
inline constexpr Vec3 up{0, 1, 0};
enum Kind { Regis, Twin, Round };
struct Site { float x, z; uint8_t seed; uint16_t heightDm; Kind kind; };
// World centroid of the surveyed outline, seed and tagged height from CoastData.
inline constexpr Site sites[]{{-2016.2f, 2182.4f, 87, 700, Regis},
                              {-2214.0f, 2178.7f, 93, 600, Twin},
                              {-2335.0f, 2181.0f, 66, 600, Round}};
// The Pearl's western shore, for deciding which faces get recessed relief.
inline constexpr Vec3 pearl{-900, 0, 900};

// Flat face with an explicit normal. Winding follows the normal.
inline void face(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 n, Color col, Material m) {
    if (length(cross(c - a, d - b)) < 1e-4f) return;
    if (dot(cross(b - a, c - a), n) < 0) std::swap(b, d);
    uint32_t i[4];
    Vec3 p[4]{a, b, c, d};
    for (int k = 0; k < 4; ++k) {
        float u, v;
        geo_detail::planarUV(p[k], n, u, v);
        i[k] = g.vtx(p[k], n, u * .25f, v * .25f, col, m);
    }
    g.quad4(i[0], i[1], i[2], i[3]);
}
inline void tri(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 n, Color col, Material m) {
    if (length(cross(b - a, c - a)) < 1e-4f) return;
    if (dot(cross(b - a, c - a), n) < 0) std::swap(b, c);
    uint32_t i[3];
    Vec3 p[3]{a, b, c};
    for (int k = 0; k < 3; ++k) {
        float u, v;
        geo_detail::planarUV(p[k], n, u, v);
        i[k] = g.vtx(p[k], n, u * .25f, v * .25f, col, m);
    }
    g.tri3(i[0], i[1], i[2]);
}

// Facade frame: s along the wall from a, y up, d outward from the wall plane.
struct Wall {
    Vec3 a, t, n;
    float L;
    Wall(Vec3 from, Vec3 to) {
        Vec3 e{to.x - from.x, 0, to.z - from.z};
        L = length(e);
        a = {from.x, 0, from.z};
        t = e / std::max(L, 1e-6f);
        n = unit(cross(t, up));
    }
    Vec3 at(float s, float y, float d = 0) const { return a + t * s + n * d + up * y; }
    void rect(Geo& g, float s0, float s1, float y0, float y1, Color c, Material m, float d = 0) const {
        if (s1 - s0 < .05f || y1 - y0 < .05f) return;
        face(g, at(s0, y0, d), at(s1, y0, d), at(s1, y1, d), at(s0, y1, d), n, c, m);
    }
};

// A horizontal layer of one facade. Solid is one quad across the wall,
// Windows alternates piers and dark window columns, Arcade sets a pointed
// dark arch in each bay. bays = 0 follows the facade pitch.
struct Layer {
    enum Type { Solid, Windows, Arcade } type;
    float y0, y1;
    Color c;
    float frac = .4f;
    bool arched = false;
    int bays = 0;
    bool deep = false;  // recessed columns on walls facing The Pearl
};
struct Look {
    float pitch;
    Color wall, glass;
    Color arch{.17f,.18f,.20f};
    float recess = .55f;
};

// Round-headed opening [w0,w1] x [y0,y1] with the spandrels around its head.
inline void archOpening(Geo& g, const Wall& w, float w0, float w1, float y0, float y1, Color dark, Color wall) {
    float r = std::min((w1 - w0) * .5f, (y1 - y0) * .45f), ys = y1 - r, wc = (w0 + w1) * .5f;
    Vec3 n = w.n;
    Vec3 a = w.at(w0, ys), b = w.at(w1, ys), top = w.at(wc, y1);
    Vec3 l = w.at(w0 + r * .29f, ys + r * .71f), q = w.at(w1 - r * .29f, ys + r * .71f);
    w.rect(g, w0, w1, y0, ys, dark, Stone);
    tri(g, a, b, q, n, dark, Stone);
    tri(g, a, q, top, n, dark, Stone);
    tri(g, a, top, l, n, dark, Stone);
    tri(g, a, l, w.at(w0, y1), n, wall, Stucco);
    tri(g, l, top, w.at(w0, y1), n, wall, Stucco);
    tri(g, q, b, w.at(w1, y1), n, wall, Stucco);
    tri(g, top, q, w.at(w1, y1), n, wall, Stucco);
}

inline void facade(Geo& g, const Wall& w, std::initializer_list<Layer> layers, const Look& look, bool relief) {
    if (w.L < .5f) return;
    int nb = std::max(1, int(std::lround(w.L / look.pitch)));
    for (const Layer& ly : layers) {
        if (ly.y1 - ly.y0 < .05f) continue;
        // Ground floor arches span two window bays.
        int bays = ly.bays ? ly.bays : ly.type == Layer::Arcade ? (nb + 1) / 2 : nb;
        // Walls turned away keep the tonal rhythm without arches or reveals.
        if (ly.type == Layer::Solid || w.L < look.pitch * .7f || (!relief && ly.type == Layer::Arcade)) {
            w.rect(g, 0, w.L, ly.y0, ly.y1, ly.type == Layer::Solid ? ly.c : look.wall, Stucco);
            continue;
        }
        const bool arched = ly.arched && relief, deep = ly.deep && relief;
        float bw = w.L / bays, ww = bw * ly.frac;
        float last = 0;
        for (int k = 0; k < bays; ++k) {
            float w0 = k * bw + (bw - ww) * .5f, w1 = w0 + ww;
            w.rect(g, last, w0, ly.y0, ly.y1, ly.c, Stucco);
            last = w1;
            float h = ly.y1 - ly.y0;
            if (ly.type == Layer::Arcade) {
                // Ground floor arch with a solid band above it.
                float ya = ly.y0 + h * .82f;
                archOpening(g, w, w0, w1, ly.y0, ya, look.arch, ly.c);
                w.rect(g, w0, w1, ya, ly.y1, ly.c, Stucco);
                continue;
            }
            if (arched) {
                archOpening(g, w, w0, w1, ly.y0, ly.y1, look.glass, ly.c);
                continue;
            }
            if (!deep) {
                w.rect(g, w0, w1, ly.y0, ly.y1, look.glass, Stone);
                continue;
            }
            // Recessed column with four reveals, so no gap opens at any angle.
            float r = -look.recess;
            Color side = ly.c * .82f;
            w.rect(g, w0, w1, ly.y0, ly.y1, look.glass, Stone, r);
            face(g, w.at(w0, ly.y0, 0), w.at(w0, ly.y0, r), w.at(w0, ly.y1, r), w.at(w0, ly.y1, 0), w.t, side, Stucco);
            face(g, w.at(w1, ly.y0, 0), w.at(w1, ly.y0, r), w.at(w1, ly.y1, r), w.at(w1, ly.y1, 0), -w.t, side, Stucco);
            face(g, w.at(w0, ly.y1, 0), w.at(w1, ly.y1, 0), w.at(w1, ly.y1, r), w.at(w0, ly.y1, r), -up, side * .8f, Stucco);
            face(g, w.at(w0, ly.y0, 0), w.at(w1, ly.y0, 0), w.at(w1, ly.y0, r), w.at(w0, ly.y0, r), up, side, Stucco);
        }
        w.rect(g, last, w.L, ly.y0, ly.y1, ly.c, Stucco);
    }
}

// Broken parapet: a run every three bays with a gap between, outer face flush
// with the wall, inner face over the roof.
inline void parapet(Geo& g, const Wall& w, float pitch, float y, float h, Color c) {
    if (w.L < 2) return;
    int runs = std::max(1, int(std::lround(w.L / (pitch * 3))));
    float len = w.L / runs, gap = std::min(1.f, len * .15f), th = .45f;
    for (int k = 0; k < runs; ++k) {
        float s0 = k * len + (k ? gap * .5f : 0), s1 = (k + 1) * len - (k + 1 < runs ? gap * .5f : 0);
        float top = y + h * (k % 2 ? .75f : 1.f);
        w.rect(g, s0, s1, y, top, c, Stucco);
        face(g, w.at(s0, y, -th), w.at(s1, y, -th), w.at(s1, top, -th), w.at(s0, top, -th), -w.n, c * .9f, Stucco);
        face(g, w.at(s0, top), w.at(s1, top), w.at(s1, top, -th), w.at(s0, top, -th), up, c * 1.04f, Stucco);
        face(g, w.at(s0, y), w.at(s0, y, -th), w.at(s0, top, -th), w.at(s0, top), -w.t, c * .9f, Stucco);
        face(g, w.at(s1, y), w.at(s1, y, -th), w.at(s1, top, -th), w.at(s1, top), w.t, c * .9f, Stucco);
    }
}

// Faces turned towards The Pearl get recessed columns, the far side flat bands.
inline bool facing(const Wall& w, Vec3 origin) {
    Vec3 to = pearl - (w.at(w.L * .5f, 0) + origin);
    to.y = 0;
    return dot(w.n, unit(to)) > .15f;
}

inline Vec3 flat(Vec3 p) { return {p.x, 0, p.z}; }
inline bool inside(const std::vector<Vec3>& ring, Vec3 p) {
    bool in = false;
    for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++)
        if ((ring[i].z > p.z) != (ring[j].z > p.z) &&
            p.x < (ring[j].x - ring[i].x) * (p.z - ring[i].z) / (ring[j].z - ring[i].z) + ring[i].x) in = !in;
    return in;
}

struct Quad { Vec3 p[4]; };

// Parameter intervals of a wall left visible by convex plan quads over it.
inline std::vector<std::pair<float,float>> uncovered(const Wall& w, const std::vector<Quad>& quads) {
    std::vector<std::pair<float,float>> keep{{0.f, 1.f}};
    Vec3 a = w.at(0, 0), d = w.at(w.L, 0) - a;
    for (const Quad& q : quads) {
        Vec3 c = (q.p[0] + q.p[1] + q.p[2] + q.p[3]) / 4;
        float t0 = 0, t1 = 1;
        for (int k = 0; k < 4 && t0 < t1; ++k) {
            Vec3 p = flat(q.p[k]), e = flat(q.p[(k + 1) % 4]) - p, m{-e.z, 0, e.x};
            if (dot(m, flat(c) - p) < 0) m = -m;
            float num = dot(a - p, m), den = dot(d, m);
            if (std::abs(den) < 1e-6f) { if (num < 0) t1 = t0; continue; }
            float t = -num / den;
            if (den > 0) t0 = std::max(t0, t); else t1 = std::min(t1, t);
        }
        if (t0 >= t1) continue;
        std::vector<std::pair<float,float>> next;
        for (auto [s0, s1] : keep) {
            if (std::min(s1, t0) > s0) next.push_back({s0, std::min(s1, t0)});
            if (s1 > std::max(s0, t1)) next.push_back({std::max(s0, t1), s1});
        }
        keep = next;
    }
    return keep;
}

// Closed box of four facades around a plan quad (any winding), roof at top.
template <class F>
inline void pavilion(const Vec3 (&q)[4], F&& walls) {
    Vec3 c = (q[0] + q[1] + q[2] + q[3]) / 4;
    for (int k = 0; k < 4; ++k) {
        Vec3 a = q[k], b = q[(k + 1) % 4];
        Wall w(a, b);
        if (dot(w.n, (a + b) * .5f - c) < 0) w = Wall(b, a);
        walls(w);
    }
}

inline bool emit(Geo& g, Vec3 origin, const farcoast::data::Patch& patch,
                 const farcoast::data::PointCm* points, const farcoast::data::Face* faces, float base) {
    if (patch.heightDm == 0 || patch.points < 3) return false;
    Vec3 centre{};
    for (unsigned i = 0; i < patch.points; ++i) centre += Vec3{points[i].x / 100.f, 0, points[i].z / 100.f};
    centre = centre / float(patch.points);
    const Site* site = nullptr;
    for (const auto& s : sites) {
        Vec3 d = centre + origin - Vec3{s.x, 0, s.z};
        if (s.seed == patch.seed && s.heightDm == patch.heightDm && length(d) < 8) site = &s;
    }
    if (!site) return false;

    const float H = patch.heightDm * .1f;
    // Cap heights stay at or under the tagged height including crowns.
    const float cap = site->kind == Regis ? H - 2 : site->kind == Twin ? H - 7 : H - 6;
    const Color wall = site->kind == Regis ? Color{.87f,.75f,.61f}
                     : site->kind == Twin ? Color{.84f,.76f,.63f} : Color{.86f,.79f,.68f};
    const Color trim = wall * 1.06f, band = wall * .93f, roof{.78f,.72f,.63f};
    // Paired windows read as one dark column at 1 to 3 km.
    const Look look{site->kind == Round ? 6.8f : 9.f,
                    wall, {.34f,.35f,.37f}};

    // Roof cap from the surveyed triangulation, as for every other infill block.
    const auto start = uint32_t(g.m.v.size());
    std::vector<Vec3> ring(patch.points);
    for (unsigned i = 0; i < patch.points; ++i) {
        ring[i] = {points[i].x / 100.f, cap, points[i].z / 100.f};
        Vec3 world = ring[i] + origin;
        g.vtx(ring[i], up, world.x * .25f, world.z * .25f, roof, Concrete);
    }
    for (unsigned i = 0; i < patch.faces; ++i) g.tri3(start + faces[i].a, start + faces[i].b, start + faces[i].c);

    // Body facades on every surveyed exterior edge.
    std::vector<Wall> body;
    for (unsigned i = 0; i < patch.faces; ++i) {
        const auto& t = faces[i];
        const uint16_t ids[]{t.a, t.b, t.c};
        for (int e = 0; e < 3; ++e)
            if (t.walls & (1 << e)) body.emplace_back(ring[ids[e]], ring[ids[(e + 1) % 3]]);
    }
    const float pod = site->kind == Round ? 7.f : 9.f;
    // Taller volumes over the outline: St. Regis wing heads on the two short
    // exterior edges furthest east, Al Gassar pavilions on the four extreme
    // corners. Body facades are clipped where these hide them.
    std::vector<const Wall*> ends;
    std::vector<Quad> covers;
    if (site->kind == Regis) {
        for (const Wall& w : body)
            if (w.L > 14 && w.L < 28 && w.n.x > .7f) ends.push_back(&w);
        std::sort(ends.begin(), ends.end(), [](auto* a, auto* b) { return a->at(a->L * .5f, 0).x > b->at(b->L * .5f, 0).x; });
        if (ends.size() > 2) ends.resize(2);
        for (const Wall* e : ends) {
            const float o = .6f, depth = 20.f;
            Vec3 a = e->at(-o, 0, o), b = e->at(e->L + o, 0, o);
            covers.push_back({a, b, b - e->n * (depth + o), a - e->n * (depth + o)});
        }
    } else if (site->kind == Twin) {
        auto pick = [&](float sx, float sz) {
            unsigned best = 0;
            for (unsigned i = 1; i < patch.points; ++i)
                if (ring[i].x * sx + ring[i].z * sz > ring[best].x * sx + ring[best].z * sz) best = i;
            return best;
        };
        const float side = 13.f, o = .5f;
        for (auto [sx, sz] : {std::pair{-1.f,-1.f}, {1.f,-1.f}, {1.f,1.f}, {-1.f,1.f}}) {
            unsigned i = pick(sx, sz), n = patch.points;
            Vec3 p = flat(ring[i]), e1 = unit(flat(ring[(i + 1) % n]) - p), e2 = unit(flat(ring[(i + n - 1) % n]) - p);
            covers.push_back({p - (e1 + e2) * o, p + e1 * side - e2 * o, p + (e1 + e2) * side, p + e2 * side - e1 * o});
        }
    }

    for (const Wall& whole : body) {
        if (std::find(ends.begin(), ends.end(), &whole) != ends.end()) continue;  // inside the head
        for (auto [t0, t1] : uncovered(whole, covers)) {
            Wall w(whole.at(whole.L * t0, 0), whole.at(whole.L * t1, 0));
            if (w.L < .5f) continue;
            bool relief = facing(w, origin);
            if (site->kind == Regis) {
                float split = 9.6f + (cap - 13.6f) * .62f;
                facade(g, w, {{Layer::Arcade, base, pod, trim, .55f},
                              {Layer::Solid, pod, 9.6f, band},
                              {Layer::Windows, 9.6f, split, wall, .34f, false, 0, true},
                              {Layer::Solid, split, split + 1.1f, band},
                              {Layer::Windows, split + 1.1f, cap - 1.2f, wall, .34f, true},
                              {Layer::Solid, cap - 1.2f, cap, trim}}, look, relief);
            } else if (site->kind == Twin) {
                float split = 10 + (cap - 10) * .55f;
                facade(g, w, {{Layer::Arcade, base, pod, trim, .5f},
                              {Layer::Solid, pod, 10, band},
                              {Layer::Windows, 10, split - .6f, wall, .34f},
                              {Layer::Solid, split - .6f, split + .6f, band},
                              {Layer::Windows, split + .6f, cap - 1.4f, wall, .34f, true},
                              {Layer::Solid, cap - 1.4f, cap, trim}}, look, relief);
            } else {
                float split = (pod + cap) * .5f;
                facade(g, w, {{Layer::Arcade, base, pod, trim, .5f},
                              {Layer::Windows, pod, split - .6f, wall, .36f},
                              {Layer::Solid, split - .6f, split + .6f, band},
                              {Layer::Windows, split + .6f, cap - 1.5f, wall, .36f},
                              {Layer::Solid, cap - 1.5f, cap, trim}}, look, relief);
            }
            parapet(g, w, look.pitch, cap, site->kind == Round ? .9f : 1.3f, trim);
        }
    }

    if (site->kind == Regis) {
        const float top = H + 3.5f, depth = 20.f;
        for (size_t k = 0; k < ends.size(); ++k) {
            const Wall* e = ends[k];
            const Quad& q = covers[k];
            pavilion(q.p, [&](const Wall& w) {
                bool back = dot(w.n, e->n) < -.9f;
                float y0 = back ? cap - .5f : base;
                facade(g, w, {{Layer::Arcade, y0, back ? y0 : pod + .5f, trim, .5f},
                              {Layer::Solid, back ? y0 : pod + .5f, 11.5f, trim},
                              {Layer::Windows, std::max(y0, 11.5f), cap - 3, trim, .4f, false, 0, true},
                              {Layer::Solid, std::max(y0, cap - 3), cap - 1.5f, band},
                              {Layer::Windows, std::max(y0, cap - 1.5f), top - 1.2f, trim, .3f, true, 1},
                              {Layer::Solid, top - 1.2f, top, trim}},
                       Look{6.5f, trim, look.glass}, !back && facing(w, origin));
            });
            face(g, flat(q.p[0]) + up * top, flat(q.p[1]) + up * top, flat(q.p[2]) + up * top, flat(q.p[3]) + up * top,
                 up, roof * .95f, Stone);
            Vec3 c = flat((q.p[0] + q.p[1] + q.p[2] + q.p[3]) / 4) + up * top;
            float rx = e->L * .5f - .2f, rz = depth * .5f - .2f;
            // Dark latticed dome, its long axis across the wing.
            auto mk = g.mark();
            g.dome({0, 0, 0}, {rx, 6.5f, rz}, {.36f,.38f,.38f}, Metal, 12, 3);
            g.transform(mk, c, std::atan2(e->t.z, e->t.x));
        }
    } else if (site->kind == Twin) {
        // Hipped corner pavilions rising above the main roof.
        const float top = H - 3.5f;
        for (const Quad& q : covers) {
            pavilion(q.p, [&](const Wall& w) {
                // Walls wholly over the block only show above its roof.
                if (inside(ring, w.at(.3f, 0, 1.5f)) && inside(ring, w.at(w.L - .3f, 0, 1.5f))) {
                    facade(g, w, {{Layer::Windows, cap - .5f, top - 1, trim, .35f, true, 2},
                                  {Layer::Solid, top - 1, top, trim}},
                           Look{6.4f, trim, look.glass}, facing(w, origin));
                    return;
                }
                facade(g, w, {{Layer::Arcade, base, pod, trim, .5f},
                              {Layer::Solid, pod, 10, trim},
                              {Layer::Windows, 10, cap - 2, trim, .36f, false, 0, true},
                              {Layer::Solid, cap - 2, cap, band},
                              {Layer::Windows, cap, top - 1, trim, .35f, true, 2},
                              {Layer::Solid, top - 1, top, trim}},
                       Look{6.4f, trim, look.glass}, facing(w, origin));
            });
            Vec3 apex = flat((q.p[0] + q.p[1] + q.p[2] + q.p[3]) / 4) + up * H;
            for (int k = 0; k < 4; ++k) {
                Vec3 a = flat(q.p[k]) + up * top, b = flat(q.p[(k + 1) % 4]) + up * top;
                Vec3 nrm = unit(cross(b - a, apex - a));
                if (dot(nrm, (a + b) * .5f - apex) < 0) nrm = -nrm;
                tri(g, a, b, apex, nrm, {.62f,.55f,.46f}, Tile);
            }
        }
    } else {
        // Shallow ribbed crown dome inside the round tower's outline.
        float r = 1e9f;
        for (const Wall& w : body) {
            Vec3 d = flat(centre) - w.a;
            r = std::min(r, std::abs(dot(d, w.n)));
        }
        g.dome(flat(centre) + up * cap, {r - .6f, H - cap, r - .6f}, trim * .97f, Stone, 12, 3);
    }
    return true;
}
}  // namespace pearl::alqassar
