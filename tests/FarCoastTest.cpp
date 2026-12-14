#include "Geo.hpp"
#include "Map.hpp"
#include "Terrain.hpp"
#include <cstdio>
#include <map>
#include <utility>

using namespace pearl;
namespace {
int failures = 0;
void check(bool ok, const char* what, float x = 0, float z = 0) {
    if (ok) return;
    if (++failures <= 20) std::printf("FAIL %s at %.2f, %.2f\n", what, x, z);
}

struct Tri {
    Vec3 a, b, c;
    bool covers(float x, float z) const {
        // Cap triangles face up. Use double precision for long shore edges.
        auto inside = [&](Vec3 u, Vec3 v) {
            return double(v.z - u.z) * (x - u.x) - double(v.x - u.x) * (z - u.z) >= -.001;
        };
        return inside(a, b) && inside(b, c) && inside(c, a);
    }
};

float top(const std::vector<Tri>& mesh, float x, float z) {
    float best = -100;
    for (const auto& t : mesh) if (t.covers(x, z)) best = std::max(best, t.a.y);
    return best;
}

using Point = std::pair<int,int>; // chart centimetres
using Edge = std::pair<Point,Point>;
Point cm(Vec3 p) { return {int(std::lround(p.x * 100)), int(std::lround(p.z * 100))}; }
Edge edge(Vec3 a, Vec3 b) { return std::minmax(cm(a), cm(b)); }

bool frame(Edge e, int x0, int z0, int x1, int z1) {
    auto [a,b] = e;
    return (a.first == b.first && (a.first == x0 || a.first == x1) &&
            a.second >= z0 && b.second <= z1) ||
           (a.second == b.second && (a.second == z0 || a.second == z1) &&
            a.first >= x0 && b.first <= x1);
}
bool chartEdge(Edge e) { return frame(e, -420000, -330000, 360000, 230000); }

// The tile split can add vertices to a chart edge. Signed interval endpoints
// cancel exactly when both sides cover the same land and leave the same inlets.
struct Seams {
    std::map<Edge,int> triangles, walls;
    std::map<Point,int> chart;
    void interval(Edge e, int sign) {
        chart[e.first] += sign;
        chart[e.second] -= sign;
    }
    void test(const MapData& map) {
        for (auto& w : map.ways) if (w.get("pearl") == "land") {
            for (size_t i = 0; i < w.pts.size(); ++i) {
                Edge e = edge(w.pts[i], w.pts[(i + 1) % w.pts.size()]);
                if (chartEdge(e)) interval(e, -1);
            }
        }
        for (auto [e,n] : triangles) {
            if (n == 1 && chartEdge(e)) interval(e, 1);
            else if (n == 1 && frame(e, -1600000, -1600000, 1600000, 1600000)) continue;
            else check((n == 2 && !walls.contains(e)) || (n == 1 && walls[e] == 1),
                       "unpaired land edge or internal wall", e.first.first * .01f, e.first.second * .01f);
        }
        for (auto [p,n] : chart)
            check(!n, "land seam differs from pearl.map", p.first * .01f, p.second * .01f);
        for (auto [e,n] : walls)
            check(n == 1 && triangles[e] == 1 && !chartEdge(e), "false shoreline",
                  e.first.first * .01f, e.first.second * .01f);
    }
};
} // namespace

