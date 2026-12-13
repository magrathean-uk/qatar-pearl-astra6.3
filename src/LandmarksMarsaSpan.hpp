#pragma once
// Private to Landmarks. St Regis crossing of Via Marsa Arabia: seven pairs of
// stepped cream pavilions, black lanterns, bollards, bowed balustrades and the
// two keep-right discs. Survey marsa-span17 and stregis17. See docs/MarsaPavilions.md.
#include "LandmarksKit.hpp"
#include "MotionRoad.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace pearl::landmarks::marsaspan {
// The two one-way carriageways the kit is registered to. Nothing is built
// unless both are present at full length in their surveyed positions.
constexpr int64_t kInward = 618658227, kReturn = 135192368;
constexpr Vec3 kOrigin{-929.09f, 0, -29.49f};          // station 0 on the shared centreline
constexpr Vec3 kAxis{.9491f, 0, .3150f};               // +s towards the island and St Regis
constexpr Vec3 kRight{-.3150f, 0, .9491f};             // +d to the right of +s
constexpr float kLength = 188.6f;
constexpr float kPavement = .14f;                       // walk above the finished deck
inline const float kYaw = std::atan2(kAxis.x, -kAxis.z); // forward(kYaw) == kAxis

// ======================================================================
// INTEGRATION HELPER - finished deck height at station s (metres above y=0).
// Compact copy of the new C1 grade knots, good to about .02 m when linearly
// interpolated. At integration replace the body with the authoritative
// wayHeight() of the finished shared deck. Everything below calls only this.
struct Knot { float s, h; };
constexpr Knot kGrade[] = {
    {0, 0}, {39, 0}, {42, .041f}, {48.58f, .231f}, {54.87f, .558f}, {61.29f, 1.029f},
    {67.77f, 1.526f}, {73.96f, 2.004f}, {79.685f, 2.434f}, {85.31f, 2.663f}, {91.05f, 2.73f},
    {96.89f, 2.597f}, {102.97f, 2.294f}, {109.6f, 1.777f}, {116.44f, 1.237f}, {124.07f, .627f},
    {131.81f, .126f}, {139.45f, 0}, {188.7f, 0}};
inline float deckY(float s) {
    constexpr size_t n = sizeof(kGrade) / sizeof(kGrade[0]);
    if (s <= kGrade[0].s) return kGrade[0].h;
    for (size_t k = 1; k < n; ++k)
        if (s <= kGrade[k].s) {
            const Knot a = kGrade[k - 1], b = kGrade[k];
            return a.h + (b.h - a.h) * (s - a.s) / (b.s - a.s);
        }
    return kGrade[n - 1].h;
}
// ======================================================================

inline float walkY(float s) { return deckY(s) + kPavement; }
inline Vec3 plan(float s, float d) { return kOrigin + kAxis * s + kRight * d; }
inline Vec3 onWalk(float s, float d) { Vec3 p = plan(s, d); p.y = walkY(s); return p; }
inline float station(Vec3 p) { return dot(p - kOrigin, kAxis); }
inline float offset(Vec3 p) { return dot(p - kOrigin, kRight); }

// Survey of 183 registered cameras (spanDense17, pierMedian17).
constexpr float kKiosks[] = {17.8f, 47.82f, 77.8f, 102.0f, 131.9f, 161.95f, 184.0f};
constexpr float kKioskD = 7.94f, kLampD = 6.04f, kBollardD = 5.80f, kRailD = 9.68f;
// Measured lamps at 6.9, 25.13, 40.59 and 59.24 m. Onwards each pavilion is
// flanked at about 7.3 m, which keeps the measured 11 to 15 m rhythm.
constexpr float kLamps[] = {6.9f, 25.13f, 40.59f, 59.24f, 70.5f, 85.1f, 94.7f, 109.3f,
                            124.6f, 139.2f, 154.65f, 169.25f};
constexpr float kSigns[] = {1.2f, 187.4f};              // median noses, facing arriving traffic
constexpr float kRailGap = 1.13f;                       // end post centre from a pavilion's station

