// Marina Drive residential court parking, end to end through Motion's
// published parked cars, the Terrain height field and the vehicle instances.
#include "MarinaParking.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "ParkingSupport.hpp"
#include "Terrain.hpp"
#include "Vehicles.hpp"
#include "World.hpp"
#include <algorithm>
#include <cstdio>
#include <set>

namespace {
using namespace pearl;
namespace mp = marinaparking;
int failures = 0;
void check(bool ok, const char* what, Vec3 p = {}, float v = 0) {
    if (!ok && ++failures < 40) std::fprintf(stderr, "FAIL %s at %.3f %.3f %.3f (%.4f)\n", what, p.x, p.y, p.z, v);
}
constexpr float pi = 3.14159265358979f;
float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }

struct Box {
    Vec3 c, f, r; float hl, hw;
    Box(Vec3 c, float yaw, float hl, float hw) : c(c), f(forward(yaw)), r(right(yaw)), hl(hl), hw(hw) {}
    explicit Box(const TrafficCar& t) : Box(t.pose.p, t.pose.yaw, .5f * carDims(t.style).length, .5f * carDims(t.style).width) {}
    float extent(Vec3 a) const { return hl * std::fabs(dot(f, a)) + hw * std::fabs(dot(r, a)); }
    float gap(const Box& b) const {
        float d = -100;
        for (Vec3 a : {f, r, b.f, b.r}) d = std::max(d, std::fabs(dot(b.c - c, a)) - extent(a) - b.extent(a));
        return d;
    }
    std::vector<Vec3> corners() const {
        return {c + f * hl + r * hw, c + f * hl - r * hw, c - f * hl + r * hw, c - f * hl - r * hw};
    }
};
float segDist(Vec3 p, Vec3 a, Vec3 b) {
    Vec3 ab{b.x - a.x, 0, b.z - a.z}, ap{p.x - a.x, 0, p.z - a.z};
    float t = std::clamp(dot(ap, ab) / std::max(1e-9f, dot(ab, ab)), 0.f, 1.f);
    return flat(p, a + ab * t);
}
float wayDist(const Way& w, Vec3 p) {
    float d = 1e9f;
    for (size_t i = 1; i < w.pts.size(); ++i) d = std::min(d, segDist(p, w.pts[i - 1], w.pts[i]));
    if (w.closed) d = std::min(d, segDist(p, w.pts.back(), w.pts.front()));
    return d;
}
bool same(const TrafficCar& a, const TrafficCar& b) {
    return a.id == b.id && a.style == b.style && a.pose.p.x == b.pose.p.x && a.pose.p.y == b.pose.p.y &&
           a.pose.p.z == b.pose.p.z && a.pose.yaw == b.pose.yaw && a.pose.pitch == b.pose.pitch && a.pose.roll == b.pose.roll;
}
}  // namespace