int main() {
    MapData partial;
    partial.ways.push_back({1,true,{{0,0,0}, {50,0,0}, {50,0,50}, {0,0,50}},
                            {{"pearl","land"}, {"pearl:mainland","yes"}}});
    Scene fixture;
    buildTerrain(fixture, partial);
    for (auto& o : fixture.objects) check(o.farD != 27000, "coast on partial map");

    auto map = loadMap("assets/pearl.map");
    Scene scene;
    auto stats = buildTerrainStats(scene, map);
    std::vector<Tri> land, roofs;
    Seams seams;
    size_t chunks = 0, bytes = 0, tris = 0;
    double area = 0;
    for (auto& o : scene.objects) {
        bool coast = o.farD == 27000;
        bool chart = o.nearD == 1200 && o.farD == 16000;
        if (!coast && !chart) continue;
        const Mesh& m = scene.meshes.at(o.mesh);
        if (coast) {
            ++chunks;
            bytes += sizeof(Vertex) * m.v.size() + sizeof(uint32_t) * m.i.size();
            tris += m.i.size() / 3;
            auto issue = Geo::validate(m);
            check(issue.empty(), issue.c_str(), o.p.x, o.p.z);
            Vec3 lo, hi;
            Geo::bounds(m, lo, hi);
            check(o.nearD == 0 && hi.x - lo.x < 2200 && hi.z - lo.z < 2200 && hi.y < 90,
                  "bad tile bounds or culling band", o.p.x, o.p.z);
            for (auto& v : m.v) check(v.mat != Water, "water in opaque coast tile");
        }
        for (size_t i = 0; i < m.i.size(); i += 3) {
            auto& v = m.v[m.i[i]];
            Vec3 a = v.p + o.p, b = m.v[m.i[i+1]].p + o.p, c = m.v[m.i[i+2]].p + o.p;
            if (chart) {
                if (std::abs(a.y + .305f) < .001f && (v.mat == Sand || v.mat == Pavers))
                    land.push_back({a,b,c});
                continue;
            }
            if (v.mat == Concrete && v.n.y > .99f) roofs.push_back({a,b,c});
            if (v.mat != Sand) continue;
            if (v.n.y < .99f) {
                if (b.y > -1 && c.y > -1) ++seams.walls[edge(b,c)];
                continue;
            }
            Vec3 mid = (a + b + c) / 3;
            check(mid.x <= -4200 || mid.x >= 3600 || mid.z <= -3300 || mid.z >= 2300,
                  "land entered driving chart", mid.x, mid.z);
            area += .5 * cross(b - a, c - a).y;
            land.push_back({a,b,c});
            Vec3 ring[]{a,b,c,a};
            for (int j = 0; j < 3; ++j) {
                Edge e = edge(ring[j], ring[j + 1]);
                ++seams.triangles[e];
                if (chartEdge(e))
                    check(std::abs(ring[j].y + .305f) < .001f && std::abs(ring[j+1].y + .305f) < .001f,
                          "far land grade mismatch", ring[j].x, ring[j].z);
            }
        }
    }
    seams.test(map);
    check(area > 473.69e6 && area < 473.71e6, "surveyed area");
    check(chunks >= 100 && chunks <= 300 && chunks < stats.farChunks, "spatial tile count");
    check(bytes < 9u * 1024 * 1024 && stats.bytes < 55u * 1024 * 1024, "mesh budget");

    // Crossings from the unsimplified PBF, with a 6 m probe on either side.
    // Katara south, West Bay, Lusail, Qetaifan South 2, Al Safliya, Al Aaliya.
    struct Crossing { float x, z, inland; };
    for (auto [x,z,d] : {Crossing{-1880.71f,2400,-6}, {-2188.24f,3000,-6}, {-872.22f,4800,-6},
                         {-1107.25f,5200,-6}, {-3803.79f,-5000,-6}, {-3428.99f,-5000,6},
                         {1900.15f,2800,6}, {3391.07f,3000,-6}, {2441.40f,-3600,-6}}) {
        check(top(land, x+d, z) > -1, "missing shore", x+d, z);
        check(top(land, x-d, z) < -1, "filled Gulf", x-d, z);
    }
    // Palm islands, the shoal tips, island joins and inland continuation.
    for (auto [x,z] : {Point{-1580,3400}, {-2260,7200}, {3400,3490}, {1670,-3350},
                       {-14500,6500}, {-5200,13000}, {-9500,-13200}, {-2100,2100}})
        check(top(land,x,z) > -1, "island or mainland missing", x,z);
    // Open water where the previous 6 km strips ran, including two former
    // island extrusions, the lagoon approaches and four mapped canal interiors.
    for (auto [x,z] : {Point{2600,4700}, {1670,-5300}, {-1850,3200}, {-3700,-5050}, {-4500,105},
                       {-4300,0}, {-2300,-3450}, {-3155,-4440}, {-2599,-4005},
                       {-3003,-3870}, {-2238,-6561}, {5800,2800}, {1000,5500}})
        check(top(land,x,z) < -1, "false land in channel", x,z);

    check(roofs.size() > 8000, "missing infill");
    for (const auto& r : roofs) {
        Vec3 p = (r.a + r.b + r.c) / 3;
        check(top(land,p.x,p.z) > -.31f, "infill over water", p.x,p.z);
    }
    for (const auto& w : map.ways) {
        auto k = w.get("pearl");
        if (k != "building" && k != "buildingpart" && k != "road") continue;
        for (Vec3 p : w.pts) if (p.x < -1400)
            check(top(roofs,p.x,p.z) < 0, "infill on an existing building or road", p.x,p.z);
    }
    int towers = 0, outside = 0;
    for (auto& w : map.ways) if (w.get("pearl") == "skyline") {
        bool supported = true;
        for (Vec3 p : w.pts) {
            bool outer = p.x < -4200 || p.x > 3600 || p.z < -3300 || p.z > 2300;
            supported &= top(land,p.x,p.z) >= (outer ? -.25f : -.31f);
            check(top(roofs,p.x,p.z) < 0, "infill overlaps skyline", p.x,p.z);
        }
        if (supported) {
            ++towers;
            Vec3 p = w.pts.front();
            outside += p.x < -4200 || p.x > 3600 || p.z < -3300 || p.z > 2300;
        } else check(false, "unsupported skyline footprint", w.pts.front().x, w.pts.front().z);
    }
    check(towers == 115 && outside == 110, "skyline coverage");
    // Interior points of registered low and mid-rise footprints. Allow for
    // the recessed roof step, whose maximum height stays at the tagged value.
    for (Vec3 b : {Vec3{-2096,87.7f,4762}, {-1207,84,4698}, {-4702,50,-5279}, {-2874,45,-4035},
                   {-2917,75.8f,-3148}, {-2032,70,2183}, {-2081,35,2380}, {-2045,12,597}}) {
        float h = top(roofs,b.x,b.z);
        check(h >= b.y - 2.81f && h <= b.y + .01f, "missing or wrong infill height", b.x,b.z);
    }
    std::printf("Far coast: %zu tiles, %zu triangles, %.2f MiB, %.5f km², %d/115 grounded (%d outer), "
                "%zu shore segments, %zu roof triangles, %d failures\n",
                chunks,tris,bytes / 1048576.,area / 1e6,towers,outside,seams.walls.size(),roofs.size(),failures);
    return failures ? 1 : 0;
}