inline bool present(const MapData& map) {
    bool in = false, back = false;
    auto near = [](Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z) < .3f; };
    for (const Way& w : map.ways) {
        if ((w.id != kInward && w.id != kReturn) || w.pts.size() < 2) continue;
        float L = wayLength(w);
        if (L < 186.5f || L > 191.f) continue;
        if (w.id == kInward)
            in = near(w.pts.front(), {-930.32f, 0, -26.33f}) && near(w.pts.back(), {-751.32f, 0, 32.69f});
        else
            back = near(w.pts.front(), {-748.88f, 0, 27.13f}) && near(w.pts.back(), {-927.86f, 0, -32.65f});
    }
    return in && back;
}

constexpr Color cream{.925f, .842f, .632f}, creamShade{.86f, .78f, .60f}, salmon{.86f, .565f, .405f},
                roofRed{.655f, .27f, .18f}, terracotta{.70f, .345f, .205f}, soil{.22f, .16f, .11f},
                iron{.045f, .05f, .05f}, floorTone{.80f, .745f, .655f}, signBlue{.03f, .25f, .62f},
                signWhite{.95f, .96f, .97f}, signBack{.55f, .57f, .58f};

// Quad with its front chosen by a desired normal, whatever the corner order.
inline void face(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 want, Color col, Material mat) {
    if (dot(cross(c - a, d - b), want) < 0) g.quad(d, c, b, a, col, mat);
    else g.quad(a, b, c, d, col, mat);
}

// Regular octagon, flat faces normal to local x and z. Face k faces angle k*pi/4.
inline Vec3 octPt(float apothem, int k, float y) {
    float R = apothem / std::cos(pi / 8), t = -pi / 8 + k * pi / 4;
    return {R * std::cos(t), y, R * std::sin(t)};
}
inline Vec3 octN(int k) { return {std::cos(k * pi / 4), 0, std::sin(k * pi / 4)}; }
inline void octWall(Geo& g, float a, float y0, float y1, Color c, Material m = Stucco) {
    for (int k = 0; k < 8; ++k)
        face(g, octPt(a, k, y0), octPt(a, k + 1, y0), octPt(a, k + 1, y1), octPt(a, k, y1), octN(k), c, m);
}
// Annulus between two octagon rings, facing want (up or down, plus outwards).
inline void octRing(Geo& g, float a0, float y0, float a1, float y1, float upSign, Color c, Material m = Stucco) {
    for (int k = 0; k < 8; ++k)
        face(g, octPt(a0, k, y0), octPt(a0, k + 1, y0), octPt(a1, k + 1, y1), octPt(a1, k, y1),
             octN(k) * .3f + up * upSign, c, m);
}
inline void octCap(Geo& g, float a, float y, float upSign, Color c, Material m) {
    for (int k = 0; k < 8; ++k) {
        Vec3 o{0, y, 0}, p = octPt(a, k, y), q = octPt(a, k + 1, y);
        if (dot(cross(p - o, q - o), up) * upSign > 0) g.tri(o, p, q, c, m); else g.tri(o, q, p, c, m);
    }
}

// Body face k between outer apothem a and inner ai, optional through opening
// of half width hw from h0 to h1 (h0 <= y0 means a door down to the walk).
inline void bodyFace(Geo& g, int k, float a, float ai, float y0, float y1, float hw, float h0, float h1) {
    Vec3 n = octN(k), t{-n.z, 0, n.x};
    float L = a * std::tan(pi / 8), Li = ai * std::tan(pi / 8);
    auto rect = [&](float ap, float u0, float u1, float v0, float v1, Vec3 want, Color c) {
        Vec3 o = n * ap;
        face(g, o + t * u0 + up * v0, o + t * u1 + up * v0, o + t * u1 + up * v1, o + t * u0 + up * v1, want, c, Stucco);
    };
    for (int side = 0; side < 2; ++side) {
        float ap = side ? ai : a, l = side ? Li : L;
        Vec3 want = side ? -n : n;
        Color c = side ? creamShade : cream;
        if (hw <= 0) { rect(ap, -l, l, y0, y1, want, c); continue; }
        rect(ap, -l, -hw, y0, y1, want, c);
        rect(ap, hw, l, y0, y1, want, c);
        if (h0 > y0) rect(ap, -hw, hw, y0, h0, want, c);
        rect(ap, -hw, hw, h1, y1, want, c);
    }
    if (hw <= 0) return;
    auto reveal = [&](Vec3 p0, Vec3 p1, Vec3 want) {   // p0,p1 on the outer face, through to the inner
        face(g, p0, p1, p1 - n * (a - ai), p0 - n * (a - ai), want, creamShade, Stucco);
    };
    float lo = std::max(h0, y0);
    reveal(n * a + t * -hw + up * lo, n * a + t * -hw + up * h1, t);
    reveal(n * a + t * hw + up * lo, n * a + t * hw + up * h1, -t);
    reveal(n * a + t * -hw + up * h1, n * a + t * hw + up * h1, -up);
    if (h0 > y0) reveal(n * a + t * -hw + up * h0, n * a + t * hw + up * h0, up);
}

