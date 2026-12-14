// Al Qassar resorts across the bay: The St. Regis Doha and the Al Gassar Resort
// blocks inside the far coast tiles. Counts, bounds, footprint fit, tones and
// the far coast budget. Discovered through tests/check-farhotel.sh.
#include "AlQassar.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "Terrain.hpp"
#include <cstdio>
#include <vector>

using namespace pearl;
namespace {
int failures = 0;
void check(bool ok, const char* what, float x = 0, float z = 0) {
    if (ok) return;
    if (++failures <= 20) std::printf("FAIL %s at %.2f, %.2f\n", what, x, z);
}

// Distance in plan from p to a closed ring, zero inside.
float outside(const std::vector<Vec3>& ring, Vec3 p) {
    bool in = false;
    float best = 1e9f;
    for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
        Vec3 a = ring[i], b = ring[j];
        if ((a.z > p.z) != (b.z > p.z) && p.x < (b.x - a.x) * (p.z - a.z) / (b.z - a.z) + a.x) in = !in;
        Vec3 e{b.x - a.x, 0, b.z - a.z}, d{p.x - a.x, 0, p.z - a.z};
        float t = std::clamp(dot(d, e) / std::max(dot(e, e), 1e-6f), 0.f, 1.f);
        best = std::min(best, length(d - e * t));
    }
    return in ? 0 : best;
}

struct Site {
    const alqassar::Site* s;
    std::vector<Vec3> ring;
    float H = 0;
    size_t tris = 0, dark = 0, warm = 0, stucco = 0;
    float top = -1e9f, low = 1e9f, east = -1e9f, west = -1e9f, cap = -1e9f;
};
}  // namespace

int main() {
    namespace d = farcoast::data;
    std::vector<Site> sites;
    const auto* patch = d::patches;
    const auto* point = d::points;
    for (auto t : d::tiles) {
        for (unsigned i = 0; i < t.patches; ++i, ++patch) {
            Vec3 c{};
            std::vector<Vec3> ring;
            for (unsigned k = 0; k < patch->points; ++k) {
                ring.push_back({point[k].x / 100.f + t.x, 0, point[k].z / 100.f + t.z});
                c += ring.back();
            }
            c = c / float(ring.size());
            for (const auto& s : alqassar::sites)
                if (s.seed == patch->seed && s.heightDm == patch->heightDm && length(c - Vec3{s.x, 0, s.z}) < 8)
                    sites.push_back({&s, ring, patch->heightDm * .1f});
            point += patch->points;
        }
    }
    check(sites.size() == 3, "three surveyed resort footprints");

    auto map = loadMap("assets/pearl.map");
    Scene scene;
    buildTerrainStats(scene, map);
    size_t bytes = 0, tris = 0;
    for (auto& o : scene.objects) {
        if (o.farD != 27000) continue;
        const Mesh& m = scene.meshes.at(o.mesh);
        bytes += sizeof(Vertex) * m.v.size() + sizeof(uint32_t) * m.i.size();
        tris += m.i.size() / 3;
        check(Geo::validate(m).empty(), "invalid coast tile", o.p.x, o.p.z);
        for (size_t i = 0; i < m.i.size(); i += 3) {
            const Vertex* v[3]{&m.v[m.i[i]], &m.v[m.i[i + 1]], &m.v[m.i[i + 2]]};
            Vec3 mid = (v[0]->p + v[1]->p + v[2]->p) / 3 + o.p;
            for (auto& s : sites) {
                if (outside(s.ring, mid) > 1.5f) continue;
                if (mid.y < 0 && v[0]->n.y > .99f) break;  // ground under the block
                ++s.tris;
                for (auto* q : v) {
                    Vec3 p = q->p + o.p;
                    float off = outside(s.ring, p);
                    check(off < 1.f, "detail outside the surveyed footprint", p.x, p.z);
                    s.top = std::max(s.top, p.y);
                    s.low = std::min(s.low, p.y);
                    if (q->mat == Concrete && q->n.y > .99f) s.cap = std::max(s.cap, p.y);
                    if (p.x > s.s->x + 50) s.east = std::max(s.east, p.y);
                    if (p.x < s.s->x - 15) s.west = std::max(s.west, p.y);
                    if (q->mat == Stone && q->c.x < .4f && q->c.z < .4f) ++s.dark;
                    if (q->mat == Stucco) {
                        ++s.stucco;
                        s.warm += q->c.x > .55f && q->c.x > q->c.y && q->c.y > q->c.z;
                    }
                }
                break;
            }
        }
    }
    for (auto& s : sites) {
        auto k = s.s->kind;
        std::printf("%s: %zu triangles, roof %.2f m, top %.2f m, base %.2f m, %zu dark, %zu/%zu warm\n",
                    k == alqassar::Regis ? "St. Regis" : k == alqassar::Twin ? "Al Gassar twin" : "Al Gassar round",
                    s.tris, s.cap, s.top, s.low, s.dark, s.warm, s.stucco);
        check(s.tris >= 400 && s.tris <= 2200, "resort detail count", s.s->x, s.s->z);
        check(s.low > -.31f, "detail below the far grade", s.s->x, s.s->z);
        check(s.dark >= 60, "missing dark window columns and arches", s.s->x, s.s->z);
        check(s.warm * 10 >= s.stucco * 9, "walls not warm sandy cream", s.s->x, s.s->z);
        check(s.cap <= s.H + .01f, "roof above tagged height", s.s->x, s.s->z);
        if (k == alqassar::Regis) {
            // Domed wing heads over the seaward ends, plain back block.
            check(s.top > s.H + 8 && s.top < 82 && s.east == s.top, "St. Regis domed heads", s.s->x, s.s->z);
            check(s.west < s.H + .01f && s.cap >= s.H - 2.81f, "St. Regis back block height", s.s->x, s.s->z);
        } else {
            // Crowns stay within the tagged height.
            check(s.top <= s.H + .01f && s.top > s.H - .5f && s.cap < s.H - 5, "Al Gassar roofline", s.s->x, s.s->z);
        }
    }
    double mib = bytes / 1048576.;
    check(bytes < 6u * 1024 * 1024, "far coast over 6 MiB");
    std::printf("Far coast with resorts: %zu triangles, %.2f MiB, %d failures\n", tris, mib, failures);
    return failures ? 1 : 0;
}