int main() {
    const MapData map = loadMap("assets/pearl.map");
    const auto bays = marinacourt::bays(map);
    const auto plan = mp::placements(map);
    check(bays.size() == 49 && plan.size() == std::size(mp::plan), "court bays or plan");
    check(mp::placements({}).empty(), "empty map books cars");
    check(plan.size() >= 13 && plan.size() <= 18, "court population", {}, float(plan.size()));

    Motion m; m.init(map);
    const auto& parked = m.parked();

    // Site guard: a renumbered loop (identical roads) and a moved node both drop the whole court.
    MapData renamed = map, moved = map;
    for (auto& w : renamed.ways) if (w.id == 1035752408) w.id = -1035752408;
    for (auto& w : moved.ways) if (w.id == 1035752408) w.pts.at(3).x += .2f;
    check(mp::placements(renamed).empty() && mp::placements(moved).empty(), "guard fallback");
    Motion base; base.init(renamed);
    const auto& before = base.parked();
    check(parked.size() == before.size() + plan.size(), "every booking accepted once", {}, float(parked.size()) - float(before.size()));
    // Published cars: one block in plan order, on the court plane. Every
    // other car keeps its order and pose.
    std::vector<TrafficCar> court;
    size_t first = parked.size();
    for (size_t i = 0; i < parked.size(); ++i)
        if (!plan.empty() && flat(parked[i].pose.p, plan[0].centre) < 1e-4f) { first = i; break; }
    for (size_t i = first; i < parked.size() && court.size() < plan.size(); ++i) court.push_back(parked[i]);
    check(court.size() == plan.size(), "court block missing", {}, float(court.size()));
    bool others = parked.size() == before.size() + court.size();
    for (size_t i = 0, j = 0; others && i < parked.size(); ++i) {
        if (i >= first && i < first + court.size()) continue;
        others = same(parked[i], before[j++]);
    }
    check(others, "unrelated parked car changed");
    std::set<int> used;
    int reversed = 0, suv = 0, west = 0, east = 0;
    for (size_t i = 0; i < court.size(); ++i) {
        const auto& t = court[i]; const auto& p = plan[i];
        check(t.style == p.style && flat(t.pose.p, p.centre) < 1e-4f && t.pose.yaw == p.yaw &&
              t.pose.p.y == .016f && t.pose.pitch == 0 && t.pose.roll == 0 && t.id == 0, "published pose", t.pose.p);
        check(used.insert(p.bay).second, "bay booked twice", t.pose.p);
        reversed += mp::plan[i].reversed; suv += t.style == 1 || t.style == 4 || t.style == 6 || t.style == 3;
        (p.bay < mp::EastNorth ? west : east)++;
    }
    // Link mouths and row ends stay open.
    for (int b : {0, 9, 10, 22, 23, 33, 34, 48}) check(!used.count(b), "link or row end occupied", bays[size_t(b)].centre);

    // Stall fit, real tyre support from the drawn court surface.
    TerrainField field(map);
    float lateral = 9, longitudinal = 9, tyreLat = 9, separation = 100, road = 100, hydrant = 100, lane = 100;
    int tyres = 0;
    std::vector<Vec3> hydrants{{-377.8f, 0, -810.7f}, {-318.6f, 0, -917.f}};
    for (const Way& w : map.ways)
        if (w.get("emergency") == "fire_hydrant") for (Vec3 q : w.pts) hydrants.push_back(q);
    const Way* roads[4] = {};
    for (const Way& w : map.ways) {
        if (w.id == 1035752408) roads[0] = &w;
        if (w.id == 1320148234) roads[1] = &w;
        if (w.id == 1320148233) roads[2] = &w;
        if (w.id == 1320148235) roads[3] = &w;
    }
    check(roads[0] && roads[1] && roads[2] && roads[3], "court roads");
    std::vector<Box> boxes;
    for (size_t i = 0; i < court.size(); ++i) {
        const auto& t = court[i]; const auto& bay = bays[size_t(plan[i].bay)];
        Box b(t);
        Vec3 along = forward(bay.yaw), across = right(bay.yaw);
        for (Vec3 q : b.corners()) {
            Vec3 d = q - bay.centre;
            lateral = std::min(lateral, .5f * bay.width - std::fabs(dot(d, across)));
            longitudinal = std::min(longitudinal, .5f * bay.length - std::fabs(dot(d, along)));
            check(!m.onRoad(q), "body over carriageway", q);
            for (const Way* w : roads) if (w) road = std::min(road, wayDist(*w, q) - .5f * std::stof(w->get("pearl:width")));
            for (Vec3 h : hydrants) hydrant = std::min(hydrant, flat(q, h));
        }
        const auto& spec = vehicles::spec(t.style);
        for (int k = 0; k < 4; ++k) {
            Vec3 q = vehicles::carToWorld(t.pose, vehicles::wheelCentre(spec, k) - Vec3{0, spec.wr, 0});
            Vec3 patch = parking::patch(t.style, k);
            Vec3 motion = t.pose.p + right(t.pose.yaw) * patch.x - forward(t.pose.yaw) * patch.z;
            check(flat(q, motion) < .02f, "running gear disagrees", q, flat(q, motion));
            for (Vec3 s : {q, motion}) {
                Vec3 d = s - bay.centre;
                tyreLat = std::min(tyreLat, .5f * bay.width - std::fabs(dot(d, across)));
                check(std::fabs(dot(d, along)) < .5f * bay.length - .3f, "tyre outside stall", s);
                check(field.kind(s.x, s.z) == Ground::Paved && std::fabs(field.height(s.x, s.z) - .016f) < .001f &&
                      std::fabs(q.y - .016f) < .002f, "unsupported tyre", s, field.height(s.x, s.z));
                ++tyres;
            }
        }
        for (const Box& o : boxes) separation = std::min(separation, o.gap(b));
        boxes.push_back(b);
    }
    // Neighbours outside the court stay clear too.
    float outside = 100;
    for (size_t i = 0; i < before.size(); ++i) for (const Box& b : boxes) outside = std::min(outside, Box(before[i]).gap(b));
    // An LC300 on either lane centre of every court road keeps a metre from every body.
    const Box player0({}, 0, 4.95f * .5f, 1.98f * .5f);
    for (const Way* w : roads) if (w) {
        float half = .5f * std::stof(w->get("pearl:width")), lw = std::stof(w->get("pearl:lane_width"));
        size_t n = w->pts.size();
        for (size_t s = 0; s + (w->closed ? 0 : 1) < n; ++s) {
            Vec3 a = w->pts[s], c = w->pts[(s + 1) % n], d = c - a;
            float l = std::hypot(d.x, d.z); if (l < 1e-3f) continue;
            float yaw = std::atan2(d.x, -d.z);
            for (float u = 0; u <= l; u += .5f)
                for (float off : {-.5f * lw, .5f * lw}) {
                    if (std::fabs(off) + .99f > half + .05f && w->get("pearl:lanes") == "1") off = 0;
                    Box car(a + d * (u / l) + right(yaw) * off, yaw, player0.hl, player0.hw);
                    for (const Box& b : boxes) lane = std::min(lane, car.gap(b));
                }
        }
    }
    check(lateral > .2f && longitudinal > .04f && tyreLat > .3f, "body corners outside stall", {}, std::min(lateral, longitudinal));
    check(separation > .5f && outside > .5f, "body gap", {}, std::min(separation, outside));
    check(road > 2.2f && lane > 1.f, "drive-through clearance", {}, std::min(road, lane));
    check(hydrant > 3.2f, "hydrant blocked", {}, hydrant);
    check(reversed >= 2 && reversed <= 6 && suv * 3 >= int(court.size()) * 2 && east > west, "mix or orientation");

    // Collision: two free stalls in a row, then a parked body. Drive along the row into it.
    int hits = 0, trials = 0;
    for (int b = 0; b + 2 < 49 && trials < 2; ++b) {
        auto row = [](int k) { return k < mp::WestSouth ? 0 : k < mp::EastNorth ? 1 : k < mp::EastSouth ? 2 : 3; };
        if (row(b) != row(b + 2) || used.count(b) || used.count(b + 1) || !used.count(b + 2)) continue;
        Vec3 start = bays[size_t(b)].centre, target = bays[size_t(b + 2)].centre;
        Vec3 f = unit(Vec3{target.x - start.x, 0, target.z - start.z});
        m.reset(start, std::atan2(f.x, -f.z));
        int before = m.telemetry().hits;
        for (int i = 0; i < 900 && m.telemetry().hits == before; ++i)
            m.step(1.f / 120, {std::fabs(m.player().speed) < 1.5f ? .3f : 0.f});
        float travel = dot(m.player().p - start, f);
        check(m.telemetry().hits > before && travel > .5f && travel < 3.5f, "parked body not solid", start, travel);
        hits += m.telemetry().hits > before; ++trials;
    }
    check(trials == 2 && hits == 2, "collision trials", {}, float(trials));

    // Instances: the shared fleet meshes, three per car, no duplicate, no new mesh.
    Scene scene; Fleet fleet;
    buildVehicles(scene, fleet);
    Scene plain = scene;
    const size_t start = scene.objects.size();
    buildParked(scene, fleet, parked);
    buildParked(plain, fleet, before);
    // The rest of the city may add its lazily built van. The court adds only instances.
    check(scene.meshes.size() == plain.meshes.size() && scene.objects.size() == plain.objects.size() + 3 * court.size(),
          "court cars add meshes or extra instances", {}, float(scene.objects.size()) - float(plain.objects.size()));
    int white = 0, neutral = 0;
    for (const auto& t : court) {
        int body = 0, trim = 0, lod = 0; Color paint{};
        for (size_t j = start; j < scene.objects.size(); ++j) {
            const auto& o = scene.objects[j];
            if (flat(o.p, t.pose.p) > .001f) continue;
            check(o.yaw == t.pose.yaw && o.p.y == t.pose.p.y && o.pitch == 0 && o.roll == 0, "instance pose", o.p);
            if (o.mesh == fleet.body[t.style]) { ++body; paint = o.tint; }
            else if (o.mesh == fleet.extra[vehicles::kParked + t.style]) ++trim;
            else if (o.mesh == fleet.extra[vehicles::kLod + t.style]) ++lod;
            else check(false, "foreign instance at court car", o.p);
        }
        check(body == 1 && trim == 1 && lod == 1, "court car instances", t.pose.p, float(body + trim + lod));
        float hi = std::max({paint.x, paint.y, paint.z}), lo = std::min({paint.x, paint.y, paint.z});
        neutral += hi - lo < .06f; white += lo > .8f;
        std::printf("bay %2d style %u %s yaw %+.3f at %.2f %.2f paint %.2f %.2f %.2f\n", plan[size_t(&t - court.data())].bay,
                    t.style, mp::plan[size_t(&t - court.data())].reversed ? "reversed" : "nose-in ", t.pose.yaw,
                    t.pose.p.x, t.pose.p.z, paint.x, paint.y, paint.z);
    }
    check(neutral * 4 >= int(court.size()) * 3 && white * 2 >= int(court.size()), "paint mix", {}, float(white));
    std::printf("court %zu cars (%d west, %d east, %d reversed, %d SUV-type, %d white, %d neutral), %zu -> %zu parked\n",
                court.size(), west, east, reversed, suv, white, neutral, before.size(), parked.size());
    std::printf("stall margin lateral %.3f end %.3f tyre %.3f m, %d tyre samples on court paving\n", lateral, longitudinal, tyreLat, tyres);
    std::printf("gap court %.3f other %.3f, carriageway edge %.3f, lane sweep %.3f, hydrant %.1f m, %d/%d collisions\n",
                separation, outside, road, lane, hydrant, hits, trials);
    if (failures) { std::fprintf(stderr, "%d failures\n", failures); return 1; }
    std::puts("check-marinaparking: ok");
}
