// Focused checks for the St Regis crossing kit. See docs/MarsaPavilions.md.
#include "LandmarksMarsaSpan.hpp"
#include "World.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"
#include <array>
#include <iostream>
#include <set>
#include <string>

using namespace pearl;
namespace ms = pearl::landmarks::marsaspan;
namespace {
int fails = 0;
void check(bool ok, const std::string& what) {
    std::cout << (ok ? "ok   " : "FAIL ") << what << "\n";
    if (!ok) ++fails;
}
Vec3 xf(const Instance& i, Vec3 p) {
    auto m = render::rotation(i.yaw, i.pitch, i.roll);
    return i.p + m.x * (p.x * i.scale.x) + m.y * (p.y * i.scale.y) + m.z * (p.z * i.scale.z);
}
// Segment against triangle (Moller-Trumbore), strictly inside the segment.
bool hits(Vec3 o, Vec3 e, Vec3 a, Vec3 b, Vec3 c) {
    Vec3 d = e - o, e1 = b - a, e2 = c - a, p = cross(d, e2);
    float det = dot(e1, p);
    if (std::abs(det) < 1e-12f) return false;
    Vec3 t = o - a;
    float u = dot(t, p) / det; if (u < 0 || u > 1) return false;
    Vec3 q = cross(t, e1);
    float v = dot(d, q) / det; if (v < 0 || u + v > 1) return false;
    float s = dot(e2, q) / det;
    return s > 0 && s < 1;
}
bool blocked(const Mesh& m, Vec3 o, Vec3 e) {
    for (size_t k = 0; k < m.i.size(); k += 3)
        if (hits(o, e, m.v[m.i[k]].p, m.v[m.i[k + 1]].p, m.v[m.i[k + 2]].p)) return true;
    return false;
}
// Triangle against an axis-aligned box by clipping (whole triangle, not vertices).
bool inBox(Vec3 a, Vec3 b, Vec3 c, Vec3 lo, Vec3 hi) {
    std::array<Vec3, 12> poly{a, b, c}, next;
    int n = 3;
    auto clip = [&](int axis, float bound, float sign) {
        int cnt = 0;
        auto f = [&](Vec3 v) { float x = axis == 0 ? v.x : axis == 1 ? v.y : v.z; return sign * (x - bound); };
        for (int i = 0; i < n; ++i) {
            Vec3 u = poly[i], v = poly[(i + 1) % n];
            float du = f(u), dv = f(v);
            if (du >= 0) next[cnt++] = u;
            if ((du >= 0) != (dv >= 0)) next[cnt++] = u + (v - u) * (du / (du - dv));
        }
        n = cnt; std::copy_n(next.begin(), n, poly.begin());
    };
    clip(0, lo.x, 1); clip(0, hi.x, -1); clip(1, lo.y, 1); clip(1, hi.y, -1); clip(2, lo.z, 1); clip(2, hi.z, -1);
    return n > 0;
}
void checkFaces(const Mesh& mesh, const std::string& name) {
    using Point = std::array<float, 3>;
    std::set<std::array<Point, 3>> faces;
    bool unique = true;
    for (size_t k = 0; k < mesh.i.size(); k += 3) {
        std::array<Point, 3> tri;
        for (size_t j = 0; j < 3; ++j) { Vec3 v = mesh.v[mesh.i[k + j]].p; tri[j] = {v.x, v.y, v.z}; }
        std::rotate(tri.begin(), std::min_element(tri.begin(), tri.end()), tri.end());
        unique = faces.insert(tri).second && unique;
    }
    check(unique, name + " has no repeated faces");
}
const Way* find(const MapData& map, int64_t id) {
    for (const Way& w : map.ways) if (w.id == id) return &w;
    return nullptr;
}
} // namespace