// Stepped cornice heights above the deck at station 132: 2.83, 3.42, 4.03, 4.59.
struct Tier { float wall, top, fascia; };
constexpr float kFascia = .13f, kWeather = .07f, kRoofFoot = 4.59f, kRoofKnee = 5.06f, kRoofApex = 5.44f, kPotTop = 6.05f;
constexpr Tier kTiers[] = {{2.00f, 2.83f, 2.25f}, {1.78f, 3.42f, 1.99f}, {1.55f, 4.03f, 1.75f}, {1.31f, 4.59f, 1.50f}};
constexpr float kBodyFoot = -.40f, kWallT = .24f, kPassHalf = .62f, kPassHead = 2.46f,
                kWinHalf = .46f, kWinSill = 1.12f, kWinHead = 2.28f;

inline void tiers(Geo& g, bool far) {
    for (size_t j = 0; j < 4; ++j) {
        const Tier& T = kTiers[j];
        float base = j == 0 ? kBodyFoot : kTiers[j - 1].top + kWeather, soffit = T.top - kFascia;
        if (j > 0 || far) octWall(g, T.wall, base, soffit, cream);
        octRing(g, T.wall, soffit, T.fascia, soffit, -1, creamShade);           // soffit
        octWall(g, T.fascia, soffit, T.top, salmon);                             // fascia band
        if (j + 1 < 4) octRing(g, T.fascia, T.top, kTiers[j + 1].wall, T.top + kWeather, 1, salmon);
    }
    // Two-pitch red hip over the top band, then the terracotta urn.
    const int sides = far ? 6 : 16;
    float a = kTiers[3].fascia;
    octRing(g, a, kRoofFoot, .80f, kRoofKnee, 1, roofRed, Tile);
    for (int k = 0; k < 8; ++k) {
        Vec3 p = octPt(.80f, k, kRoofKnee), q = octPt(.80f, k + 1, kRoofKnee), apex{0, kRoofApex, 0};
        if (dot(cross(q - p, apex - p), octN(k) + up) > 0) g.tri(p, q, apex, roofRed, Tile); else g.tri(q, p, apex, roofRed, Tile);
    }
    using P = std::vector<GeoPt>;
    g.lathe({0, kRoofApex - .06f, 0}, up, far ? P{{0, 0}, {.085f, 0}, {.10f, .14f}, {.245f, kPotTop - kRoofApex + .06f}, {0, kPotTop - kRoofApex + .06f}} :
            P{{0, 0}, {.10f, 0}, {.085f, .05f}, {.075f, .11f}, {.115f, .15f}, {.12f, .19f}, {.098f, .21f},
              {.13f, .26f}, {.19f, .38f}, {.235f, .55f}, {.25f, kPotTop - kRoofApex + .04f},
              {.255f, kPotTop - kRoofApex + .06f}, {.225f, kPotTop - kRoofApex + .06f}, {.215f, kPotTop - kRoofApex + .02f}},
            terracotta, Tile, sides, false, 30);
    if (!far) g.disc({0, kPotTop - .025f, 0}, .216f, up, soil, Sand, 16);
}

// Local frame: origin on the deck below the pavilion centre, +x away from
// the road, -z along the walk. A 1.24 m passage runs right through along the
// walk; the road and rail faces each have a lower-walled window.
inline Mesh kiosk(bool far) {
    Geo g;
    const Tier& B = kTiers[0];
    float soffit = B.top - kFascia;
    if (far) { tiers(g, true); return std::move(g.m); }
    for (int k = 0; k < 8; ++k) {
        if (k == 2 || k == 6) bodyFace(g, k, B.wall, B.wall - kWallT, kBodyFoot, soffit, kPassHalf, kBodyFoot, kPassHead);
        else if (k == 0 || k == 4) bodyFace(g, k, B.wall, B.wall - kWallT, kBodyFoot, soffit, kWinHalf, kWinSill, kWinHead);
        else bodyFace(g, k, B.wall, B.wall - kWallT, kBodyFoot, soffit, 0, 0, 0);
    }
    octCap(g, B.wall - kWallT, kPassHead, -1, creamShade, Stucco);              // shelter ceiling
    // Slim salmon sill under each window, proud of the wall.
    for (int k : {0, 4}) {
        Vec3 n = octN(k), t{-n.z, 0, n.x};
        g.boxAxes(n * (B.wall + .025f) + up * (kWinSill - .045f), t, up, cross(t, up), {kWinHalf + .08f, .04f, .05f}, salmon, Stucco);
    }
    tiers(g, false);
    return std::move(g.m);
}
// Walk surface inside the shelter, pitched to the local grade per instance.
inline Mesh kioskFloor() {
    Geo g;
    float a = kTiers[0].wall - kWallT + .12f;
    octCap(g, a, kPavement + .006f, 1, floorTone, Pavers);
    octWall(g, a, kPavement - .05f, kPavement + .006f, floorTone, Pavers);
    return std::move(g.m);
}

// Cast street lantern, globe centre about 5.35 m above the walk.
inline Mesh lamp(bool far) {
    Geo g;
    using P = std::vector<GeoPt>;
    const int sides = far ? 8 : 18;
    g.lathe({}, up, far ? P{{0, -.25f}, {.23f, -.25f}, {.2f, .3f}, {.09f, .7f}, {.055f, 4.7f}, {.12f, 5.1f}, {0, 5.1f}} :
            P{{0, -.25f}, {.235f, -.25f}, {.235f, .035f}, {.215f, .07f}, {.205f, .09f}, {.198f, .29f}, {.172f, .33f},
              {.15f, .40f}, {.168f, .44f}, {.14f, .49f}, {.105f, .60f}, {.088f, .68f}, {.098f, .71f}, {.082f, .75f},
              {.072f, .80f}, {.056f, 4.52f}, {.072f, 4.55f}, {.072f, 4.61f}, {.052f, 4.65f}, {.05f, 4.78f},
              {.078f, 4.84f}, {.088f, 4.93f}, {.11f, 5.02f}, {.122f, 5.08f}, {.122f, 5.11f}, {0, 5.11f}},
            iron, Metal, sides, false, 35);
    // Globe: clear lower bowl, the upper body is the lit Lamp surface.
    const P globe = far ? P{{.10f, 5.11f}, {.18f, 5.33f}, {.13f, 5.57f}} :
        P{{.105f, 5.11f}, {.15f, 5.17f}, {.175f, 5.26f}, {.182f, 5.36f}, {.172f, 5.47f}, {.135f, 5.57f}};
    size_t split = far ? 1 : 2;
    g.lathe({}, up, P(globe.begin(), globe.begin() + split + 1), {.90f, .88f, .80f}, Glass, sides);
    g.lathe({}, up, P(globe.begin() + split, globe.end()), {.96f, .88f, .70f}, Lamp, sides);
    g.lathe({}, up, far ? P{{0, 5.56f}, {.21f, 5.56f}, {.07f, 5.74f}, {0, 5.9f}} :
            P{{0, 5.56f}, {.205f, 5.56f}, {.212f, 5.59f}, {.16f, 5.645f}, {.105f, 5.71f}, {.048f, 5.755f},
              {.064f, 5.785f}, {.058f, 5.81f}, {.03f, 5.84f}, {.036f, 5.87f}, {.014f, 5.93f}, {0, 5.95f}},
            iron, Metal, sides, false, 35);
    if (far) return std::move(g.m);
    // Four cast ribs over the globe and eight flutes on the shaft.
    for (int k = 0; k < 4; ++k) {
        Vec3 n = radial(k * pi / 2 + pi / 4);
        for (size_t j = 1; j < globe.size(); ++j)
            g.beam(n * (globe[j - 1].x + .006f) + up * globe[j - 1].y, n * (globe[j].x + .006f) + up * globe[j].y, .018f, .012f, iron);
    }
    for (int k = 0; k < 8; ++k) {
        Vec3 n = radial(k * pi / 4);
        g.beam(n * .074f + up * .82f, n * .058f + up * 4.50f, .014f, .012f, iron);
    }
    return std::move(g.m);
}