// Optional review sheets: kit alone on a plain brick deck, CPU rasteriser,
// no textures or Metal lighting. Usage: check <dir>.
int views(const MapData& map, const std::string& dir) {
    Scene s;
    ms::build(s, map);
    Geo deck;
    for (float a = -30; a < 220; a += 2) {
        float b = a + 2;
        auto q = [&](float d0, float d1, float lift, Color c) {
            Vec3 p0 = ms::plan(a, d0), p1 = ms::plan(a, d1), p2 = ms::plan(b, d1), p3 = ms::plan(b, d0);
            p0.y = p1.y = ms::deckY(a) + lift; p2.y = p3.y = ms::deckY(b) + lift;
            deck.quad(p0, p1, p2, p3, c, Pavers);
        };
        q(-5.5f, -.375f, 0, {.55f, .26f, .2f}); q(.375f, 5.5f, 0, {.55f, .26f, .2f});
        q(-.375f, .375f, .15f, {.9f, .88f, .82f});
        q(5.5f, 10.2f, ms::kPavement, {.72f, .7f, .66f}); q(-10.2f, -5.5f, ms::kPavement, {.72f, .7f, .66f});
    }
    uint32_t deckId = deck.finish(s);
    Instance flat;
    flat.mesh = deckId;
    s.objects.push_back(flat);
    std::vector<render::Bounds> bounds;
    for (auto& m : s.meshes) bounds.push_back(render::bounds(m));
    const float h = ms::kYaw;
    auto shot = [&](const char* name, float st, float d, float eye, float heading, float pitch, float fov) {
        Camera cam{ms::plan(st, d) + Vec3{0, ms::deckY(st) + eye, 0}, heading, pitch, 0, fov};
        vehview::Image im(1280, 720);
        im.sky({.878f, .413f, -.219f});
        Frame frame;
        frame.camera = cam;
        render::View view(frame, im.w, im.h);
        for (auto& i : s.objects) {
            auto p = render::place(i, bounds[i.mesh]);
            Vec3 dd = p.world.centre - cam.p;
            if (dot(dd, dd) < p.start2 || dot(dd, dd) >= p.end2 || !view.inCamera(dd, p.world.radius)) continue;
            vehview::draw(im, s.meshes[i.mesh], i, cam, float(im.w) / im.h, int(i.mesh));
        }
        return im.save(dir + "/" + name + ".ppm");
    };
    bool ok = shot("inward-q5151", 2, 2.9f, 1.28f, h, .02f, .78f) && shot("inward-mid", 60, 2.9f, 1.28f, h, 0, .78f) &&
              shot("return-regis", 196, -2.9f, 1.28f, h + pearl::landmarks::pi, .02f, .78f) &&
              shot("kiosk-close", 124, 3.4f, 1.5f, h + .55f, .12f, .9f) && shot("rail-close", 26, 7.0f, 1.6f, h + .9f, -.2f, .9f);
    return ok ? 0 : 1;
}