// Black cast bollard with collar rings and ball head, 1.13 m.
inline Mesh bollard(bool far) {
    Geo g;
    using P = std::vector<GeoPt>;
    g.lathe({}, up, far ? P{{0, -.12f}, {.125f, -.12f}, {.11f, .12f}, {.075f, .9f}, {.088f, 1.0f}, {0, 1.13f}} :
            P{{0, -.12f}, {.128f, -.12f}, {.128f, .03f}, {.112f, .055f}, {.118f, .085f}, {.094f, .125f}, {.084f, .18f},
              {.074f, .60f}, {.09f, .625f}, {.09f, .675f}, {.074f, .70f}, {.069f, .80f}, {.084f, .82f}, {.084f, .855f},
              {.068f, .875f}, {.074f, .925f}, {.09f, .97f}, {.086f, 1.02f}, {.06f, 1.05f}, {.03f, 1.075f},
              {.041f, 1.095f}, {.026f, 1.12f}, {0, 1.13f}},
            iron, Metal, far ? 7 : 16, false, 35);
    return std::move(g.m);
}

// One balustrade bay, 2.0 m nominal from post centre to post centre along -z
// at the rail line x = 0, +x away from the road. Open bowed balusters, no
// infill. Scaled in z and pitched per instance to the walk.
constexpr float kBay = 2.0f, kRailTop = 1.09f;
inline Mesh railBay(bool far) {
    Geo g;
    const Color bz = bronze;
    g.beam({0, .115f, 0}, {0, .115f, -kBay}, .05f, .04f, iron);                  // bottom rail
    g.beam({0, .905f, 0}, {0, .905f, -kBay}, .045f, .035f, iron);                // frieze rail
    g.beam({0, 1.045f, 0}, {0, 1.045f, -kBay}, .07f, .05f, iron);                // capping rail
    int n = far ? 8 : 17;
    for (int j = 0; j < n; ++j) {
        float z = -(j + .5f) * kBay / n;
        int segs = far ? 2 : 7;
        Vec3 prev{0, .135f, z};
        for (int k = 1; k <= segs; ++k) {
            float t = float(k) / segs, y = .135f + t * (.885f - .135f);
            Vec3 p{.078f * std::sin(pi * std::pow(t, .78f)), y, z};
            g.beam(prev, p, .018f, .018f, iron);
            prev = p;
        }
        if (far) continue;
        // Square bronze shoes where each baluster meets a rail.
        g.box({0, .145f, z}, {.032f, .03f, .032f}, bz, Metal);
        g.box({0, .875f, z}, {.032f, .03f, .032f}, bz, Metal);
    }
    if (far) return std::move(g.m);
    // Round frieze between the frieze rail and the capping, bronze bosses.
    for (int j = 0; j < 8; ++j) {
        float z = -(j + .5f) * kBay / 8;
        g.torus({0, .975f, z}, {1, 0, 0}, .043f, .009f, iron, Metal, 12, 4);
        g.sphere({0, .975f, z}, {.016f, .016f, .016f}, bz, Metal, 8, 4);
    }
    return std::move(g.m);
}
// Square post with bronze collar and round bronze finial.
inline Mesh railPost(bool far) {
    Geo g;
    g.box({0, (kRailTop + .17f) * .5f - .17f, 0}, {.10f, kRailTop + .17f, .10f}, iron, Metal);
    g.box({0, .04f, 0}, {.15f, .08f, .15f}, iron, Metal);
    g.box({0, kRailTop + .03f, 0}, {.14f, .04f, .14f}, iron, Metal);
    g.sphere({0, kRailTop + .11f, 0}, {.055f, .055f, .055f}, bronze, Metal, far ? 6 : 12, far ? 3 : 7);
    if (!far) {
        g.box({0, kRailTop - .07f, 0}, {.124f, .05f, .124f}, bronze, Metal);
        g.box({0, .30f, 0}, {.118f, .03f, .118f}, bronze, Metal);
        g.cone({0, kRailTop + .05f, 0}, {0, kRailTop + .07f, 0}, .05f, .03f, bronze, Metal, 12);
    }
    return std::move(g.m);
}