int main(int argc, char** argv) {
    auto map = loadMap("assets/pearl.map");
    if (argc > 1) return views(map, argv[1]);
    check(ms::present(map), "both surveyed carriageways present at full length");
    for (int64_t id : {ms::kInward, ms::kReturn}) {
        const Way* w = find(map, id);
        if (!w) { check(false, "way " + std::to_string(id)); continue; }
        Vec3 a = w->pts.front(), b = w->pts.back();
        std::cout << "  way " << id << " pts " << w->pts.size() << " length " << wayLength(*w) << " width "
                  << roadWidth(*w) << " start s,d " << ms::station(a) << "," << ms::offset(a) << " end s,d "
                  << ms::station(b) << "," << ms::offset(b) << " old deck mid " << wayHeight(*w, wayLength(*w) / 2, wayLength(*w)) << "\n";
    }
    // Zero effect elsewhere.
    {
        Scene empty; ms::build(empty, {});
        MapData one; one.ways.push_back(*find(map, ms::kInward));
        Scene partial; ms::build(partial, one);
        MapData moved; moved.ways = {*find(map, ms::kInward), *find(map, ms::kReturn)};
        for (Vec3& p : moved.ways[0].pts) p.x += 1;
        Scene shifted; ms::build(shifted, moved);
        MapData shortWay; shortWay.ways = {*find(map, ms::kInward), *find(map, ms::kReturn)};
        shortWay.ways[1].pts.back() = (shortWay.ways[1].pts.front() + shortWay.ways[1].pts.back()) * .5f;
        Scene cut; ms::build(cut, shortWay);
        check(empty.meshes.empty() && partial.meshes.empty() && shifted.meshes.empty() && cut.meshes.empty() &&
              cut.objects.empty(), "no geometry for empty, partial, moved or shortened ways");
    }
    check(std::abs(ms::deckY(91.05f) - 2.73f) < 1e-4f && ms::deckY(-5) == 0 && ms::deckY(200) == 0 &&
          std::abs(ms::deckY(45.29f) - .12025f) < .0005f, "pavilion grade includes the deck’s C1 easing");

    Scene s; s.add({});
    const uint32_t base = uint32_t(s.meshes.size());
    ms::build(s, map);
    enum { KioskN, KioskF, Floor, LampN, LampF, BollardN, BollardF, BayN, BayF, PostN, PostF, SignM,
           Median, Terminal, TubN, TubF, Total };
    check(s.meshes.size() == base + Total, "crossing kit including the landing (" + std::to_string(s.meshes.size() - base) + ")");
    if (s.meshes.size() != base + Total) return 1;
    auto mesh = [&](int k) -> const Mesh& { return s.meshes[base + k]; };
    const char* names[] = {"kiosk", "kiosk far", "kiosk floor", "lamp", "lamp far", "bollard", "bollard far",
                           "rail bay", "rail bay far", "rail post", "rail post far", "keep-right",
                           "median", "terminal", "tub", "tub far"};
    size_t tris = 0;
    for (int k = 0; k < Total; ++k) {
        const Mesh& m = mesh(k);
        auto err = Geo::validate(m);
        check(!m.i.empty() && err.empty(), std::string(names[k]) + " valid " + err + " (" + std::to_string(m.i.size() / 3) + " triangles)");
        checkFaces(m, names[k]);
        bool mats = true;
        for (const Vertex& v : m.v) {
            mats = mats && v.mat < Count && v.mat != Facade &&
                   (v.mat != Leaves || ((k == TubN || k == TubF) && v.u >= 0 && v.u <= 1)) &&
                   std::min({v.c.x, v.c.y, v.c.z}) >= 0 && std::max({v.c.x, v.c.y, v.c.z}) <= 1;
            if (v.mat == Sign) mats = mats && v.u >= 0 && v.u <= 1 && v.v >= 0 && v.v <= 1;
        }
        check(mats, std::string(names[k]) + " materials, tints and sign UVs");
    }
    std::array<std::vector<const Instance*>, Total> by;
    bool pairs = true;
    for (size_t j = 0; j < s.objects.size(); ++j) {
        const Instance& i = s.objects[j];
        by[i.mesh - base].push_back(&i);
        if (i.nearD > 0) {
            const Instance& n = s.objects[j - 1];
            pairs = pairs && j > 0 && n.farD == i.nearD && length(n.p - i.p) < 1e-6f && n.pitch == i.pitch && n.mesh + 1 == i.mesh;
        }
        tris += i.nearD == 0 ? s.meshes[i.mesh].i.size() / 3 : 0;
    }
    check(pairs, "every far LOD directly follows its near band");
    std::cout << "  " << s.objects.size() << " instances, " << tris << " near triangles if all were in view\n";
    check(s.objects.size() < 1400 && tris < 900000, "instance and triangle budget");

    // Pavilions: seven pairs, identical size both sides, measured centres.
    const Mesh& K = mesh(KioskN);
    check(by[KioskN].size() == 14 && by[KioskF].size() == 14 && by[Floor].size() == 14, "seven pavilion pairs");
    bool fit = true, same = true, tops = true;
    for (const Instance* i : by[KioskN]) {
        float st = ms::station(i->p), d = ms::offset(i->p);
        bool known = false;
        for (float k : ms::kKiosks) known = known || std::abs(st - k) < .01f;
        fit = fit && known && std::abs(std::abs(d) - 7.94f) < .01f && std::abs(i->p.y - ms::deckY(st)) < 1e-4f;
        same = same && i->scale.x == 1 && i->scale.y == 1 && i->scale.z == 1 && i->pitch == 0;
        float top = -1e9f;
        for (const Vertex& v : K.v) top = std::max(top, xf(*i, v.p).y);
        tops = tops && std::abs(top - (ms::deckY(st) + 6.05f)) < .02f;
    }
    check(fit, "pavilion centres at stations and +-7.94 m on the deck");
    check(same, "east and west sets share one unscaled, upright model");
    check(tops, "pot top 6.05 m above the local deck");
    std::set<float> salmonTop;
    float eaves = 0, shelter = 0;
    for (const Vertex& v : K.v) {
        if (v.c.x == ms::salmon.x && v.c.y == ms::salmon.y) salmonTop.insert(std::round(v.p.y * 1000) / 1000);
        if (v.c.x == ms::salmon.x && std::abs(v.p.y - 2.83f) < 1e-4f) eaves = std::max(eaves, v.p.x);
        if (v.c.x == ms::cream.x && v.p.y < 2.0f) shelter = std::max(shelter, v.p.x);
    }
    bool steps = true;
    for (float h : {2.83f, 3.42f, 4.03f, 4.59f}) steps = steps && salmonTop.count(std::round(h * 1000) / 1000);
    check(steps, "stepped cornices at 2.83, 3.42, 4.03 and 4.59 m");
    check(std::abs(eaves * 2 - 4.5f) < .01f && std::abs(shelter * 2 - 4.0f) < .01f, "eaves 4.5 m, shelter 4.0 m across");
    // Walk-through passage: clear 1.24 m wide, 2.46 m high, right through.
    bool clear = true;
    for (size_t k = 0; k < K.i.size(); k += 3)
        clear = clear && !inBox(K.v[K.i[k]].p, K.v[K.i[k + 1]].p, K.v[K.i[k + 2]].p, {-.615f, ms::kPavement + .01f, -2.6f}, {.615f, 2.455f, 2.6f});
    check(clear, "1.24 x 2.46 m passage clear along the walk");
    check(!blocked(K, {0, 1.2f, -3}, {0, 1.2f, 3}) && !blocked(K, {-3, 1.7f, 0}, {3, 1.7f, 0}) &&
          blocked(K, {-3, .8f, 0}, {3, .8f, 0}) && blocked(K, {-3, 1.7f, .9f}, {3, 1.7f, .9f}),
          "see through both windows above walled lower halves");
    // Floors follow the local walk.
    float floorErr = 0;
    for (const Instance* i : by[Floor])
        for (const Vertex& v : mesh(Floor).v)
            if (v.p.y > ms::kPavement) { Vec3 w = xf(*i, v.p); floorErr = std::max(floorErr, std::abs(w.y - ms::walkY(ms::station(w)) - .006f)); }
    check(floorErr < .025f, "shelter floors pitched to the walk (max " + std::to_string(floorErr) + " m)");
    // Feet bite into the walk everywhere, including down the 7 % grades.
    auto buried = [&](int k, float depth) {
        float lo = 1e9f; for (const Vertex& v : mesh(k).v) lo = std::min(lo, v.p.y);
        bool ok = true;
        for (const Instance* i : by[k])
            for (const Vertex& v : mesh(k).v)
                if (v.p.y < lo + 1e-4f) { Vec3 w = xf(*i, v.p); ok = ok && w.y <= ms::walkY(ms::station(w)) - depth; }
        return ok;
    };
    check(buried(KioskN, .05f) && buried(LampN, .1f) && buried(BollardN, .05f) && buried(PostN, .1f), "no floating feet");

    // Lamps and bollards.
    bool lamps = by[LampN].size() == 24;
    float globeLo = 1e9f, globeHi = -1e9f;
    for (const Vertex& v : mesh(LampN).v) if (v.mat == Lamp) { globeLo = std::min(globeLo, v.p.y); globeHi = std::max(globeHi, v.p.y); }
    for (const Instance* i : by[LampN]) lamps = lamps && std::abs(std::abs(ms::offset(i->p)) - 6.04f) < .01f;
    check(lamps && globeLo < 5.35f && globeHi > 5.35f, "24 lamps at +-6.04 m, lit globe spans 5.35 m");
    std::array<std::vector<float>, 2> bol;
    for (const Instance* i : by[BollardN]) bol[ms::offset(i->p) > 0].push_back(ms::station(i->p));
    bool rhythm = true, stagger = true;
    for (auto& side : bol) {
        std::sort(side.begin(), side.end());
        for (size_t j = 1; j < side.size(); ++j) rhythm = rhythm && side[j] - side[j - 1] > 2.0f && side[j] - side[j - 1] < 2.9f;
        for (float l : ms::kLamps) for (float b : side) stagger = stagger && std::abs(b - l) > .9f;
    }
    for (const Instance* i : by[BollardN]) rhythm = rhythm && std::abs(std::abs(ms::offset(i->p)) - 5.8f) < .01f;
    check(rhythm && stagger, "bollards at +-5.8 m every 2.0-2.9 m, staggered with the lamps (" +
                             std::to_string(bol[0].size()) + " + " + std::to_string(bol[1].size()) + ")");

    // Balustrade: bays meet their posts on the walk, break at every pavilion.
    std::vector<Vec3> posts;
    for (const Instance* i : by[PostN]) posts.push_back(i->p);
    bool bays = !by[BayN].empty(), gaps = true;
    for (const Instance* i : by[BayN]) {
        for (Vec3 end : {xf(*i, {0, 0, 0}), xf(*i, {0, 0, -ms::kBay})}) {
            bool post = false;
            for (Vec3 p : posts) post = post || length(p - end) < .006f;
            bays = bays && post && std::abs(end.y - ms::walkY(ms::station(end))) < .004f && std::abs(std::abs(ms::offset(end)) - 9.68f) < .01f;
        }
        float mid = ms::station(xf(*i, {0, 0, -ms::kBay / 2}));
        for (float k : ms::kKiosks) gaps = gaps && std::abs(mid - k) > 1.6f;
    }
    check(bays, "rail bays pitched end to end between posts on the walk at +-9.68 m");
    check(gaps, "rail interrupted at each pavilion");
    int seen = 0, rays = 0;
    for (float y = .2f; y < .86f; y += .05f)
        for (float z = -.05f; z > -1.95f; z -= .037f, ++rays) seen += !blocked(mesh(BayN), {-1, y, z}, {1, y, z});
    check(seen > rays * 2 / 3, "rail bay open, not a filled panel (" + std::to_string(100 * seen / rays) + " % see-through)");

    // Only the west disc and the slim landing assembly stand on the median.
    bool road = true, median = true;
    for (int k = 0; k < Total; ++k)
        for (const Instance* i : by[k]) {
            if (i->nearD > 0) continue;
            for (const Vertex& v : mesh(k).v) {
                Vec3 w = xf(*i, v.p);
                float d = std::abs(ms::offset(w));
                if (k == SignM) median = median && d < .36f;
                else if (k == Median) median = median && d < .29f && ms::station(w) > 182.7f &&
                                                ms::station(w) < marsa_span::tail && w.y < 1.92f && v.mat != Sign;
                else road = road && (d >= 5.5f || w.y > ms::deckY(ms::station(w)) + 4.9f);
            }
        }
    check(road, "kit stays outside the 5.5 m road edges");
    check(median && by[SignM].size() == 1 && by[Median].size() == 1, "one west disc and one east assembly inside the median");
    for (const Instance* i : by[Median]) {
        int glass = 0;
        bool facing = true;
        for (const Vertex& v : mesh(Median).v) if (v.mat == Glass) {
            Vec3 w = xf(*i, v.p);
            ++glass;
            facing = facing && std::abs(ms::station(w) - 182.85f) < .02f && std::abs(ms::offset(w) + .045f) < .029f &&
                     std::abs(w.y - 1.79f) < .029f && dot(xf(*i, v.n) - i->p, ms::kAxis) < -.6f;
        }
        check(facing && glass >= 16, "small glass lens faces arriving traffic below the top of the post");
    }
    // Check the actual blue face and white arrow vertices at the west nose.
    for (const Instance* i : by[SignM]) {
        float st = ms::station(i->p);
        Vec3 centre = xf(*i, {0, 1.35f, .016f});
        check(std::abs(st-9.58f)<.01f && std::abs(centre.y-1.49f)<.01f, "Q_5067 through Q_5082 measured disc centre");
        check(st >= marsa_span::nose && st <= marsa_span::tail &&
              std::abs(i->p.y - ms::walkY(st)) < .001f, "sign base rests on the raised median");
        int blue = 0, arrow = 0;
        bool tip = false, tail = false, facing = true;
        for (const Vertex& v : mesh(SignM).v) if (v.mat == Sign) {
            Vec3 p = xf(*i, v.p);
            facing = facing && dot(xf(*i, v.n) - i->p, ms::kAxis) < -.99f;
            if (length(v.c-ms::signBlue)<.001f && std::abs(length(p-centre)-.325f)<.001f) ++blue;
            if (v.p.z > .015f && length(v.c-ms::signWhite)<.001f) {
                ++arrow;
                tip |= ms::offset(p) > .18f && p.y < 1.31f;
                tail |= ms::offset(p) < -.13f && p.y > 1.62f;
            }
        }
        check(facing && blue >= 32 && arrow == 7 && tip && tail, "west blue face and down-right white arrow");
    }
    // Wired into buildLandmarks.
    Scene all; all.add({});
    buildLandmarks(all, map);
    int found = 0;
    for (const Instance& i : all.objects)
        for (const Instance* k : by[KioskN]) found += length(i.p - k->p) < 1e-5f && i.nearD == 0 && all.meshes[i.mesh].v.size() == K.v.size();
    check(found == 14, "buildLandmarks places the kit");
    std::cout << (fails ? "MarsaPavilions FAILED " : "MarsaPavilions passed ") << fails << "\n";
    return fails ? 1 : 0;
}