// Blue keep-right disc on a black post; the face looks along local +z.
inline Mesh keepRight() {
    Geo g;
    g.lathe({}, up, {{0, -.2f}, {.07f, -.2f}, {.07f, .05f}, {.045f, .1f}, {.04f, 1.62f}, {0, 1.62f}}, iron, Metal, 12);
    const float cy = 1.92f, r = .32f;
    const int seg = 32;
    auto ring = [&](float rad, float z, Color c, Material m, Vec3 n) {
        uint32_t o = g.vtx({0, cy, z}, n, .5f, .5f, c, m);
        for (int k = 0; k <= seg; ++k) {
            float a = 2 * pi * k / seg;
            g.vtx({rad * std::cos(a), cy + rad * std::sin(a), z}, n, .5f, .5f, c, m);
        }
        for (int k = 0; k < seg; ++k) {
            if (n.z > 0) g.tri3(o, o + 1 + k, o + 2 + k); else g.tri3(o, o + 2 + k, o + 1 + k);
        }
    };
    ring(r, .012f, signWhite, Sign, {0, 0, 1});
    ring(r - .025f, .0135f, signBlue, Sign, {0, 0, 1});
    ring(r, -.012f, signBack, Metal, {0, 0, -1});
    for (int k = 0; k < seg; ++k) {                                              // rolled rim
        float a0 = 2 * pi * k / seg, a1 = 2 * pi * (k + 1) / seg;
        Vec3 p0{r * std::cos(a0), cy + r * std::sin(a0), 0}, p1{r * std::cos(a1), cy + r * std::sin(a1), 0};
        face(g, p0 + Vec3{0, 0, -.012f}, p1 + Vec3{0, 0, -.012f}, p1 + Vec3{0, 0, .012f}, p0 + Vec3{0, 0, .012f},
             p0 + p1 - Vec3{0, 2 * cy, 0}, signBack, Metal);
    }
    g.box({0, cy, -.03f}, {.08f, .2f, .04f}, iron, Metal);                     // clamp
    // White arrow pointing down and to the driver's right (+x).
    auto mark = [&](Vec3 p) { return g.vtx(p, {0, 0, 1}, .5f, .5f, signWhite, Sign); };
    auto arrow = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 d) { g.quad4(mark(a), mark(b), mark(c), mark(d)); };
    Vec3 dir = unit(Vec3{1, -1, 0}), side{-dir.y, dir.x, 0}, c0{0, cy, .016f};
    Vec3 tail = c0 - dir * .17f, neck = c0 + dir * .04f, tip = c0 + dir * .19f;
    arrow(tail - side * .042f, neck - side * .042f, neck + side * .042f, tail + side * .042f);
    g.tri3(mark(neck - side * .115f), mark(tip), mark(neck + side * .115f));
    return std::move(g.m);
}

struct Pair { uint32_t nearId = 0, farId = 0; };
inline Pair lod(Scene& scene, Mesh nearMesh, Mesh farMesh) {
    Geo a, b; a.m = std::move(nearMesh); b.m = std::move(farMesh);
    Lod l; l.build(scene, a, b);
    return {l.nearId, l.farId};
}
inline void put2(Scene& scene, Pair m, Vec3 p, float yaw, float pitch, Vec3 scale, float handover, float farD) {
    scene.objects.push_back({m.nearId, p, yaw, scale, white, 0, handover, pitch, 0});
    scene.objects.push_back({m.farId, p, yaw, scale, white, handover, farD, pitch, 0});
}

inline void build(Scene& scene, const MapData& map) {
    if (!present(map)) return;
    Pair kioskM = lod(scene, kiosk(false), kiosk(true));
    uint32_t floorM = Geo{kioskFloor()}.finish(scene);
    Pair lampM = lod(scene, lamp(false), lamp(true));
    Pair bollardM = lod(scene, bollard(false), bollard(true));
    Pair bayM = lod(scene, railBay(false), railBay(true));
    Pair postM = lod(scene, railPost(false), railPost(true));
    uint32_t signM = Geo{keepRight()}.finish(scene);
    const float yawFor[2] = {kYaw, kYaw + pi};                                  // +d side, -d side
    // Chord fit across the shelter, so the floor sits on the curved deck as a plane.
    constexpr float reach = 1.88f;
    auto grade = [](float s) { return (deckY(s + reach) - deckY(s - reach)) / (2 * reach); };
    auto floorY = [](float s) { return (deckY(s - reach) + 2 * deckY(s) + deckY(s + reach)) * .25f; };
    for (int side = 0; side < 2; ++side) {
        float sg = side ? -1.f : 1.f, yaw = yawFor[side];
        for (float s : kKiosks) {
            Vec3 p = plan(s, sg * kKioskD); p.y = deckY(s);
            put2(scene, kioskM, p, yaw, 0, white, 150, 6000);
            scene.objects.push_back({floorM, Vec3{p.x, floorY(s), p.z}, yaw, white, white, 0, 90, std::atan(grade(s) * sg), 0});
        }
        for (float s : kLamps) put2(scene, lampM, onWalk(s, sg * kLampD), yaw, 0, white, 95, 1600);
        // Bollards at about 2.4 m, evenly between lamps so they stagger with them.
        std::vector<float> anchors{0};
        for (float s : kLamps) anchors.push_back(s);
        anchors.push_back(kLength);
        for (size_t j = 1; j < anchors.size(); ++j) {
            float a = anchors[j - 1], b = anchors[j];
            int n = std::max(1, int(std::lround((b - a) / 2.4f)));
            for (int k = 0; k < n; ++k)
                put2(scene, bollardM, onWalk(a + (k + .5f) * (b - a) / n, sg * kBollardD), yaw, 0, white, 55, 260);
        }
        // Balustrade runs between the pavilions, interrupted at each one.
        std::vector<std::pair<float, float>> runs;
        float from = .45f;
        for (float k : kKiosks) { runs.push_back({from, k - kRailGap}); from = k + kRailGap; }
        if (kLength - .45f - from > 1) runs.push_back({from, kLength - .45f});
        for (auto [a, b] : runs) {
            int n = std::max(1, int(std::lround((b - a) / kBay)));
            float step = (b - a) / n;
            for (int k = 0; k <= n; ++k) put2(scene, postM, onWalk(a + k * step, sg * kRailD), 0 + yaw, 0, white, 60, 420);
            for (int k = 0; k < n; ++k) {
                float s0 = a + k * step, s1 = s0 + step;
                float start = side ? s1 : s0, end = side ? s0 : s1;
                float rise = walkY(end) - walkY(start);
                Vec3 p = onWalk(start, sg * kRailD);
                put2(scene, bayM, p, yaw, std::atan2(rise, step), {1, 1, std::hypot(step, rise) / kBay}, 60, 420);
            }
        }
    }
    // Keep-right discs on the median noses, each facing its arriving traffic.
    scene.objects.push_back({signM, plan(kSigns[0], 0) + Vec3{0, deckY(kSigns[0]) + kPavement, 0}, kYaw, white, white, 0, 700, 0, 0});
    scene.objects.push_back({signM, plan(kSigns[1], 0) + Vec3{0, deckY(kSigns[1]) + kPavement, 0}, kYaw + pi, white, white, 0, 700, 0, 0});
}
} // namespace pearl::landmarks::marsaspan
